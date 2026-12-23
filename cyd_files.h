#pragma once
#include "esp_http_server.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esphome/core/log.h"
#include "esp_err.h"
#include "esp_system.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>

#include "driver/spi_master.h"
#include "driver/sdspi_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <cerrno>
#include <utility>
namespace cydfiles {
enum class FsError { FS_ERROR_NONE, FS_ERROR_NOT_FOUND, FAILURE };
struct FileInfo { uint32_t size{0}; bool is_dir{false}; };
inline FsError result(int rc){return rc==0?FsError::FS_ERROR_NONE:(errno==ENOENT?FsError::FS_ERROR_NOT_FOUND:FsError::FAILURE);}
inline std::string sdpath(const char *p){return std::string("/sdcard")+p;}
enum {OPEN_WRITE=1, OPEN_CREATE=2, OPEN_EXCLUSIVE=4};
class File {
  int fd=-1;
 public:
  explicit File(int f=-1):fd(f){}
  File(const File&)=delete;
  File(File&&o):fd(o.fd){o.fd=-1;}
  ~File(){close();}
  explicit operator bool()const{return fd>=0;}
  int write(const void*p,size_t n){return ::write(fd,p,n);}
  FsError close(){if(fd<0)return FsError::FS_ERROR_NONE; int old=fd;fd=-1;return result(::close(old));}
};
class Dir {
  DIR *dir=nullptr;std::string path;
 public:
  Dir(DIR*d,std::string p):dir(d),path(std::move(p)){}
  Dir(const Dir&)=delete;
  Dir(Dir&&o):dir(o.dir),path(std::move(o.path)){o.dir=nullptr;}
  ~Dir(){close();}
  explicit operator bool()const{return dir!=nullptr;}
  void close(){if(dir){closedir(dir);dir=nullptr;}}
  FsError read_next(FileInfo &f,char *name,size_t n){
    if(!dir)return FsError::FAILURE;errno=0;auto *e=readdir(dir);
    if(!e)return errno?FsError::FAILURE:FsError::FS_ERROR_NOT_FOUND;
    if(strlen(e->d_name)>=n)return FsError::FAILURE;
    strcpy(name,e->d_name);if(!strcmp(name,".")||!strcmp(name,".."))return FsError::FS_ERROR_NONE;struct stat st{};
    if(::stat((path+"/"+name).c_str(),&st)!=0)return FsError::FAILURE;
    f.is_dir=S_ISDIR(st.st_mode);f.size=uint32_t(st.st_size);return FsError::FS_ERROR_NONE;
  }
};
class Filesystem {
  sdmmc_card_t *card=nullptr;bool bus_ready=false;uint16_t generation=0;
 public:
  Filesystem* get_device(){return this;}
  uint16_t get_media_generation()const{return generation;}
  bool has_media()const{return card && sdmmc_get_status(card)==ESP_OK;}
  FsError mount(){
    if(card&&has_media())return FsError::FS_ERROR_NONE;
    if(card){esp_vfs_fat_sdcard_unmount("/sdcard",card);card=nullptr;++generation;}
    if(!bus_ready){
      spi_bus_config_t bus{};bus.mosi_io_num=23;bus.miso_io_num=19;bus.sclk_io_num=18;bus.quadwp_io_num=-1;bus.quadhd_io_num=-1;bus.max_transfer_sz=4096;
      auto err=spi_bus_initialize(SPI3_HOST,&bus,SPI_DMA_CH_AUTO);
      if(err!=ESP_OK){ESP_LOGW("cyd_sd","SPI3 init failed: %s",esp_err_to_name(err));return FsError::FAILURE;}
      bus_ready=true;
    }
    sdmmc_host_t host=SDSPI_HOST_DEFAULT();host.slot=SPI3_HOST;host.max_freq_khz=4000;
    sdspi_device_config_t dev=SDSPI_DEVICE_CONFIG_DEFAULT();dev.host_id=SPI3_HOST;dev.gpio_cs=GPIO_NUM_5;
    esp_vfs_fat_mount_config_t config{};config.format_if_mount_failed=false;config.max_files=4;config.allocation_unit_size=4096;
    auto err=esp_vfs_fat_sdspi_mount("/sdcard",&host,&dev,&config,&card);
    if(err!=ESP_OK || !card){ESP_LOGW("cyd_sd","Mount failed: %s",esp_err_to_name(err));card=nullptr;return FsError::FAILURE;}
    ESP_LOGI("cyd_sd","FAT card mounted at /sdcard (4 MHz SPI)");
    ++generation;return FsError::FS_ERROR_NONE;
  }
  Dir open_dir(const char *p){auto full=sdpath(p);return Dir(card?opendir(full.c_str()):nullptr,full);}
  FsError stat(const char*p,FileInfo&f){if(!card)return FsError::FAILURE;struct stat st{};auto rc=::stat(sdpath(p).c_str(),&st);if(!rc){f.size=uint32_t(st.st_size);f.is_dir=S_ISDIR(st.st_mode);}return result(rc);}
  File open(const char*p,int){return File(card?::open(sdpath(p).c_str(),O_WRONLY|O_CREAT|O_EXCL,0666):-1);}
  FsError mkdir(const char*p){if(!card)return FsError::FAILURE;return result(::mkdir(sdpath(p).c_str(),0777));}
  FsError rename(const char*a,const char*b){if(!card)return FsError::FAILURE;return result(::rename(sdpath(a).c_str(),sdpath(b).c_str()));}
  FsError remove(const char*p){if(!card)return FsError::FAILURE;auto path=sdpath(p);struct stat st{};if(::stat(path.c_str(),&st)!=0)return result(-1);return result(S_ISDIR(st.st_mode) ? ::rmdir(path.c_str()) : ::unlink(path.c_str()));}
};
inline Filesystem sd_fs;
static constexpr auto OK = FsError::FS_ERROR_NONE;
static constexpr auto MISS = FsError::FS_ERROR_NOT_FOUND;
static constexpr size_t PAGE_SIZE = 4;
static constexpr size_t MAX_UPLOAD = 16 * 1024 * 1024;
static constexpr int64_t SESSION_US = 300000000LL;
struct Entry { std::string name; bool dir{false}; uint32_t size{0}; };
inline bool valid_name(const std::string &n) {
  if (n.empty() || n.size() > 120 || n=="." || n==".." || n.back()=='.' || n.back()==' ' || n.front()==' ') return false;
  if (n.rfind(".cyd-upload-",0)==0) return false;
  for(unsigned char c:n) if (c<32 || c==127 || std::strchr("/\\:*?\"<>|",c)) return false;
  return true;
}
inline std::string join(const std::string &dir,const std::string &name) {return dir=="/"?"/"+name:dir+"/"+name;}
inline std::string parent(const std::string &p) { auto i=p.rfind('/'); return i==0||i==std::string::npos?"/":p.substr(0,i);}
inline std::string base(const std::string &p) {return p.substr(p.rfind('/')+1);}
inline bool below(const std::string &path,const std::string &root) {return path==root || path.rfind(root+"/",0)==0;}
inline bool decode(const char *in,std::string &out) {
  auto hex=[](char c)->int {if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;};
  out.clear();for(size_t i=0;in[i];i++){unsigned char c=in[i];if(c=='%'){if(!in[i+1]||!in[i+2])return false;int a=hex(in[i+1]), b=hex(in[i+2]);if(a<0||b<0)return false;c=(a<<4)|b;i+=2;}if(!c)return false;out+=char(c);if(out.size()>120)return false;}return valid_name(out);
}
class Manager {
 public:
  Filesystem *fs=nullptr;
  std::array<Entry,PAGE_SIZE> rows;
  std::string cwd="/", selected, move_source, msg="Insert a FAT32 SD card";
  bool chosen_dir=false, more=false, mounted=false, creating_folder=false;
  unsigned offset=0, count=0;
  uint16_t selection_generation=0, upload_generation=0;
  httpd_handle_t server=nullptr;
  std::atomic<bool> active{false};
  std::atomic<int> failures{0};
  int64_t expiry=0;
  std::string pin, upload_dir;
  bool web_active() const {return active.load();}
  bool expired() const {return server && (!active.load() || esp_timer_get_time()>=expiry);}
  bool moving() const {return !move_source.empty();}
  void setup(Filesystem *f){fs=f;}
  void open_root(){creating_folder=false;cwd="/";offset=0;selected.clear();move_source.clear();refresh(true);}
  void refresh(bool retry=false) {
    count=0;more=false; mounted=false; for(auto &r:rows)r={};
    if(!fs){msg="Storage unavailable";return;}
    if(retry)fs->mount();
    if(!fs->has_media()){msg="No readable SD card. Insert FAT32 card; tap Retry.";return;}
    auto dir=fs->open_dir(cwd.c_str());
    if(!dir){msg="No readable SD card or folder. Insert FAT32 card; tap Retry.";return;}
    mounted=true;
    FileInfo info; char name[256];unsigned seen=0;
    while(true){name[0]=0; auto e=dir.read_next(info,name,sizeof(name));
      if(e!=OK){if(e!=MISS){msg="Card read error";mounted=false;}break;}
      if(!name[0])break;
      std::string n(name);if(n=="."||n==".."||n.rfind(".cyd-upload-",0)==0)continue;
      if(seen++<offset)continue;
      if(count==PAGE_SIZE){more=true;break;}
      rows[count++]={n,info.is_dir,info.size};
    }
    dir.close();
    if(mounted)msg=count?(moving()?"Choose a destination folder":"Tap an item"):"Empty folder";
  }
  void next(){if(more){offset+=PAGE_SIZE;refresh();}}
  void prev(){if(offset>=PAGE_SIZE){offset-=PAGE_SIZE;refresh();}}
  void up(){cwd=parent(cwd);offset=0;refresh();}
  bool pick(unsigned i){
    if(!mounted||i>=count)return false;
    auto path=join(cwd,rows[i].name);
    if(path.size()>255){msg="Path is too long";return false;}
    FileInfo f; if(fs->stat(path.c_str(),f)!=OK){refresh();msg="File no longer available";return false;}
    if(moving()){if(!f.is_dir){msg="Choose a folder";return false;}cwd=path;offset=0;refresh();return false;}
    selected=path;chosen_dir=f.is_dir;selection_generation=fs->get_device()->get_media_generation();return true;
  }
  bool same_card() const { return fs && fs->get_device()->has_media() && fs->get_device()->get_media_generation()==selection_generation; }
  void enter(){if(!same_card()){msg="Card changed; reopen Files";return;}if(chosen_dir&&!selected.empty()){cwd=selected;offset=0;selected.clear();refresh();}}
  bool begin_folder(){
    if(!mounted||moving()||server||!fs||!fs->has_media()){msg="SD unavailable or busy";return false;}
    selection_generation=fs->get_media_generation();
    creating_folder=true;return true;
  }
  bool create_folder(const std::string &name){
    if(!creating_folder||moving()||server||!mounted||!same_card()){msg="SD changed or busy";return false;}
    if(!valid_name(name)){msg="Invalid folder name";return false;}
    const std::string dst=join(cwd,name);
    if(dst.size()>255){msg="Path too long";return false;}
    FileInfo info;
    if(fs->stat(dst.c_str(),info)!=MISS){msg="Name exists or SD unavailable";return false;}
    if(fs->mkdir(dst.c_str())!=OK){msg="Cannot create folder";return false;}
    creating_folder=false;selected.clear();cwd=dst;offset=0;refresh();
    if(mounted)msg="Folder created";
    return true;
  }
  bool rename_to(std::string name){
    if(!same_card()){msg="Card changed; reopen Files";return false;}
    if(selected.empty()||!valid_name(name)){msg="Invalid file name";return false;}
    std::string dst=join(parent(selected),name);if(dst==selected){msg="Name unchanged";return true;}
    if(dst.size()>255){msg="Path too long";return false;}
    FileInfo f;if(fs->stat(dst.c_str(),f)!=MISS){msg="Target exists or card unavailable";return false;}
    if(fs->rename(selected.c_str(),dst.c_str())!=OK){msg="Rename failed";return false;}
    selected=dst;refresh();msg="Renamed";return true;
  }
  bool remove_selected(){
    if(!same_card()){msg="Card changed; reopen Files";return false;}
    if(selected.empty()||selected=="/"){msg="Nothing selected";return false;}
    if(fs->remove(selected.c_str())!=OK){msg="Delete failed; folder must be empty";return false;}
    selected.clear();offset=0;refresh();msg="Deleted";return true;
  }
  void begin_move(){move_source=selected;offset=0;refresh();}
  void cancel_move(){move_source.clear();refresh();}
  bool move_here(){
    if(!same_card()){msg="Card changed; cancel move";return false;}
    if(!moving()||!mounted){msg="No destination";return false;}
    std::string dst=join(cwd,base(move_source));
    if(dst==move_source){msg="Choose another folder";return false;}
    if(dst.size()>255||below(cwd,move_source)){msg="Invalid destination";return false;}
    FileInfo f;if(fs->stat(dst.c_str(),f)!=MISS){msg="Target exists or card unavailable";return false;}
    if(fs->rename(move_source.c_str(),dst.c_str())!=OK){msg="Move failed";return false;}
    move_source.clear();selected.clear();offset=0;refresh();msg="Moved";return true;
  }
  bool start_upload(){
    if(server||!mounted||moving()||!fs)return false;
    auto d=fs->open_dir(cwd.c_str());if(!d){msg="No readable destination";return false;} d.close();
    upload_generation=fs->get_device()->get_media_generation();
    char code[9];snprintf(code,sizeof(code),"%08u",unsigned(esp_random()%100000000U));pin=code;
    upload_dir=cwd;failures=0;expiry=esp_timer_get_time()+SESSION_US;active=true;
    httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();cfg.server_port=8080;cfg.ctrl_port=32769;cfg.max_uri_handlers=2;cfg.max_open_sockets=2;cfg.lru_purge_enable=true;cfg.recv_wait_timeout=2;cfg.send_wait_timeout=2;cfg.stack_size=8192;
    if(httpd_start(&server,&cfg)!=ESP_OK){active=false;server=nullptr;msg="Cannot start upload server";return false;}
    httpd_uri_t root{};root.uri="/";root.method=HTTP_GET;root.handler=&Manager::get;root.user_ctx=this;
    httpd_uri_t up{};up.uri="/upload";up.method=HTTP_POST;up.handler=&Manager::post;up.user_ctx=this;
    if(httpd_register_uri_handler(server,&root)!=ESP_OK||httpd_register_uri_handler(server,&up)!=ESP_OK){stop_upload();return false;}
    return true;
  }
  void stop_upload(){active=false;if(server){httpd_stop(server);server=nullptr;}pin.clear();}
 private:
  static esp_err_t reply(httpd_req_t *r,const char *status,const char *msg){
    httpd_resp_set_status(r,status);httpd_resp_set_type(r,"text/plain; charset=utf-8");httpd_resp_set_hdr(r,"Cache-Control","no-store");httpd_resp_set_hdr(r,"Connection","close");return httpd_resp_sendstr(r,msg);
  }
  static esp_err_t get(httpd_req_t *r){
    auto *m=static_cast<Manager*>(r->user_ctx);if(!m->active||esp_timer_get_time()>=m->expiry)return reply(r,"403 Forbidden","Session closed");
    static const char page[]=R"WEB(<!doctype html><html><meta name=viewport content="width=device-width,initial-scale=1"><title>CYD Kids – Upload files</title><style>body{font:16px system-ui;background:#101c2d;color:#f2f6fa;margin:0;padding:28px}main{max-width:500px;margin:auto;background:#1f3145;border-radius:20px;padding:24px}input,button{display:block;margin:15px 0;width:100%;box-sizing:border-box;padding:12px;font:inherit;border-radius:9px;border:0}button{background:#2a8791;color:white;font-weight:bold}p{line-height:1.5}progress{width:100%}</style><main><h1>Upload to CYD</h1><p>Choose the destination on your CYD. Enter the eight-digit code shown on the screen. Files are never overwritten.</p><label>Upload code<input id=pin inputmode=numeric maxlength=8 autocomplete=off type=password></label><label>Files (up to 16 MB each)<input id=files type=file multiple></label><button id=go>Upload files</button><progress id=bar max=100 value=0></progress><p id=status role=status></p></main><script>const $=x=>document.getElementById(x);$('go').onclick=async()=>{const pin=$('pin').value,files=[...$('files').files];if(!/^\d{8}$/.test(pin)||!files.length){$('status').textContent='Enter the code and choose files.';return} $('go').disabled=true;try{for(let i=0;i<files.length;i++){const f=files[i];if(f.size>16*1024*1024)throw Error(f.name+' exceeds 16 MB');$('status').textContent='Uploading '+f.name;await new Promise((resolve,reject)=>{let x=new XMLHttpRequest();x.open('POST','/upload');x.setRequestHeader('X-CYD-Code',pin);x.setRequestHeader('X-CYD-Name',encodeURIComponent(f.name));x.upload.onprogress=e=>{if(e.lengthComputable)$('bar').value=100*(i+e.loaded/e.total)/files.length};x.onload=()=>x.status===200?resolve():reject(Error(x.responseText||'Upload failed'));x.onerror=()=>reject(Error('Connection lost'));x.send(f)})} $('bar').value=100;$('status').textContent='Uploaded. Close the session on your CYD.'}catch(e){$('status').textContent=e.message}finally{$('go').disabled=false}};</script></html>)WEB";
    httpd_resp_set_type(r,"text/html; charset=utf-8");httpd_resp_set_hdr(r,"Cache-Control","no-store");httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");return httpd_resp_send(r,page,HTTPD_RESP_USE_STRLEN);
  }
  static esp_err_t post(httpd_req_t *r){
    auto *m=static_cast<Manager*>(r->user_ctx);
    if(!m->active||esp_timer_get_time()>=m->expiry)return reply(r,"403 Forbidden","Session closed");
    char code[9];if(httpd_req_get_hdr_value_str(r,"X-CYD-Code",code,sizeof(code))!=ESP_OK||m->pin!=code){
      if(++m->failures>=8)m->active=false;return reply(r,"403 Forbidden","Incorrect code");
    }
    if(!m->fs->get_device()->has_media()||m->fs->get_device()->get_media_generation()!=m->upload_generation)return reply(r,"409 Conflict","Card changed; restart upload session");
    char encoded[512];std::string name;if(httpd_req_get_hdr_value_str(r,"X-CYD-Name",encoded,sizeof(encoded))!=ESP_OK||!decode(encoded,name))return reply(r,"400 Bad Request","Invalid file name");
    if(r->content_len>MAX_UPLOAD)return reply(r,"413 Payload Too Large","File exceeds 16 MB");
    std::string target=join(m->upload_dir,name);if(target.size()>255)return reply(r,"400 Bad Request","Path too long");
    FileInfo info;if(m->fs->stat(target.c_str(),info)!=MISS)return reply(r,"409 Conflict","File exists or card unavailable");
    char tempname[40];snprintf(tempname,sizeof(tempname),".cyd-upload-%08x.part",unsigned(esp_random()));
    std::string temp=join(m->upload_dir,tempname);if(temp.size()>255)return reply(r,"400 Bad Request","Path too long");
    auto f=m->fs->open(temp.c_str(),OPEN_WRITE|OPEN_CREATE|OPEN_EXCLUSIVE);
    if(!f)return reply(r,"507 Insufficient Storage","Cannot create temporary file");
    bool good=true;size_t left=r->content_len;char buf[1024];int64_t start=esp_timer_get_time();
    while(left){if(!m->active||esp_timer_get_time()>=m->expiry||esp_timer_get_time()-start>120000000LL){good=false;break;}
      int n=httpd_req_recv(r,buf,std::min(left,sizeof(buf)));if(n<=0||f.write(buf,n)!=n){good=false;break;}left-=n;
    }
    if(f.close()!=OK)good=false;
    if(good&&m->fs->get_device()->get_media_generation()==m->upload_generation&&m->active&&esp_timer_get_time()<m->expiry&&m->fs->stat(target.c_str(),info)==MISS&&m->fs->rename(temp.c_str(),target.c_str())==OK)return reply(r,"200 OK","Uploaded");
    if(m->fs->get_device()->get_media_generation()==m->upload_generation)m->fs->remove(temp.c_str());return reply(r,"500 Internal Server Error","Upload incomplete; no destination overwritten");
  }
};
inline Manager manager;
}

// CYD Kids reads the Pixel Pet v1 binary pack directly, using the existing SD mount.
// The worker owns the filesystem while busy; the caller gates Files and OTA.
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
namespace cydquiz {
struct Record { char question[96], correct[20], wrong1[20], wrong2[20], hint[50], solution[50]; };
static_assert(sizeof(Record)==256,"Pixel Pet pack record size");
inline bool field(const char *s,size_t n,bool multiline=false) {
  if(!s[0]) return false;
  for(size_t i=0;i<n;i++) {unsigned char c=s[i];if(!c)return true;if((c<32||c>126)&&!(multiline&&c=='\n'))return false;}
  return false;
}
inline bool valid(const Record &r) {
  return field(r.question,96,true)&&field(r.correct,20)&&field(r.wrong1,20)&&field(r.wrong2,20)
      &&strcmp(r.correct,r.wrong1)&&strcmp(r.correct,r.wrong2)&&strcmp(r.wrong1,r.wrong2);
}
struct Request {uint32_t token=0, random=0; int kind=0,grade=2,level=2;};
enum class Status : uint8_t { Idle, Reading, Ready, LowRAM, NoCard, NoBank, BadBank, IO, Busy, Timeout, LongQuestion };
struct Result {
  uint32_t token=0;
  bool ok=false;
  Status status=Status::NoBank;
  Record record{};
  char bank[16]{};
  long index=-1;
  int count=0;
};
struct Pick {int mode=-1,grade=-1,level=-1;long index=-1;};
inline Pick last[5]{};
// The worker alone touches the records and FAT volume during I/O.
inline bool read_group(const char *root,const Request &q,int mode,int level,Result &out) {
  char bank[16];snprintf(bank,sizeof(bank),"P%02d%d%d.BIN",mode,q.grade,level);
  char path[128];snprintf(path,sizeof(path),"%s/PIXEL/%s",root,bank);
  FILE *f=fopen(path,"rb");
  if(!f){if(errno!=ENOENT)out.status=Status::IO;return false;}
  bool ok=false;
  if(fseek(f,0,SEEK_END)==0) {
    long size=ftell(f),count=size/256;
    if(size>0 && size%256==0 && count<=100000) {
      long n=(q.random^(uint32_t(mode)*2654435761U))%count;
      auto &p=last[q.kind];
      if(count>1 && p.mode==mode && p.grade==q.grade && p.level==level && p.index==n)n=(n+1)%count;
      for(int i=0;i<12 && i<count;i++,n=(n+1)%count) {
        if(fseek(f,n*256,SEEK_SET)!=0 || fread(&out.record,sizeof(out.record),1,f)!=1){out.status=Status::IO;break;}
        if(valid(out.record)){p={mode,q.grade,level,n};ok=true;out.index=n;strcpy(out.bank,bank);out.status=Status::Ready;break;}
        if(out.status!=Status::IO)out.status=Status::BadBank;
      }
    } else if(size<0)out.status=Status::IO;
    else if(out.status!=Status::IO)out.status=Status::BadBank;
  }else out.status=Status::IO;
  fclose(f);return ok;
}
inline bool read_pack(const char *root,const Request &q,Result &out) {
  if(q.kind<0||q.kind>4||q.grade<0||q.grade>5||(q.level!=1&&q.level!=2&&q.level!=4))return false;
  static const int modes[5][4]={{0,12,13,10},{1,11,-1,-1},{6,15,16,-1},{5,8,17,-1},{18,2,3,14}};
  int count=0;while(count<4&&modes[q.kind][count]>=0)++count;
  const int levels[]={q.level,2,1,4};
  for(int li=0;li<4;++li) {
    int l=levels[li];
    if(li>0 && l==q.level)continue;
    for(int i=0;i<count;++i) {
      int mode=modes[q.kind][(q.random%count+i)%count];
      if(read_group(root,q,mode,l,out))return true;
    }
  }
  return false;
}
// Jokes use the same worker and SD bus as the learning banks. The root-level
// ASCII TSV file is capped at 32 KiB; retain just the current and first record.
inline int joke_cursor=0;
inline bool read_jokes(Result &out) {
  FILE *f=fopen("/sdcard/JOKES.TXT","rb");
  if(!f){out.status=errno==ENOENT?Status::NoBank:Status::IO;return false;}
  if(fseek(f,0,SEEK_END)!=0){fclose(f);out.status=Status::IO;return false;}
  const long size=ftell(f);
  if(size<=0||size>32768||fseek(f,0,SEEK_SET)!=0){fclose(f);out.status=Status::BadBank;return false;}
  char line[180];Record first{};int count=0;bool chosen=false;
  while(fgets(line,sizeof(line),f)){
    size_t n=strlen(line);
    if(n==sizeof(line)-1 && line[n-1]!='\n'){
      int c;while((c=fgetc(f))!=EOF&&c!='\n'){}continue;
    }
    while(n&&(line[n-1]=='\r'||line[n-1]=='\n'))line[--n]=0;
    char *tab=strchr(line,'\t');
    if(!tab||strchr(tab+1,'\t'))continue;
    *tab++=0;
    if(strlen(line)>=sizeof(first.question)||strlen(tab)>=sizeof(first.solution)||
       !field(line,strlen(line)+1)||!field(tab,strlen(tab)+1))continue;
    Record r{};strcpy(r.question,line);strcpy(r.solution,tab);
    if(count==0)first=r;
    if(count==joke_cursor){out.record=r;out.index=count;chosen=true;}
    ++count;
  }
  const bool io=ferror(f);fclose(f);
  if(io||!count){out.status=io?Status::IO:Status::BadBank;return false;}
  if(!chosen){out.record=first;out.index=0;}
  out.count=count;joke_cursor=int((out.index+1)%count);
  strcpy(out.bank,"JOKES.TXT");out.status=Status::Ready;return true;
}
inline unsigned pet_cursor=0;
inline bool read_pet(Result &out) {
  FILE *f=fopen("/sdcard/PET.TXT","rb");
  if(!f){out.status=errno==ENOENT?Status::NoBank:Status::IO;return false;}
  if(fseek(f,0,SEEK_END)!=0){fclose(f);out.status=Status::IO;return false;}
  long size=ftell(f);
  if(size<=0||size>32768||fseek(f,0,SEEK_SET)!=0){fclose(f);out.status=Status::BadBank;return false;}
  char line[96],first[96]{};unsigned count=0;bool chosen=false;
  while(fgets(line,sizeof(line),f)){
    size_t n=strlen(line);
    if(n==sizeof(line)-1&&line[n-1]!='\n'){int c;while((c=fgetc(f))!=EOF&&c!='\n'){}continue;}
    while(n&&(line[n-1]=='\r'||line[n-1]=='\n'))line[--n]=0;
    if(n>64||!field(line,n+1))continue;
    if(!count)strcpy(first,line);
    if(count==pet_cursor){strcpy(out.record.question,line);chosen=true;}
    ++count;
  }
  bool io=ferror(f);fclose(f);
  if(io||!count){out.status=io?Status::IO:Status::BadBank;return false;}
  if(!chosen){strcpy(out.record.question,first);pet_cursor=0;}
  out.index=pet_cursor;out.count=count;pet_cursor=(pet_cursor+1)%count;
  strcpy(out.bank,"PET.TXT");out.status=Status::Ready;return true;
}
inline std::atomic<bool> working{false};
inline Request pending{};
inline Result result{};
inline uint32_t next_token=0;
inline std::atomic<uint32_t> mount_failed_at{0};
inline std::atomic<bool> mount_failed{false};
// Only the UI task writes these status fields.
inline Status last_status=Status::Idle;
inline char last_bank[16]{};
inline bool busy(){return working.load(std::memory_order_acquire);}
inline const char *status_name(Status s) {
  switch(s) {
    case Status::Reading:return "reading";
    case Status::Ready:return "SD ready";
    case Status::LowRAM:return "low RAM";
    case Status::NoCard:return "no card";
    case Status::NoBank:return "no bank";
    case Status::BadBank:return "bad bank";
    case Status::IO:return "read error";
    case Status::Busy:return "busy";
    case Status::Timeout:return "timeout";
    case Status::LongQuestion:return "too long";
    default:return "not tested";
  }
}
inline void worker(void*) {
  const Request q=pending; Result r{};r.token=q.token;
  if(cydfiles::sd_fs.mount()==cydfiles::OK) { r.ok=q.kind==6?read_pet(r):q.kind==5?read_jokes(r):read_pack("/sdcard",q,r); }
  else {r.status=Status::NoCard;mount_failed_at.store(uint32_t(esp_timer_get_time()/1000));mount_failed.store(true);}
  if(r.ok && q.kind==5) ESP_LOGI("cyd_sd","Joke: /JOKES.TXT record=%ld of %d",r.index+1,r.count);
  else if(r.ok && q.kind==6) ESP_LOGI("cyd_sd","Pet: /PET.TXT record=%ld",r.index+1);
  else if(r.ok) ESP_LOGI("cyd_sd","Question: /PIXEL/%s record=%ld grade=%d level requested=%d",r.bank,r.index,q.grade,q.level);
  else ESP_LOGW("cyd_sd","Question fallback: %s kind=%d grade=%d level=%d",status_name(r.status),q.kind,q.grade,q.level);
  result=r;
  working.store(false,std::memory_order_release);
  vTaskDelete(nullptr);
}
inline uint32_t request(int kind,int grade,int level,uint32_t random){
  last_bank[0]=0;
  if(busy()){last_status=Status::Busy;return 0;}
  if(mount_failed.load() && uint32_t(uint32_t(esp_timer_get_time()/1000)-mount_failed_at.load())<30000U){last_status=Status::NoCard;return 0;}
  const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  const size_t free=heap_caps_get_free_size(caps),largest=heap_caps_get_largest_free_block(caps);
  // 6 KiB worker plus remaining heap for filesystem, UI and Wi-Fi. The old 32 KiB
  // gate rejected every read on real boards measured at 28 KiB with LVGL running.
  if(free<20000 || largest<8192){
    last_status=Status::LowRAM;ESP_LOGW("cyd_sd","Reader deferred: free=%lu largest=%lu",(unsigned long)free,(unsigned long)largest);return 0;
  }
  mount_failed.store(false);
  if(grade<0||grade>5)grade=2;if(level!=1&&level!=2&&level!=4)level=2;
  if(++next_token==0)++next_token;
  pending={next_token,random,kind,grade,level};
  last_status=Status::Reading;
  working.store(true,std::memory_order_release);
  if(xTaskCreate(worker,"cyd_quiz",6144,nullptr,tskIDLE_PRIORITY+1,nullptr)!=pdPASS){
    working.store(false,std::memory_order_release);last_status=Status::LowRAM;ESP_LOGW("cyd_sd","Cannot allocate SD worker");return 0;
  }
  return next_token;
}
inline bool take(uint32_t token,Record &out) {
  if(!token)return false;
  if(busy()){last_status=Status::Timeout;return false;}
  if(result.token!=token){last_status=Status::Busy;return false;}
  last_status=result.status;
  if(!result.ok)return false;
  out=result.record;strcpy(last_bank,result.bank);result.ok=false;return true;
}
inline bool take_joke(uint32_t token,Record &out,int &index,int &count){
  if(!take(token,out))return false;
  index=int(result.index)+1;count=result.count;return true;
}

}


// CYD Kids maintenance updater, adapted from Pixel Pet.
// Runs without UI components or application globals.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <esp_heap_caps.h>
#include "esphome/core/application.h"
#include "esphome/core/preferences.h"
#include "esphome/core/log.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/components/json/json_util.h"
#include "esphome/components/md5/md5.h"
#include "esphome/components/safe_mode/safe_mode.h"

// Optional private reporting, independent of the OTA preference and credentials.
namespace cydmonitor {
static constexpr uint32_t KEY=0x43594D31UL, MAGIC=0x43594D32UL;
static constexpr uint32_t PERIOD=86400UL, RETRY=14400UL;
enum Result : uint32_t { NONE=0, WAITING=1, OK=2, REJECTED=3, FAILED=4 };
struct Record {
  uint32_t magic, enabled, registered, pending, last_attempt, last_success, result;
  char token[65], version[24];
};
inline auto &pref() {
  static auto p=esphome::global_preferences->make_preference<Record>(KEY,true);
  return p;
}
inline Record read() {
  Record r{};
  if(!pref().load(&r)){r={};r.magic=MAGIC;r.enabled=1;} // First use: request approval by default.
  else if(r.magic!=MAGIC||r.token[64]!=0||r.version[23]!=0){r={};r.magic=MAGIC;}
  return r;
}
inline bool save(const Record &r) {return pref().save(&r)&&esphome::global_preferences->sync();}
inline bool has_token(const Record &r) {return strlen(r.token)==64;}
inline void normal_boot(){auto r=read();if(r.pending){r.pending=0;save(r);}}
inline bool enable(bool wifi_connected) {
  auto r=read();if(r.result==REJECTED)return false;
  if(!has_token(r)){
    if(!wifi_connected){r.enabled=1;return save(r);} // Defer token generation until Wi-Fi provides entropy.
    uint8_t bytes[32];esp_fill_random(bytes,sizeof(bytes));
    const char digits[]="0123456789abcdef";
    for(unsigned i=0;i<sizeof(bytes);i++){r.token[2*i]=digits[bytes[i]>>4];r.token[2*i+1]=digits[bytes[i]&15];}
    r.token[64]=0;r.registered=0;r.last_success=0;r.last_attempt=0;r.result=NONE;r.version[0]=0;
  }
  r.enabled=1;r.pending=0;r.last_attempt=0;
  return save(r);
}
inline bool stop(){auto r=read();r.enabled=0;r.pending=0;return save(r);}
inline bool reset(){auto r=read();if(r.enabled)return false;Record clean{};clean.magic=MAGIC;return save(clean);}
// SHA-256 of exactly 64 ASCII hex characters. Only the first 48 bits of the
// digest are shown as a comparison code; authentication uses the full random
// token and the Worker's standard SHA-256. No framework crypto header needed.
inline uint32_t code_rotr(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
inline void code_digest(const char *token,uint8_t (&digest)[6]) {
  static constexpr uint32_t k[64]={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
  };
  uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  for(unsigned block=0;block<2;block++){
    uint32_t w[64]{};
    if(block==0){
      for(unsigned j=0;j<16;j++)for(unsigned i=0;i<4;i++)
        w[j]=(w[j]<<8)|uint8_t(token[4*j+i]);
    }else{w[0]=0x80000000;w[15]=512;} // padding and original message bit length
    for(unsigned j=16;j<64;j++){
      const auto a=w[j-15],b=w[j-2];
      w[j]=w[j-16]+(code_rotr(a,7)^code_rotr(a,18)^(a>>3))+w[j-7]+(code_rotr(b,17)^code_rotr(b,19)^(b>>10));
    }
    uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
    for(unsigned j=0;j<64;j++){
      const uint32_t t1=z+(code_rotr(e,6)^code_rotr(e,11)^code_rotr(e,25))+((e&f)^(~e&g))+k[j]+w[j];
      const uint32_t t2=(code_rotr(a,2)^code_rotr(a,13)^code_rotr(a,22))+((a&b)^(a&c)^(b&c));
      z=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
  }
  for(unsigned i=0;i<6;i++)digest[i]=uint8_t(h[i/4]>>(24-8*(i%4)));
}
inline std::string code(const Record &r) {
  if(!has_token(r))return "Not registered";
  uint8_t digest[6];code_digest(r.token,digest);
  char out[17];snprintf(out,sizeof(out),"CYD-%02X%02X%02X%02X%02X%02X",digest[0],digest[1],digest[2],digest[3],digest[4],digest[5]);
  return out;
}
inline bool due(const Record &r,uint32_t now,bool manual,bool cold,const char *version) {
  if(!r.enabled||!has_token(r)||r.result==REJECTED||r.pending||!now)return false;
  if(r.last_attempt && (now<r.last_attempt || now-r.last_attempt<(manual?15UL:RETRY)))return false;
  if(manual||!r.last_success||r.result!=OK)return true;
  return now>=r.last_success&&now-r.last_success>=PERIOD;
}
inline bool request(uint32_t now,bool manual,bool cold,const char *version) {
  auto r=read();if(!due(r,now,manual,cold,version))return false;
  r.pending=1;r.last_attempt=now;return save(r);
}
inline bool take(Record &r){
  r=read();if(!r.pending||!r.enabled||!has_token(r))return false;
  r.pending=0;r.result=FAILED;return save(r);
}
inline int post(const char *base,const char *path,const char *token,const char *body) {
  char url[160],auth[72];
  if(strncmp(base,"https://",8)!=0)return -1;
  int n=snprintf(url,sizeof(url),"%s%s",base,path);if(n<0||size_t(n)>=sizeof(url))return -1;
  snprintf(auth,sizeof(auth),"Bearer %s",token);
  esp_http_client_config_t c{};c.url=url;c.timeout_ms=8000;c.buffer_size=512;c.buffer_size_tx=512;
  c.crt_bundle_attach=esp_crt_bundle_attach;c.skip_cert_common_name_check=false;c.disable_auto_redirect=true;c.keep_alive_enable=false;
  auto h=esp_http_client_init(&c);if(!h)return -1;
  esp_http_client_set_method(h,HTTP_METHOD_POST);
  esp_http_client_set_header(h,"Content-Type","application/json");
  esp_http_client_set_header(h,"Authorization",auth);
  esp_http_client_set_header(h,"Connection","close");
  esp_http_client_set_post_field(h,body,strlen(body));
  esphome::App.feed_wdt();
  int rc=esp_http_client_perform(h)==ESP_OK?esp_http_client_get_status_code(h):-1;
  esp_http_client_cleanup(h);
  esphome::App.feed_wdt();
  return rc;
}
inline void report(Record &r,const char *base,const char *version,const char *board,uint32_t now) {
  if(!r.registered) {
    int rc=post(base,"/api/enroll",r.token,"{}");
    ESP_LOGI("cyd_monitor","Enrollment HTTP %d",rc);
    if(rc==202){r.result=WAITING;save(r);return;}
    if(rc==403){r.enabled=0;r.result=REJECTED;save(r);return;}
    if(rc!=200){r.result=FAILED;save(r);return;}
    r.registered=1;
    if(!save(r))return;
  }
  char body[112];snprintf(body,sizeof(body),"{\"firmware\":\"%s\",\"board\":\"%s\"}",version,board);
  const int rc=post(base,"/api/checkin",r.token,body);
  ESP_LOGI("cyd_monitor","Check-in HTTP %d",rc);
  if(rc==200){r.result=OK;r.last_success=now;snprintf(r.version,sizeof(r.version),"%s",version);}
  else if(rc==401){r.enabled=0;r.result=REJECTED;}
  else r.result=FAILED;
  save(r);
}
inline const char *status(const Record &r) {
  if(r.result==REJECTED)return "Revoked - hold Reset";
  if(!r.enabled)return "Paused";
  if(r.result==WAITING)return "Awaiting dashboard approval";
  if(r.result==OK)return "Checked in";
  if(r.result==FAILED)return "Retry pending";
  return "Ready to register";
}
}

namespace cydmaintenance {
static constexpr uint32_t KEY = 0x43594D01UL;
static constexpr uint32_t MAGIC = 0x4359444DUL;
static constexpr uint32_t BUDGET_MS = 240000UL;
static constexpr uint32_t RETRY_SEC = 300UL;
static constexpr char TAG[] = "cyd_maint";
// Small, separately keyed preference. Existing learning and pairing keys are untouched.
struct Record {
  uint32_t magic;
  uint32_t pending;
  uint32_t requested;
  uint32_t next_allowed;
  uint32_t probe_done;
  uint32_t result; // 0 none, 1 interrupted/failed, 2 no newer version, 3 installed
};
inline esphome::ESPPreferenceObject &preference() {
  static auto p=esphome::global_preferences->make_preference<Record>(KEY,true);
  return p;
}
inline Record read_record() {
  Record r{};
  if (!preference().load(&r) || r.magic != MAGIC) r = {MAGIC,0,0,0,0,0};
  return r;
}
inline bool save_record(const Record &r) {
  return preference().save(&r) && esphome::global_preferences->sync();
}
inline void memory(const char *stage) {
  const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  ESP_LOGI(TAG, "%s: internal8 free=%lu largest=%lu minimum=%lu",stage,
    (unsigned long)heap_caps_get_free_size(caps),
    (unsigned long)heap_caps_get_largest_free_block(caps),
    (unsigned long)heap_caps_get_minimum_free_size(caps));
}
inline bool parse_version(const char *s, unsigned (&v)[3]) {
  if (!s || strlen(s)>23) return false;
  for (int i=0;i<3;i++) {
    if (*s<'0'||*s>'9') return false;
    v[i]=0;
    do { v[i]=v[i]*10U+unsigned(*s++-'0'); if (v[i]>99999U) return false; } while (*s>='0'&&*s<='9');
    if (i<2 && *s++!='.') return false;
  }
  return *s=='\0';
}
inline bool newer(const char *a, const char *b) {
  unsigned x[3],y[3];
  if (!parse_version(a,x)||!parse_version(b,y)) return false;
  for (int i=0;i<3;i++) if(x[i]!=y[i]) return x[i]>y[i];
  return false;
}
inline bool valid_md5(const char *s) {
  if (!s||strlen(s)!=32) return false;
  for (;*s;s++) if (!((*s>='0'&&*s<='9')||(*s>='a'&&*s<='f'))) return false;
  return true;
}
inline uint32_t epoch_now() {
  const auto t=std::time(nullptr);
  return t>=1700000000LL && t<=4294000000LL ? uint32_t(t):0U;
}
inline bool expired(uint32_t start) { return uint32_t(esphome::millis()-start)>=BUDGET_MS; }
// The old record layout/key is deliberately retained for seamless OTA migration.
// Ignore legacy 30-minute deadlines; derive a five-minute retry from the request.
inline bool retry_blocked(const Record &r, uint32_t now) {
  if (!now) return true;
  if (r.result!=1 || !r.requested) return false;
  if (now<r.requested) return true;
  const uint32_t deadline = r.next_allowed>r.requested && r.next_allowed-r.requested<=RETRY_SEC+240U
      ? r.next_allowed : r.requested+RETRY_SEC;
  return now<deadline;
}
// Schedule is persisted through maintenance software restarts. A cold power-on
// may override a recent successful check, but not the short failed-job guard.
static constexpr uint32_t CHECK_INTERVAL_SEC=21600UL;
inline bool check_due_at(const Record &r,uint32_t now,bool cold_start) {
  if(!now || retry_blocked(r,now))return false;
  if(cold_start || !r.requested || r.result==0)return true;
  return now>=r.requested && now-r.requested>=CHECK_INTERVAL_SEC;
}
inline bool check_due(uint32_t now,bool cold_start) {
  return check_due_at(read_record(),now,cold_start);
}
inline bool request(uint32_t now, bool probe) {
  if (!now) return false;
  // Do not deliberately reboot an unconfirmed image.
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(),&state)==ESP_OK && state==ESP_OTA_IMG_PENDING_VERIFY) return false;
  auto r=read_record();
  if (retry_blocked(r,now)) return false;
  r.pending=1; r.requested=now; r.next_allowed=now+RETRY_SEC; r.result=1;
  if (probe) r.probe_done=1;
  return save_record(r);
}
inline void normal_boot() {
  auto r=read_record();
  bool changed=false;
  if (r.pending) { r.pending=0; changed=true; } // ordinary boot never consumes a stale job
  if (r.result==2 || r.result==3) { if(r.next_allowed) { r.next_allowed=0; changed=true; } }
  else if (r.result==1 && r.requested && r.next_allowed-r.requested>RETRY_SEC+240U) {
    r.next_allowed=r.requested+RETRY_SEC; changed=true;
  }
  if (changed) save_record(r);
  memory("Normal boot (interface loaded)");
  if (r.result) ESP_LOGI(TAG,"Last maintenance result=%lu; retry until epoch=%lu",(unsigned long)r.result,(unsigned long)r.next_allowed);
}
// One client at a time, explicit certificate bundle, hostname verification on, no redirects.
class Client {
 public:
  esp_http_client_handle_t h=nullptr;
  ~Client() { if(h) { esp_http_client_close(h); esp_http_client_cleanup(h); } }
  int64_t open(const char *url) {
    if (!url || strncmp(url,"https://",8)!=0) return -1;
    esp_http_client_config_t c{};
    c.url=url; c.timeout_ms=8000; c.buffer_size=512; c.buffer_size_tx=512;
    c.crt_bundle_attach=esp_crt_bundle_attach; c.skip_cert_common_name_check=false;
    c.disable_auto_redirect=true; c.keep_alive_enable=false;
    h=esp_http_client_init(&c);
    if(!h) return -1;
    esp_http_client_set_header(h,"Accept-Encoding","identity");
    esp_http_client_set_header(h,"Cache-Control","no-cache");
    esp_http_client_set_header(h,"Connection","close");
    esphome::App.feed_wdt();
    if(esp_http_client_open(h,0)!=ESP_OK) return -1;
    esphome::App.feed_wdt();
    auto n=esp_http_client_fetch_headers(h);
    if(esp_http_client_get_status_code(h)!=200 || n<=0) return -1;
    return n;
  }
  int read(uint8_t *buf, size_t n) {
    esphome::App.feed_wdt();
    return esp_http_client_read(h,reinterpret_cast<char *>(buf),int(n));
  }
};
struct Target { char version[24]{}; char url[192]{}; char md5[33]{}; };
// Parse and validate only the ESP32 entry in the trusted, bounded manifest.
inline bool manifest(const char *source,const char *base,const char *variant,Target &t,uint32_t start) {
  std::string body;
  {
    Client c;
    const auto n=c.open(source);
    if(n<=0 || n>4096) { ESP_LOGW(TAG,"Manifest HTTP/length failure"); return false; }
    body.resize(size_t(n));
    size_t got=0;
    while(got<body.size()&&!expired(start)) {
      int k=c.read(reinterpret_cast<uint8_t *>(&body[got]),std::min(size_t(512),body.size()-got));
      if(k<=0) return false;
      got+=size_t(k);
    }
    if(got!=body.size() || !esp_http_client_is_complete_data_received(c.h)) return false;
  } // free TLS client before JSON parsing and before binary TLS connection
  memory("Manifest TLS closed");
  return esphome::json::parse_json(body,[&](JsonObject root)->bool {
    const char *version=root["version"].as<const char *>();
    unsigned parsed[3];
    if(!parse_version(version,parsed)) return false;
    char expected[192];
    const int count=snprintf(expected,sizeof(expected),"%s%s.%s.ota.bin",base,variant,version);
    if(count<0||size_t(count)>=sizeof(expected)) return false;
    for(JsonObject b:root["builds"].as<JsonArray>()) {
      const char *family=b["chipFamily"].as<const char *>();
      if(!family||strcmp(family,"ESP32")!=0) continue;
      JsonObject ota=b["ota"].as<JsonObject>();
      const char *path=ota["path"].as<const char *>();
      const char *md5=ota["md5"].as<const char *>();
      if(!path||strcmp(path,expected)!=0||!valid_md5(md5)) return false;
      const int written=snprintf(t.url,sizeof(t.url),"%s",expected);
      if(written<0||size_t(written)>=sizeof(t.url)) return false;
      snprintf(t.version,sizeof(t.version),"%s",version);
      snprintf(t.md5,sizeof(t.md5),"%s",md5);
      return true;
    }
    return false;
  });
}
inline bool install(const Target &target,uint32_t start) {
  const auto *part=esp_ota_get_next_update_partition(nullptr);
  if(!part || part==esp_ota_get_running_partition()) return false;
  esp_ota_handle_t handle=0;
  bool begun=false, complete=false;
  {
    Client c;
    memory("Before binary TLS");
    const auto n=c.open(target.url);
    if(n<=0||uint64_t(n)>part->size||expired(start)) { ESP_LOGW(TAG,"Binary HTTP/partition length failure"); return false; }
    memory("Binary TLS connected");
    esphome::App.feed_wdt();
    if(esp_ota_begin(part,size_t(n),&handle)!=ESP_OK) return false;
    begun=true;
    esphome::md5::MD5Digest digest; digest.init();
    uint8_t buf[512]; size_t done=0; unsigned next=0;
    while(done<size_t(n)&&!expired(start)) {
      int k=c.read(buf,std::min(sizeof(buf),size_t(n)-done));
      if(k<=0) { ESP_LOGW(TAG,"Read failed at %lu bytes",(unsigned long)done); break; }
      digest.add(buf,size_t(k));
      if(esp_ota_write(handle,buf,size_t(k))!=ESP_OK) { ESP_LOGW(TAG,"Flash write failed"); break; }
      done+=size_t(k);
      unsigned percent=unsigned(done*100ULL/uint64_t(n));
      if(percent>=next) { ESP_LOGI(TAG,"OTA progress %u%%",percent); memory("During download"); next=(percent/10+1)*10; }
      esphome::App.feed_wdt();
      esphome::delay(1);
    }
    if(done==size_t(n)&&esp_http_client_is_complete_data_received(c.h)&&!expired(start)) {
      digest.calculate(); char hex[33]{}; digest.get_hex(hex);
      complete=strcmp(hex,target.md5)==0;
      if(!complete) ESP_LOGE(TAG,"MD5 mismatch; refusing image");
    }
  }
  // TLS has been freed before validating image / changing boot partition.
  if(!complete) { if(begun) esp_ota_abort(handle); return false; }
  esphome::App.feed_wdt();
  if(esp_ota_end(handle)!=ESP_OK) { ESP_LOGE(TAG,"ESP image validation failed"); return false; }
  if(esp_ota_set_boot_partition(part)!=ESP_OK) { ESP_LOGE(TAG,"Boot partition selection failed"); return false; }
  ESP_LOGI(TAG,"Image verified; new boot partition selected");
  return true;
}
inline void run(esphome::wifi::WiFiComponent *wifi,const char *current,const char *source,const char *base,const char *variant,const char *monitor_base) {
  auto r=read_record();
  cydmonitor::Record monitor{};
  const bool report_requested=cydmonitor::take(monitor);
  const bool ota_requested=r.pending;
  if(!ota_requested && !report_requested) { ESP_LOGW(TAG,"Ordinary Safe Mode; no maintenance job"); return; }
  // Consume before networking. A crash or power loss cannot replay this job on every boot.
  if(ota_requested) {
    r.pending=0; r.result=1;
    if(!save_record(r)) { ESP_LOGE(TAG,"Cannot consume request; leaving Safe Mode recovery active"); return; }
  }
  const uint32_t start=esphome::millis();
  memory("Maintenance boot (no LVGL)");
  if (!wifi) { ESP_LOGE(TAG,"Wi-Fi component missing"); esphome::App.safe_reboot(); return; }
  wifi->enable();
  while(!wifi->is_connected() && uint32_t(esphome::millis()-start)<45000UL) {
    esphome::App.loop(); // App.setup() has completed for the Safe Mode components only
    esphome::delay(10);
  }
  const uint32_t now=epoch_now();
  if(ota_requested && wifi->is_connected()&&now&&now+120U>=r.requested&&now<=r.requested+600U) {
    memory("Wi-Fi ready; before manifest");
    Target t;
    if(manifest(source,base,variant,t,start)) {
      ESP_LOGI(TAG,"Installed=%s server=%s",current,t.version);
      if(!newer(t.version,current)) { r.result=2; ESP_LOGI(TAG,"No newer firmware; returning to normal mode"); }
      else if(install(t,start)) r.result=3;
    } else ESP_LOGW(TAG,"Manifest failed; retaining current firmware");
  } else if(ota_requested) ESP_LOGW(TAG,"Wi-Fi or retained clock not ready; returning to normal mode");
  // OTA takes priority. After installing a new version, report that version on the next normal boot.
  if(report_requested && wifi->is_connected() && now && ( !ota_requested || r.result!=3 ) && !expired(start))
    cydmonitor::report(monitor,monitor_base,current,variant,epoch_now());
  else if(report_requested && ota_requested && r.result==3) {monitor.last_attempt=0;cydmonitor::save(monitor);}
  // No lockout after a successful install or a valid no-update response.
  // A failed attempt waits five minutes from completion (or request if clock unavailable).
  const uint32_t finished=epoch_now();
  if(ota_requested) {
    r.next_allowed = r.result==1 ? (finished ? finished : r.requested)+RETRY_SEC : 0U;
    if(finished) r.requested=finished;
    if(!save_record(r)) ESP_LOGW(TAG,"Could not save result; attempt retry already persisted");
  }
  memory("Maintenance complete");
  ESP_LOGI(TAG,"Maintenance result=%lu; rebooting",(unsigned long)r.result);
  esphome::App.safe_reboot();
}
} // namespace cydmaintenance

// Small, offline arcade state machine. No heap allocations, SD or network calls.
namespace cydgames {
enum Mode { MEMORY=0, COLORS=1, STARS=2 };
enum Feedback { READY, PICK, MATCH, MISS, NICE, WRONG, FINISHED, TIME_UP };
struct Update { bool changed=false; int reward=0; int sound=0; };
struct Game {
  int mode=MEMORY, feedback=READY, score=0, first=-1, second=-1, target=0;
  bool done=false;
  uint8_t board[6]={0,1,2,0,1,2}, matched=0;
  uint32_t flip_at=0, start_at=0, move_at=0;
  int seconds=25;
  uint32_t rng=1;
  uint32_t next() { rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5; return rng; }
  void shuffle() {
    for(int i=5;i>0;--i) { int j=next()%(i+1); auto a=board[i]; board[i]=board[j]; board[j]=a; }
  }
  int another(int previous) { return (previous+1+next()%5)%6; }
  void start(int m,uint32_t now,uint32_t seed) {
    *this=Game{}; mode=m>=MEMORY&&m<=STARS?m:MEMORY; rng=seed?seed:1;
    start_at=move_at=now;
    for(int i=0;i<6;++i) board[i]=mode==MEMORY?i%3:i;
    shuffle(); target=next()%6;
  }
  Update finish(int reward,int f=FINISHED) {
    if(done) return {};
    done=true; feedback=f; return {true,reward,reward?1:0};
  }
  Update tick(uint32_t now,bool touching=false) {
    if(done) return {};
    if(mode==MEMORY && second>=0 && uint32_t(now-flip_at)>=900) {
      first=second=-1; feedback=READY; return {true,0,0};
    }
    if(mode!=STARS) return {};
    int remaining=25-int(std::min<uint32_t>(25,uint32_t(now-start_at)/1000));
    if(!remaining){seconds=0;return finish(score>=3?1:0,TIME_UP);}
    bool changed=remaining!=seconds; seconds=remaining;
    if(!touching && uint32_t(now-move_at)>=2000) {
      target=another(target); move_at=now; changed=true;
    }
    return {changed,0,0};
  }
  Update tap(int i,uint32_t now) {
    if(done||i<0||i>=6)return {};
    if(mode==MEMORY) {
      if(second>=0||i==first||(matched&(1<<i)))return {};
      if(first<0){first=i;feedback=PICK;return {true,0,0};}
      if(board[first]==board[i]){
        matched|=(1<<first)|(1<<i); first=-1; ++score;
        if(score==3)return finish(3);
        feedback=MATCH;return {true,0,1};
      }
      second=i;flip_at=now;feedback=MISS;return {true,0,-1};
    }
    if(mode==COLORS) {
      if(board[i]!=target){feedback=WRONG;return {true,0,-1};}
      if(++score>=5)return finish(2);
      target=another(target);shuffle();feedback=NICE;return {true,0,1};
    }
    if(uint32_t(now-start_at)>=25000)return tick(now,true);
    if(i!=target){feedback=WRONG;return {true,0,0};}
    if(++score>=6)return finish(2);
    target=another(target);move_at=now;feedback=NICE;return {true,0,1};
  }
};
static Game arcade;
} // namespace cydgames

// Arcade widgets are allocated only on demand, then freed before SD reads.
#include "lvgl.h"
namespace cydgames {
struct View {
  lv_obj_t *root=nullptr, *title=nullptr, *prompt=nullptr, *score=nullptr,
      *feedback=nullptr, *again=nullptr;
  lv_obj_t *cells[6]{}, *labels[6]{};
  bool menu=false;
  int command=-1;
  static void click(lv_event_t *e);
  void clear() {
    if(!root)return;
    auto *old=root;
    *this=View{};
    lv_obj_clean(old);
    ESP_LOGI("cyd_arcade","Widgets freed: free=%lu largest=%lu",
      (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
      (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  }
  void begin(lv_obj_t *parent, bool is_menu) {clear();root=parent;menu=is_menu;}
  static lv_obj_t *label(lv_obj_t *parent,const char *word,int x,int y,int w,
      const lv_font_t *font=&lv_font_montserrat_14,uint32_t color=0xF5F8FC) {
    auto *o=lv_label_create(parent);
    lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);
    lv_obj_set_style_text_font(o,font,LV_PART_MAIN);
    lv_obj_set_style_text_color(o,lv_color_hex(color),LV_PART_MAIN);
    lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);
    lv_label_set_long_mode(o,LV_LABEL_LONG_CLIP);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);
    lv_label_set_text(o,word);
    return o;
  }
  static lv_obj_t *button(lv_obj_t *parent,int x,int y,int w,int h,uint32_t color,int action) {
    auto *o=lv_obj_create(parent);
    lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
    lv_obj_set_style_bg_color(o,lv_color_hex(color),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_MAIN);
    lv_obj_set_style_radius(o,12,LV_PART_MAIN);
    lv_obj_set_style_pad_all(o,0,LV_PART_MAIN);
    lv_obj_set_style_border_width(o,0,LV_PART_MAIN);
    lv_obj_set_style_shadow_width(o,0,LV_PART_MAIN);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(o,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(action+1)));
    return o;
  }
  void back(int action) {
    auto *b=button(root,6,6,54,34,0x425F78,action);
    label(b,"Back",2,8,50,&lv_font_montserrat_12);
  }
  void show_menu(lv_obj_t *parent,int32_t coins) {
    begin(parent,true);back(100);
    label(root,"Games",64,10,168,&lv_font_montserrat_20);
    label(root,"Earn coins for Pixel!",6,47,228,&lv_font_montserrat_14,0xF5C95D);
    const char *icons[]={"A A","R G B","*","?"};
    const char *names[]={"Memory","Color Hunt","Star Catch","Quiz"};
    const char *subs[]={"Find pairs","Find colors","Tap the star","SD questions"};
    const uint32_t colors[]={0x7756A7,0x23796B,0x9D6628,0x366DA0};
    for(int i=0;i<4;++i){
      auto *b=button(root,8+(i%2)*114,74+(i/2)*112,110,104,colors[i],101+i);
      label(b,icons[i],2,9,106,&lv_font_montserrat_24);
      label(b,names[i],2,49,106);label(b,subs[i],2,74,106,&lv_font_montserrat_12);
    }
    char tmp[32];snprintf(tmp,sizeof(tmp),"Coins: %ld",(long)coins);
    label(root,tmp,8,303,224,&lv_font_montserrat_12,0xF5C95D);
  }
  void show_game(lv_obj_t *parent) {
    begin(parent,false);back(105);
    title=label(root,"Memory Match",64,10,170,&lv_font_montserrat_18);
    prompt=label(root,"Find the pairs",8,50,224);
    score=label(root,"",8,73,224,&lv_font_montserrat_14,0xF5C95D);
    for(int i=0;i<6;++i){
      cells[i]=button(root,4+i%3*78,96+i/3*76,76,68,0x425F78,i);
      lv_obj_set_ext_click_area(cells[i],1); // No overlap with neighboring tiles.
      lv_obj_add_flag(cells[i],LV_OBJ_FLAG_PRESS_LOCK);
      labels[i]=label(cells[i],"?",0,24,76,&lv_font_montserrat_18);
    }
    feedback=label(root,"Tap to play",6,249,228);
    auto *b=button(root,8,276,224,36,0x38668A,106);
    again=label(b,"Restart",2,8,220);
  }
};
static View view;
inline void View::click(lv_event_t *e) {
  // Event callbacks never delete or rebuild widgets. Main-loop tick handles commands.
  if(view.root && view.command<0)
    view.command=int(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)))-1;
}
} // namespace cydgames


// Immutable artwork lives in flash; decorative shapes do not allocate LVGL objects.
namespace cydart {
struct Shape { int16_t x,y,w,h,r; uint32_t color; };
struct Group { const Shape *shapes; size_t count; bool pixel; };
inline void rect(lv_layer_t *layer,const lv_area_t &origin,const Shape &s) {
  lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d);
  d.bg_color=lv_color_hex(s.color); d.bg_opa=LV_OPA_COVER; d.radius=s.r;
  lv_area_t a={origin.x1+s.x,origin.y1+s.y,origin.x1+s.x+s.w-1,origin.y1+s.y+s.h-1};
  lv_draw_rect(layer,&d,&a);
}
inline void draw(lv_event_t *e) {
  auto *obj=lv_event_get_target_obj(e); auto *layer=lv_event_get_layer(e);
  auto *g=static_cast<const Group*>(lv_event_get_user_data(e));
  if(!obj||!layer||!g)return;
  lv_area_t origin; lv_obj_get_content_coords(obj,&origin);
  for(size_t i=0;i<g->count;i++)rect(layer,origin,g->shapes[i]);
}
inline void attach(lv_obj_t *obj,const Group *g) {
  lv_obj_add_event_cb(obj,draw,LV_EVENT_DRAW_MAIN_END,const_cast<Group*>(g));
}
inline constexpr Shape shapes_0[]={
  {15,15,11,15,5,0xF5F8FC},
  {27,10,10,17,5,0xF5F8FC},
  {39,15,11,15,5,0xF5F8FC},
  {15,31,34,23,12,0xF5F8FC},
};
inline constexpr Group group_0={shapes_0,sizeof(shapes_0)/sizeof(Shape),false};
inline constexpr Shape shapes_1[]={
  {6,19,50,27,12,0xF5F8FC},
  {13,29,15,4,2,0x493C79},
  {18,24,4,15,2,0x493C79},
  {38,24,7,7,3,0xD55D77},
  {45,32,7,7,3,0x493C79},
};
inline constexpr Group group_1={shapes_1,sizeof(shapes_1)/sizeof(Shape),false};
inline constexpr Shape shapes_2[]={
  {25,8,12,23,3,0xF5F8FC},
  {22,8,18,5,2,0xF5F8FC},
  {13,25,36,28,13,0xF5F8FC},
  {18,36,26,12,6,0x45C0CA},
  {24,29,5,5,2,0x45C0CA},
  {34,24,4,4,2,0x45C0CA},
};
inline constexpr Group group_2={shapes_2,sizeof(shapes_2)/sizeof(Shape),false};
inline constexpr Shape shapes_3[]={
  {9,15,21,34,4,0xF5F8FC},
  {32,15,21,34,4,0xF5F8FC},
  {13,22,13,3,1,0x287B45},
  {13,30,13,3,1,0x287B45},
  {36,22,13,3,1,0x287B45},
  {36,30,13,3,1,0x287B45},
};
inline constexpr Group group_3={shapes_3,sizeof(shapes_3)/sizeof(Shape),false};
inline constexpr Shape shapes_4[]={
  {9,9,44,44,22,0xFFE58A},
  {21,21,5,6,3,0x754721},
  {36,21,5,6,3,0x754721},
  {20,34,22,9,4,0x754721},
  {23,34,16,3,1,0xF5F8FC},
};
inline constexpr Group group_4={shapes_4,sizeof(shapes_4)/sizeof(Shape),false};
inline constexpr Shape shapes_5[]={
  {13,16,37,3,1,0xD5DAFA},
  {18,13,10,10,5,0xF5F8FC},
  {13,30,37,3,1,0xD5DAFA},
  {35,27,10,10,5,0xF5F8FC},
  {13,44,37,3,1,0xD5DAFA},
  {22,41,10,10,5,0xF5F8FC},
};
inline constexpr Group group_5={shapes_5,sizeof(shapes_5)/sizeof(Shape),false};
inline constexpr Shape shapes_6[]={
  {15,24,32,25,3,0xF5F8FC},
  {20,17,22,10,3,0xF5F8FC},
  {25,12,12,8,3,0xF5F8FC},
  {27,34,8,15,2,0x23364A},
};
inline constexpr Group group_6={shapes_6,sizeof(shapes_6)/sizeof(Shape),false};
inline constexpr Shape shapes_7[]={
  {20,20,22,22,11,0xF5F8FC},
  {29,7,4,8,2,0xF5F8FC},
  {29,47,4,8,2,0xF5F8FC},
  {7,29,8,4,2,0xF5F8FC},
  {47,29,8,4,2,0xF5F8FC},
  {13,13,6,6,2,0xF5F8FC},
  {43,13,6,6,2,0xF5F8FC},
  {13,43,6,6,2,0xF5F8FC},
  {43,43,6,6,2,0xF5F8FC},
};
inline constexpr Group group_7={shapes_7,sizeof(shapes_7)/sizeof(Shape),false};
inline constexpr Shape shapes_8[]={
  {10,13,42,5,2,0xF5F8FC},
  {17,24,28,5,2,0xF5F8FC},
  {24,35,14,5,2,0xF5F8FC},
  {28,46,6,6,3,0xF5F8FC},
};
inline constexpr Group group_8={shapes_8,sizeof(shapes_8)/sizeof(Shape),false};
inline constexpr Shape shapes_9[]={
  {15,24,32,25,3,0xF5F8FC},
  {20,17,22,10,3,0xF5F8FC},
  {25,12,12,8,3,0xF5F8FC},
  {27,34,8,15,2,0x23364A},
};
inline constexpr Group group_9={shapes_9,sizeof(shapes_9)/sizeof(Shape),false};
inline constexpr Shape shapes_10[]={
  {11,17,40,4,2,0xF5F8FC},
  {11,29,40,4,2,0xF5F8FC},
  {11,41,40,4,2,0xF5F8FC},
  {18,13,11,11,5,0xE1D5FF},
  {34,25,11,11,5,0xE1D5FF},
  {23,37,11,11,5,0xE1D5FF},
};
inline constexpr Group group_10={shapes_10,sizeof(shapes_10)/sizeof(Shape),false};
inline constexpr Shape shapes_11[]={
  {13,12,22,7,3,0x89C6CD},
  {22,8,16,13,6,0x89C6CD},
  {169,17,13,13,6,0xF5D77A},
  {188,36,5,5,2,0xCAE9E4},
  {32,44,4,4,2,0xCAE9E4},
  {9,68,22,4,2,0x80BDAC},
  {0,94,214,27,11,0x22584F},
  {0,106,214,13,6,0x1B453E},
  {17,95,22,6,3,0x519B78},
  {163,94,24,7,3,0x519B78},
  {53,99,109,9,5,0x15283A},
  {61,13,26,35,11,0x66C9B8},
  {127,13,26,35,11,0x66C9B8},
  {67,19,14,24,6,0xA9F1D8},
  {133,19,14,24,6,0xA9F1D8},
  {55,29,104,72,28,0x67D6C1},
  {68,40,78,45,22,0xD4F8E7},
  {79,49,14,20,7,0x173145},
  {121,49,14,20,7,0x173145},
  {81,52,5,6,2,0xFFFFFF},
  {124,52,5,6,2,0xFFFFFF},
  {71,70,14,6,2,0xF2A8B2},
  {130,70,14,6,2,0xF2A8B2},
  {101,70,12,6,2,0x244655},
  {68,86,25,19,8,0x4FBCAD},
  {121,86,25,19,8,0x4FBCAD},
  {71,90,12,4,1,0xA7F3D8},
  {124,90,12,4,1,0xA7F3D8},
};
inline constexpr Group group_11={shapes_11,sizeof(shapes_11)/sizeof(Shape),true};
inline constexpr Shape shapes_12[]={
  {3,1,40,4,2,0xFFF0AA},
  {0,8,46,4,2,0xBD7A25},
};
inline constexpr Group group_12={shapes_12,sizeof(shapes_12)/sizeof(Shape),false};
}

// Pixel Pet: persistent age/care state lives in YAML preferences; art uses the
// same original flash-resident rounded shapes, with proportional growth.
namespace cydpet {
inline int stage(int32_t age){return age>=10080?3:age>=4320?2:age>=1440?1:0;}
inline const char *stage_name(int32_t age){static const char *names[]={"Baby","Kid","Teen","Adult"};return names[stage(age)];}
inline int level(int32_t xp){return 1+std::min<int32_t>(99,std::max<int32_t>(0,xp)/30);}
inline int32_t age_step(int32_t *g,uint32_t uptime_minutes,int32_t epoch_minutes) {
  // Minutes accumulated before NTP are credited once, including across reboot.
  int64_t elapsed=uptime_minutes;
  if(epoch_minutes>0){
    if(g[2]>0 && epoch_minutes>=g[2])
      elapsed=std::max<int64_t>(0,int64_t(epoch_minutes)-g[2]-g[3]);
    g[2]=epoch_minutes;g[3]=0;
  }else g[3]=std::min<int64_t>(5256000,int64_t(g[3])+uptime_minutes);
  elapsed=std::min<int64_t>(elapsed,43200); // maximum 30 days catch-up per sync
  const int32_t before=g[0];
  g[0]=std::min<int64_t>(5256000,int64_t(std::max<int32_t>(0,before))+elapsed);
  return g[0]-before;
}
inline int growth=0,theme=0,equipped=0;
inline bool eyes_closed=false,smiling=false,departed=false;
inline uint32_t theme_color(){static const uint32_t colors[]={0x416483,0x487B73,0x343D70,0x876442};return colors[std::clamp(theme,0,3)];}
inline void draw(lv_event_t *e){
  auto *obj=lv_event_get_target_obj(e);auto *layer=lv_event_get_layer(e);
  if(!obj||!layer)return;
  lv_area_t origin;lv_obj_get_content_coords(obj,&origin);
  auto box=[&](int x,int y,int w,int h,int r,uint32_t color){
    cydart::Shape s{int16_t(x),int16_t(y),int16_t(w),int16_t(h),int16_t(r),color};cydart::rect(layer,origin,s);
  };
  for(size_t i=0;i<10;i++){
    auto s=cydart::shapes_11[i];
    if(theme==2 && i==2)s.color=0xF5E3AE;
    if(theme==1 && i>=6)s.color=i==6?0x347151:i==7?0x25553C:0x76BE74;
    if(theme==3 && i>=6)s.color=i==6?0x8D6338:i==7?0x694827:0xD5A95E;
    cydart::rect(layer,origin,s);
  }
  if(departed){
    // A calm memorial star over the original scenery, no distressing imagery.
    box(97,41,20,50,8,0xF5D77A);box(82,56,50,20,8,0xF5D77A);
    box(101,59,12,12,5,0xFFF1B8);return;
  }
  const int scale[]={60,76,89,100};int z=scale[std::clamp(growth,0,3)];
  auto scaled=[&](int x,int y,int w,int h,int r,uint32_t color){
    box(107+(x-107)*z/100,106+(y-106)*z/100,std::max(1,w*z/100),std::max(1,h*z/100),r*z/100,color);
  };
  for(size_t i=10;i<sizeof(cydart::shapes_11)/sizeof(cydart::Shape);++i){
    auto s=cydart::shapes_11[i];
    if(eyes_closed&&(i==19||i==20))continue;
    if(eyes_closed&&(i==17||i==18)){s.y+=9;s.h=4;s.r=2;}
    if(smiling&&i==23){s.x=98;s.w=18;s.h=9;}
    scaled(s.x,s.y,s.w,s.h,s.r,s.color);
  }
  if(equipped==1){scaled(85,8,45,11,4,0xF5C95D);scaled(77,17,61,5,2,0xBD7A25);}
  else if(equipped==2){scaled(91,21,16,13,5,0xF783AF);scaled(107,21,16,13,5,0xF783AF);scaled(104,24,8,7,3,0xFFD0E1);}
  else if(equipped==3){scaled(104,5,6,22,3,0x487C99);scaled(100,1,14,12,6,0xF5D77A);}
  // Garden grows alongside Pixel; no bitmap, extra widgets or allocation.
  if(growth>=1){box(185,81,14,14,3,0xC78A58);box(191,68,3,15,1,0x70C88C);box(181,72,11,6,3,0x8ED4A0);}
  if(growth>=2)box(193,65,10,6,3,0x8ED4A0);
  if(growth>=3){box(186,57,13,13,6,0xF5C95D);box(190,61,5,5,2,0xFFF2B5);}
}
inline void attach(lv_obj_t *obj){lv_obj_add_event_cb(obj,draw,LV_EVENT_DRAW_MAIN_END,nullptr);}
}

// Offline reminder is a transient launcher modal; no permanent LVGL widgets.
namespace cydwifi {
struct Reminder {
  static constexpr uint32_t first_delay=60000UL, period=3UL*60UL*60UL*1000UL;
  bool started=false,pending=false;
  uint32_t last_check=0;
  int command=0;
  lv_obj_t *root=nullptr;
  void check(uint32_t now,bool connected) {
    if(connected)pending=false;
    if((!started && now>=first_delay)||(started && uint32_t(now-last_check)>=period)){
      started=true;last_check=now;pending=!connected;
    }
  }
  void dismiss(){pending=false;command=0;}
  void close(){if(root){lv_obj_delete(root);root=nullptr;}}
  static lv_obj_t *box(lv_obj_t *parent,int x,int y,int w,int h,uint32_t color,int radius,lv_opa_t opa=LV_OPA_COVER) {
    auto *o=lv_obj_create(parent);
    lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
    lv_obj_set_style_bg_color(o,lv_color_hex(color),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(o,opa,LV_PART_MAIN);
    lv_obj_set_style_radius(o,radius,LV_PART_MAIN);
    lv_obj_set_style_pad_all(o,0,LV_PART_MAIN);
    lv_obj_set_style_border_width(o,0,LV_PART_MAIN);
    lv_obj_set_style_shadow_width(o,0,LV_PART_MAIN);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);
    return o;
  }
  void show(lv_obj_t *screen) {
    if(root)return;
    root=box(screen,0,0,240,320,0x08111C,0,LV_OPA_70);
    auto *panel=box(root,12,80,216,160,0x243E58,15);
    cydgames::View::label(panel,"Wi-Fi not connected",8,13,200,&lv_font_montserrat_18);
    auto *body=cydgames::View::label(panel,"Ask a parent to connect to Wi-Fi.\nYou can keep playing offline.",10,48,196,&lv_font_montserrat_14,0xE0EAF4);
    lv_label_set_long_mode(body,LV_LABEL_LONG_WRAP);
    auto *later=box(panel,10,112,92,38,0x50677D,9);
    auto *parents=box(panel,114,112,92,38,0x397DAE,9);
    cydgames::View::label(later,"Later",2,10,88);
    cydgames::View::label(parents,"Parents",2,10,88);
    lv_obj_add_event_cb(later,[](lv_event_t *e){static_cast<Reminder*>(lv_event_get_user_data(e))->command=1;},LV_EVENT_CLICKED,this);
    lv_obj_add_event_cb(parents,[](lv_event_t *e){static_cast<Reminder*>(lv_event_get_user_data(e))->command=2;},LV_EVENT_CLICKED,this);
  }
};
inline Reminder reminder{};
} // namespace cydwifi

// A small, transient Wi-Fi picker. ESPHome owns the radio and persistence;
// the scan-completion handler only signals the main loop (never accesses LVGL).
#include "esp_event.h"
#include "esp_wifi.h"
namespace cydwifi {
struct Picker {
  struct Network { char ssid[33]{}; int8_t rssi=-127; bool secured=true; };
  std::array<Network,16> networks{};
  int count=0, offset=0, selected=-1, command=0;
  enum Mode { LIST, SCAN, PASSWORD, CONNECTING } mode=LIST;
  lv_obj_t *root=nullptr,*status=nullptr,*input=nullptr,*connection=nullptr,*reveal_label=nullptr;
  bool revealed=false;
  char ip[48]{};
  uint32_t started=0, event_seen=0;
  std::atomic<bool> scan_done{false};
  std::atomic<bool> scan_ok{false};
  esp_event_handler_instance_t scan_handler=nullptr;
  char requested[33]{}, secret[65]{};
  static auto *wifi(){return esphome::wifi::global_wifi_component;}
  static void scan_event(void *arg,esp_event_base_t,int32_t,void *data){
    auto *p=static_cast<Picker*>(arg);
    auto *e=static_cast<wifi_event_sta_scan_done_t*>(data);
    p->scan_ok.store(e && e->status==0);
    p->scan_done.store(true);
  }
  void end_scan(){
    if(scan_handler){esp_event_handler_instance_unregister(WIFI_EVENT,WIFI_EVENT_SCAN_DONE,scan_handler);scan_handler=nullptr;}
    wifi()->set_keep_scan_results(false);
  }
  void erase_secret(){volatile char *p=secret;for(size_t i=0;i<sizeof(secret);++i)p[i]=0;}
  void clear_ui(){
    if(input)lv_textarea_set_text(input,"");
    if(root)lv_obj_delete(root);
    root=nullptr;status=nullptr;input=nullptr;connection=nullptr;reveal_label=nullptr;revealed=false;command=0;
  }
  void rollback(){
    // The new password hasn't been saved. Reload the previous flash credentials.
    wifi()->disable();wifi()->clear_sta();wifi()->enable();
    erase_secret();requested[0]=0;
  }
  void close(){
    if(mode==SCAN)end_scan();
    if(mode==CONNECTING)rollback();
    clear_ui();mode=LIST;count=0;offset=0;selected=-1;erase_secret();
  }
  void base(lv_obj_t *screen){
    clear_ui();
    root=Reminder::box(screen,0,48,240,272,0x182D43,0);
  }
  lv_obj_t *label(const char *s,int x,int y,int w,const lv_font_t *font=&lv_font_montserrat_14,uint32_t c=0xF5F8FC){
    return cydgames::View::label(root,s,x,y,w,font,c);
  }
  lv_obj_t *button(const char *s,int x,int y,int w,int h,int action,uint32_t c=0x315B80){
    auto *b=Reminder::box(root,x,y,w,h,c,8);
    auto *caption=cydgames::View::label(b,s,3,(h-16)/2,w-6,&lv_font_montserrat_14);
    lv_obj_add_event_cb(b,[](lv_event_t *e){picker_command(int(intptr_t(lv_event_get_user_data(e))));},
                        LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(action)));
    return caption;
  }
  static void picker_command(int value);
  void list(lv_obj_t *screen,const char *message=nullptr){
    mode=LIST;base(screen);
    char ssid[esphome::wifi::SSID_BUFFER_SIZE],line[65];
    auto *w=wifi();
    if(w->is_connected())snprintf(line,sizeof(line),"Connected: %s",w->wifi_ssid_to(ssid));
    else snprintf(line,sizeof(line),"Wi-Fi offline");
    connection=label(line,6,3,228,&lv_font_montserrat_14,w->is_connected()?0x6DDA99:0xF5C95D);
    status=label(message?message:(w->is_connected() && ip[0]?ip:(count?"Select a network":"Scan for nearby networks")),6,25,228,&lv_font_montserrat_12);
    button("Scan again",6,47,228,36,1,0x397DAE);
    for(int i=0;i<4 && offset+i<count;++i){
      auto &n=networks[offset+i]; int y=87+i*37;
      auto *b=Reminder::box(root,6,y,228,34,0x294862,7);
      auto *name=cydgames::View::label(b,n.ssid,7,4,155,&lv_font_montserrat_14);
      lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_LEFT,LV_PART_MAIN);
      char sig[22];snprintf(sig,sizeof(sig),"%s %s",n.secured?"Lock":"Open",n.rssi>=-60?"+++":n.rssi>=-75?"++":"+");
      cydgames::View::label(b,sig,160,8,65,&lv_font_montserrat_12,0xC1D7ED);
      lv_obj_add_event_cb(b,[](lv_event_t *e){picker_command(int(intptr_t(lv_event_get_user_data(e))));},
                          LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(100+offset+i)));
    }
    if(offset>0)button("Previous",6,237,108,31,2);
    if(offset+4<count)button("More",126,237,108,31,3);
  }
  void scan(lv_obj_t *screen,uint32_t now){
    count=0;offset=0;selected=-1;mode=SCAN;base(screen);
    label("Searching for networks...",6,25,228,&lv_font_montserrat_16);
    label("2.4 GHz Wi-Fi",6,57,228);
    button("Cancel",6,100,228,36,4);
    scan_done.store(false);scan_ok.store(false);event_seen=0;started=now;
    if(esp_event_handler_instance_register(WIFI_EVENT,WIFI_EVENT_SCAN_DONE,scan_event,this,&scan_handler)!=ESP_OK){
      list(screen,"Wi-Fi scan unavailable");return;
    }
    wifi()->set_keep_scan_results(true);
    wifi()->start_scanning();
  }
  void collect(){
    count=0;offset=0;
    for(const auto &r:wifi()->get_scan_result()){
      const auto ssid=r.get_ssid();
      if(ssid.empty() || r.get_is_hidden())continue;
      int found=-1;
      for(int i=0;i<count;++i)if(!strcmp(networks[i].ssid,ssid.c_str())){found=i;break;}
      if(found<0){
        if(count<int(networks.size()))found=count++;
        else{
          auto it=std::min_element(networks.begin(),networks.end(),[](const Network&a,const Network&b){return a.rssi<b.rssi;});
          if(it->rssi>=r.get_rssi())continue;
          found=int(it-networks.begin());
        }
      }else if(networks[found].rssi>=r.get_rssi())continue;
      auto &n=networks[found];snprintf(n.ssid,sizeof(n.ssid),"%s",ssid.c_str());
      n.rssi=r.get_rssi();n.secured=r.get_with_auth();
    }
    std::sort(networks.begin(),networks.begin()+count,[](const Network&a,const Network&b){return a.rssi>b.rssi;});
  }
  bool landscape() const { return root && mode==PASSWORD && input; }
  void password(lv_obj_t *screen,int index){
    selected=index;mode=PASSWORD;
    if(!networks[index].secured){
      base(screen);
      label(networks[index].ssid,6,2,228,&lv_font_montserrat_16);
      status=label("Open network - no password",6,37,228);
      button("Cancel",6,83,108,40,4);
      button("Connect",126,83,108,40,5,0x287B45);
      return;
    }
    // The YAML interval rotates LVGL and its touchscreen to 90 degrees when
    // this full-screen overlay appears, and restores portrait on every exit.
    clear_ui();
    root=Reminder::box(screen,0,0,320,240,0x182D43,0);
    auto *name=label(networks[index].ssid,6,7,150,&lv_font_montserrat_16);
    lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_LEFT,LV_PART_MAIN);
    lv_label_set_long_mode(name,LV_LABEL_LONG_DOT);
    button("Cancel",160,3,72,34,4,0x425F78);
    button("Connect",237,3,77,34,5,0x287B45);
    input=lv_textarea_create(root);
    lv_obj_set_pos(input,5,41);lv_obj_set_size(input,238,36);
    lv_obj_set_style_text_font(input,&lv_font_montserrat_16,LV_PART_MAIN);
    lv_obj_set_style_pad_all(input,6,LV_PART_MAIN);
    lv_textarea_set_one_line(input,true);lv_textarea_set_max_length(input,64);
    lv_textarea_set_password_mode(input,true);lv_textarea_set_password_show_time(input,0);
    lv_textarea_set_placeholder_text(input,"Wi-Fi password");
    reveal_label=button("Show",248,41,66,36,6,0x425F78);
    status=label("8-63 characters or 64 hex",5,79,310,&lv_font_montserrat_12,0xC1D7ED);
    auto *kb=lv_keyboard_create(root);
    lv_obj_set_align(kb,LV_ALIGN_TOP_LEFT);lv_obj_set_pos(kb,0,95);lv_obj_set_size(kb,320,145);
    lv_obj_set_style_pad_all(kb,3,LV_PART_MAIN);
    lv_obj_set_style_pad_row(kb,3,LV_PART_MAIN);
    lv_obj_set_style_pad_column(kb,3,LV_PART_MAIN);
    lv_obj_set_style_text_font(kb,&lv_font_montserrat_16,LV_PART_ITEMS);
    lv_obj_set_style_radius(kb,4,LV_PART_ITEMS);
    lv_keyboard_set_textarea(kb,input);lv_keyboard_set_mode(kb,LV_KEYBOARD_MODE_TEXT_LOWER);
    // Native keyboard OK and Close are equivalent to the large top buttons.
    lv_obj_add_event_cb(kb,[](lv_event_t *){picker_command(5);},LV_EVENT_READY,nullptr);
    lv_obj_add_event_cb(kb,[](lv_event_t *){picker_command(4);},LV_EVENT_CANCEL,nullptr);
  }
  bool valid_password(const char *s,bool secured){
    const auto n=strlen(s);
    if(!secured)return n==0;
    if(n>=8 && n<=63)return true;
    if(n!=64)return false;
    for(size_t i=0;i<n;++i)if(!strchr("0123456789abcdefABCDEF",s[i]))return false;
    return true;
  }
  void connect(lv_obj_t *screen,uint32_t now){
    if(selected<0||selected>=count)return;
    const char *pass=input?lv_textarea_get_text(input):"";
    if(!valid_password(pass,networks[selected].secured)){lv_label_set_text(status,"Enter a valid Wi-Fi password");return;}
    snprintf(requested,sizeof(requested),"%s",networks[selected].ssid);
    char current[esphome::wifi::SSID_BUFFER_SIZE];
    if(wifi()->is_connected() && !strcmp(wifi()->wifi_ssid_to(current),requested)){
      list(screen,"Already connected");return;
    }
    snprintf(secret,sizeof(secret),"%s",pass);
    mode=CONNECTING;base(screen);started=now;
    label("Connecting...",6,22,228,&lv_font_montserrat_18);
    label(requested,6,53,228);
    label("Previous network kept until success",6,79,228,&lv_font_montserrat_12);
    button("Cancel",6,112,228,38,4);
    // Match Improv's temporary connection workflow. Only save after matching
    // SSID and DHCP success; do not change the stored network on failure.
    esphome::wifi::WiFiAP sta;
    sta.set_ssid(requested);sta.set_password(secret);
    wifi()->set_sta(sta);wifi()->start_connecting(sta);
  }
  bool connecting()const{return mode==CONNECTING;}
  void tick(lv_obj_t *screen,uint32_t now,const char *ip_value){
    snprintf(ip,sizeof(ip),"IP: %s",ip_value);
    if(!root){scan(screen,now);return;}
    const int action=command;command=0;
    if(mode==LIST && connection){
      char ssid[esphome::wifi::SSID_BUFFER_SIZE],line[65];
      const bool online=wifi()->is_connected();
      if(online)snprintf(line,sizeof(line),"Connected: %s",wifi()->wifi_ssid_to(ssid));
      else snprintf(line,sizeof(line),"Wi-Fi offline");
      if(strcmp(lv_label_get_text(connection),line)){
        lv_label_set_text(connection,line);
        lv_obj_set_style_text_color(connection,lv_color_hex(online?0x6DDA99:0xF5C95D),LV_PART_MAIN);
        lv_label_set_text(status,online?ip:"Scan for nearby networks");
      }
    }
    if(action==4){
      if(mode==SCAN)end_scan();
      if(mode==CONNECTING)rollback();
      list(screen,"Cancelled");return;
    }
    if(mode==SCAN){
      if(scan_done.load() && !event_seen)event_seen=now;
      // Native driver callback queues the ESPHome event; give its main loop
      // time to populate the retained scan results before reading them.
      if(event_seen && uint32_t(now-event_seen)>=400){
        if(scan_ok.load())collect();
        end_scan();list(screen,count?"Select a network":"No networks found; scan again");return;
      }
      if(uint32_t(now-started)>=15000){end_scan();list(screen,"Scan timed out; try again");}
      return;
    }
    if(mode==CONNECTING){
      char ssid[esphome::wifi::SSID_BUFFER_SIZE];
      if(wifi()->is_connected() && !strcmp(wifi()->wifi_ssid_to(ssid),requested)){
        wifi()->save_wifi_sta(requested,secret);erase_secret();requested[0]=0;
        list(screen,"Connected and saved");return;
      }
      if(uint32_t(now-started)>=30000 || wifi()->get_connect_attempts()>3){
        rollback();list(screen,"Connection failed; try again");
      }
      return;
    }
    if(mode==PASSWORD){
      if(action==5){connect(screen,now);return;}
      if(action==6 && input && reveal_label){
        revealed=!revealed;lv_textarea_set_password_mode(input,!revealed);
        lv_label_set_text(reveal_label,revealed?"Hide":"Show");
      }
      return;
    }
    if(action==1){scan(screen,now);return;}
    if(action==2){offset=std::max(0,offset-4);list(screen);return;}
    if(action==3){offset+=4;list(screen);return;}
    if(action>=100 && action<100+count){password(screen,action-100);return;}
  }
};
inline Picker picker{};
inline void Picker::picker_command(int value){picker.command=value;}
} // namespace cydwifi

// Physical consent: Improv owns UART0 normally. Only the Files USB session
// suspends its loop, and every completion, cancel or inactivity restores it.
#include "esphome/components/improv_serial/improv_serial_component.h"
#include "esphome/components/logger/logger.h"
namespace cydusb {
inline bool active=false, handshaken=false;
inline uint32_t last=0, expected=0, received=0, want_crc=0, running_crc=0xffffffff;
inline uint16_t generation=0;
inline FILE *file=nullptr;
inline char line[128]{}, target[80]{}, temp[100]{}, backup[100]{};
inline uint8_t chunk[96]{};
inline size_t line_len=0, remaining=0, chunk_len=0;
inline bool overflow=false;
inline unsigned installed=0, skipped=0;
inline uint32_t crc(uint32_t c,const uint8_t *p,size_t n){
  while(n--){c^=*p++;for(int i=0;i<8;++i)c=(c>>1)^((c&1)?0xedb88320u:0u);}return c;
}
inline void reply(const char *s){
  char out[80];int n=snprintf(out,sizeof(out),"\nCYDSD1 %s\n",s);
  if(n>0&&size_t(n)<sizeof(out))esphome::logger::global_logger->console_write(reinterpret_cast<const uint8_t*>(out),n);
}
inline void discard(){
  if(file){fclose(file);file=nullptr;}
  if(temp[0])unlink(temp);
  target[0]=temp[0]=backup[0]=0;remaining=chunk_len=0;
}
inline bool exists(const char *p){struct stat s{};return ::stat(p,&s)==0;}
inline bool regular(const char *p){struct stat s{};return ::stat(p,&s)==0&&S_ISREG(s.st_mode);}
inline bool ensure_dir(const char *p){struct stat s{};if(::stat(p,&s)==0)return S_ISDIR(s.st_mode);return ::mkdir(p,0777)==0;}
inline bool name_ok(const char *s){
  if(!strcmp(s,"PIXEL.PIX")||!strcmp(s,"PACKINFO.JSON")||!strcmp(s,"JOKES.TXT")||!strcmp(s,"PET.TXT"))return true;
  return strlen(s)==9&&s[0]=='P'&&s[1]>='0'&&s[1]<='1'&&s[2]>='0'&&s[2]<='9'&&
    (s[1]=='0'||s[2]<='8')&&s[3]>='0'&&s[3]<='5'&&(s[4]=='1'||s[4]=='2'||s[4]=='4')&&!strcmp(s+5,".BIN");
}
inline bool card_ok(){return cydfiles::sd_fs.get_media_generation()==generation&&cydfiles::sd_fs.has_media();}
inline bool begin(uint32_t now){
  if(active||!esphome::improv_serial::global_improv_serial_component||!cydfiles::sd_fs.has_media())return false;
  generation=cydfiles::sd_fs.get_media_generation();
  active=true;handshaken=false;last=now;line_len=remaining=chunk_len=0;overflow=false;installed=skipped=0;
  esphome::improv_serial::global_improv_serial_component->disable_loop();
  return true;
}
inline void stop(){
  if(!active)return;
  discard();active=false;handshaken=false;line_len=0;
  esphome::improv_serial::global_improv_serial_component->enable_loop();
}
inline void fail(const char *s){discard();reply(s);}
inline void open_file(const char *name,unsigned size,unsigned checksum,unsigned replace){
  if(file||!name_ok(name)||!size||size>2000000u||replace>1||(!strcmp(name,"PIXEL.PIX")?(size!=4612&&size>180):(!strcmp(name,"PACKINFO.JSON")?size>4096:((!strcmp(name,"JOKES.TXT")||!strcmp(name,"PET.TXT"))?size>32768:size%256!=0)))){
    reply("ERR invalid-file");return;
  }
  if(!card_ok()){reply("ERR no-card");return;}
  const char *dir="/sdcard/PIXEL";
  if(!strcmp(name,"PACKINFO.JSON")||!strcmp(name,"JOKES.TXT")||!strcmp(name,"PET.TXT"))dir="/sdcard";
  else if(!ensure_dir(dir)){reply("ERR mkdir");return;}
  if(!strcmp(name,"PIXEL.PIX")){dir="/sdcard/PIXEL/GFX";if(!ensure_dir(dir)){reply("ERR mkdir");return;}}
  snprintf(target,sizeof(target),"%s/%s",dir,name);
  snprintf(temp,sizeof(temp),"%s/.cyd-upload-%s.part",dir,name);
  snprintf(backup,sizeof(backup),"%s/.cyd-upload-%s.old",dir,name);
  // Recover a prior interrupted swap before touching the destination.
  if(exists(backup)){
    if(!regular(backup)){fail("ERR backup-conflict");return;}
    if(!exists(target)){if(::rename(backup,target)!=0){fail("ERR recover");return;}}
    else if(!regular(target)||unlink(backup)!=0){fail("ERR recover");return;}
  }
  if(exists(target)){
    if(!regular(target)){fail("ERR target-not-file");return;}
    if(!replace){++skipped;discard();reply("SKIP");return;}
  }
  if(exists(temp)&&(!regular(temp)||unlink(temp)!=0)){target[0]=temp[0]=backup[0]=0;reply("ERR temp-conflict");return;}
  int fd=::open(temp,O_WRONLY|O_CREAT|O_EXCL,0666);
  if(fd<0){target[0]=temp[0]=backup[0]=0;reply("ERR create");return;}
  file=fdopen(fd,"wb");if(!file){::close(fd);fail("ERR create");return;}
  expected=size;received=0;want_crc=checksum;running_crc=0xffffffffu;
  reply("FILE");
}
inline void finish_file(){
  if(!file||received!=expected||(running_crc^0xffffffffu)!=want_crc||!card_ok()){fail("ERR transfer-checksum");return;}
  int flush=fflush(file);int sync=flush? -1:fsync(fileno(file));int close=fclose(file);file=nullptr;
  if(flush||sync||close){fail("ERR write");return;}
  FILE *check=fopen(temp,"rb");if(!check){fail("ERR verify-open");return;}
  uint8_t b[512];uint32_t c=0xffffffffu,n=0;size_t k;
  while((k=fread(b,1,sizeof(b),check))){c=crc(c,b,k);n+=k;}
  bool ok=!ferror(check)&&n==expected&&(c^0xffffffffu)==want_crc;fclose(check);
  if(!ok||!card_ok()){fail("ERR verify");return;}
  bool had=exists(target);
  if(had&&(!regular(target)||::rename(target,backup)!=0)){fail("ERR backup");return;}
  if(::rename(temp,target)!=0){
    if(had)::rename(backup,target);
    fail("ERR replace");return;
  }
  if(had&&unlink(backup)!=0){/* recover on the next transfer */}
  discard();++installed;reply("VERIFIED");
}
inline void command(char *s){
  if(!strcmp(s,"CYD1 H")){if(!card_ok()){reply("ERR no-card");return;}handshaken=true;reply("READY");return;}
  if(!handshaken)return;
  if(!strcmp(s,"CYD1 X")){reply("CANCELLED");stop();return;}
  if(!strcmp(s,"CYD1 Z")){if(file){fail("ERR unfinished");return;}reply("DONE");stop();return;}
  if(!strcmp(s,"CYD1 E")){finish_file();return;}
  char name[24];unsigned size,checksum,replace;int consumed=0;
  if(sscanf(s,"CYD1 F %23s %u %x %u%n",name,&size,&checksum,&replace,&consumed)==4&&s[consumed]==0){open_file(name,size,checksum,replace);return;}
  if(sscanf(s,"CYD1 D %u%n",&size,&consumed)==1&&s[consumed]==0){
    if(!file||size==0||size>sizeof(chunk)||size>expected-received){fail("ERR data-size");return;}
    remaining=size;chunk_len=0;return;
  }
  reply("ERR command");
}
inline void poll(uint32_t now){
  if(!active)return;
  if(uint32_t(now-last)>90000u){reply("ERR timeout");stop();return;}
  uint8_t c;unsigned budget=128;
  while(active&&budget--&&esphome::logger::global_logger->console_read(c)){
    last=now;
    if(remaining){
      chunk[chunk_len++]=c;
      if(--remaining==0){
        if(fwrite(chunk,1,chunk_len,file)!=chunk_len){fail("ERR write");continue;}
        running_crc=crc(running_crc,chunk,chunk_len);received+=chunk_len;reply("ACK");
      }
      continue;
    }
    if(c=='\r')continue;
    if(c=='\n'){
      line[line_len]=0;if(!overflow&&line_len)command(line);
      line_len=0;overflow=false;continue;
    }
    if(c<32||c>126||line_len>=sizeof(line)-1){overflow=true;continue;}
    if(!overflow)line[line_len++]=char(c);
  }
}
}

