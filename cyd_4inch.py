"""LCDWIKI E32R40T resistive 320x480 hardware and layout port.

Only applied by build-factory.py to the explicit st7796-4inch profile.
Reference: https://www.lcdwiki.com/4.0inch_ESP32-32E_Display
"""
import re
import cyd_features4

FONT = {12:14, 14:18, 16:20, 18:22, 20:24, 24:30, 28:34, 48:48}

def fonts(value):
    return re.sub(r'(?<=montserrat_)\d+', lambda m: str(FONT.get(int(m[0]), int(m[0]))), value)

def sx(v):
    return v*4//3

def sy(v):
    return v*3//2

def scale_widgets(value, Lambda):
    """Scale only LVGL geometry keys, never trigger data, ADC, IDs or colors."""
    if isinstance(value, dict):
        for k, v in value.items():
            if type(v) is int and k in ('x','width'):
                value[k] = sx(v)
            elif type(v) is int and k in ('y','height'):
                value[k] = sy(v)
            elif type(v) is int and k in ('radius','border_width','shadow_width'):
                value[k] = sx(v)
            elif isinstance(v, str) and k in ('text_font','default_font'):
                value[k] = fonts(v)
            else:
                scale_widgets(v, Lambda)
    elif isinstance(value, list):
        for v in value:
            scale_widgets(v, Lambda)

def require_replace(s, old, new, count=None):
    n=s.count(old)
    if not n or (count is not None and n!=count):
        raise ValueError(f'4-inch port: expected {count or "one or more"} occurrences of {old!r}, got {n}')
    return s.replace(old,new)

def configure(cfg, Lambda):
    """Use reference board pin assignments, keeping original 2.8-inch settings untouched."""
    cfg['substitutions']['battery_builtin']='true'
    cfg['spi']=[{'id':'lcd_spi','clk_pin':14,'mosi_pin':13,'miso_pin':12,'interface':'spi2'}]
    panel=cfg['display'][0]
    # The 4-inch panel pushes twice as many pixels, and touch shares this SPI bus.
    # Shorten LCD transfers while keeping XPT2046's own SPI rate unchanged.
    panel.update(cs_pin=15,dc_pin=2,color_order='BGR',invert_colors=False,data_rate='20MHz',
                 dimensions={'width':320,'height':480})
    touch=cfg['touchscreen'][0]
    # XPT2046 IRQ mode disables periodic polling in ESPHome. Sample both
    # press and release regularly instead, as on the 2.8-inch profiles.
    touch.pop('interrupt_pin',None)
    touch.update(spi_id='lcd_spi', calibration={'x_min':250,'x_max':3850,'y_min':250,'y_max':3850},
                 transform={'swap_xy':False,'mirror_x':False,'mirror_y':True})
    next(o for o in cfg['output'] if o['id']=='backlight_pwm')['pin']=27
    # External SPI CS must be inactive; SD itself is managed on SPI3 by cyd_files.h.
    cfg.setdefault('switch',[]).append({'platform':'gpio','id':'external_spi_deselect','internal':True,
         'pin':{'number':21,'inverted':True},'restore_mode':'ALWAYS_OFF'})
    next(g for g in cfg['globals'] if g['id']=='touch_cal_data')['initial_value']='{250,3850,250,3850,0,0,1,0}'
    # 2% of 320x480 RGB565 is about 6 KiB, not a full framebuffer.
    cfg['lvgl']['buffer_size']='2%'
    scale_widgets(cfg['lvgl'], Lambda)
    # Calibration math and direct-size updates live in lambdas, not widget YAML.
    edits=[
       ('239-int(touch.x)','319-int(touch.x)'),
       ('319-int(touch.y)','479-int(touch.y)'),
       ('{20,219,219,20,120}','{27,292,292,27,160}'),
       ('{20,20,299,299,160}','{30,30,449,449,240}'),
       ('tx[n]-11,ty[n]-11','tx[n]-14,ty[n]-16'),
       ('/199.f, dy=(b-t)/279.f','/265.f, dy=(b-t)/419.f'),
       ('l-20*dx, x1=r+20*dx','l-27*dx, x1=r+27*dx'),
       ('t-20*dy, y1=b+20*dy','t-30*dy, y1=b+30*dy'),
       ('-tx[i])>22','-tx[i])>29'),
       ('-ty[i])>25','-ty[i])>38'),
       ('(64,p[4]*64/100)','(85,p[4]*85/100)'),
       ('(64,p[5]*64/100)','(85,p[5]*85/100)'),
       ('(64,p[6]*64/100)','(85,p[6]*85/100)'),
       ('(25*p+50)/100','(33*p+50)/100'),
       ('lv_obj_get_height(id(quiz_question))>64','lv_obj_get_height(id(quiz_question))>96'),
       ('240x320 panel','320x480 panel'),
       # Keep the 4-inch awake rate both at boot and after screen wake.
       ('App.set_loop_interval(8);','App.set_loop_interval(6);')
    ]
    hits={old:0 for old,_ in edits}
    def rewrite(o):
        if isinstance(o, dict):
            for k,v in o.items():
                if k=='lambda' and isinstance(v,str):
                    s=fonts(v)
                    for old,new in edits:
                        hits[old]+=s.count(old);s=s.replace(old,new)
                    o[k]=type(v)(s)
                else: rewrite(v)
        elif isinstance(o,list):
            for v in o: rewrite(v)
    rewrite(cfg)
    if not all(hits.values()): raise ValueError(f'4-inch layout references changed: {hits}')
    return sd_recovery_config(cyd_features4.configure(native_layout(cfg, Lambda), Lambda), Lambda)

def sd_recovery_config(cfg, Lambda):
    """Opening Files, Retry and post-upload listing must not perform SD I/O on LVGL."""
    edits=[
        ('cydfiles::manager.setup(&cydfiles::sd_fs); cydfiles::manager.open_root();',
         'cydquiz::request_files(true);'),
        ('return !cydquiz::busy();',
         'return !cydquiz::busy() && !id(ota_installing) && !id(ota_checking) && !id(files_session_active);'),
        ('cydfiles::manager.cwd="/"; cydfiles::manager.offset=0; cydfiles::manager.refresh(true);',
         'if(!id(ota_installing) && !id(ota_checking) && !id(files_session_active)) cydquiz::request_files(true);'),
        ('cydfiles::manager.cancel_move();',
         'if(!cydquiz::busy() && cydfiles::manager.moving()) cydfiles::manager.cancel_move();'),
        ('if (!fm.mounted && !fm.moving()) lv_obj_remove_flag(id(files_retry), LV_OBJ_FLAG_HIDDEN);',
         'if (!fm.mounted && !fm.moving() && !cydquiz::files_pending) lv_obj_remove_flag(id(files_retry), LV_OBJ_FLAG_HIDDEN);'),
        ('cydfiles::manager.refresh();\n', 'cydquiz::request_files(false);\n'),
    ]
    hits={old:0 for old,_ in edits}
    def walk(node):
        if isinstance(node,dict):
            for k,v in node.items():
                if k=='lambda' and isinstance(v,str):
                    s=str(v)
                    # YAML scalar endings vary; the upload exit is the only direct manager.refresh().
                    for old,new in edits:
                        if old.endswith('\n'):
                            o=old.rstrip(); n=new.rstrip()
                        else: o,n=old,new
                        hits[old]+=s.count(o);s=s.replace(o,n)
                    node[k]=type(v)(s)
                else:walk(v)
        elif isinstance(node,list):
            for item in node:walk(item)
    walk(cfg)
    if not all(hits.values()):raise ValueError(f'4-inch SD UI references changed: {hits}')
    cfg['interval'].append({'interval':'100ms','then':[{'lambda':Lambda('''
if(cydquiz::poll_files() && id(files_page)->is_showing()) id(files_refresh).execute();
''')}]})
    return cfg

def header(source):
    """Scale dynamic arcade, Wi-Fi overlays and vector artwork in the generated header."""
    source=fonts(source)
    source=require_replace(source,'namespace cydgames {\nstruct View {',
        '''namespace cydlayout {
inline bool landscape=false;
inline int x(int v){ return landscape ? v*3/2 : v*4/3; }
inline int y(int v){ return landscape ? v*4/3 : v*3/2; }
}
namespace cydgames {
struct View {''',1)
    source=require_replace(source,'lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);',
       'lv_obj_set_pos(o,cydlayout::x(x),cydlayout::y(y));lv_obj_set_width(o,cydlayout::x(w));',1)
    source=require_replace(source,'lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);',
       'lv_obj_set_pos(o,cydlayout::x(x),cydlayout::y(y));lv_obj_set_size(o,cydlayout::x(w),cydlayout::y(h));',2)
    source=require_replace(source,'d.radius=s.r;', 'd.radius=cydlayout::x(s.r);',1)
    source=require_replace(source,'lv_area_t a={origin.x1+s.x,origin.y1+s.y,origin.x1+s.x+s.w-1,origin.y1+s.y+s.h-1};',
       'lv_area_t a={origin.x1+cydlayout::x(s.x),origin.y1+cydlayout::y(s.y),origin.x1+cydlayout::x(s.x+s.w)-1,origin.y1+cydlayout::y(s.y+s.h)-1};',1)
    source=require_replace(source,'root=nullptr;status=nullptr;input=nullptr;connection=nullptr;reveal_label=nullptr;revealed=false;command=0;',
       'root=nullptr;status=nullptr;input=nullptr;connection=nullptr;reveal_label=nullptr;revealed=false;command=0;cydlayout::landscape=false;',1)
    source=require_replace(source,'root=Reminder::box(screen,0,0,320,240,0x182D43,0);',
       'cydlayout::landscape=true;root=Reminder::box(screen,0,0,320,240,0x182D43,0);',1)
    source=require_replace(source,'lv_obj_set_pos(input,5,41);lv_obj_set_size(input,238,36);',
       'lv_obj_set_pos(input,cydlayout::x(5),cydlayout::y(41));lv_obj_set_size(input,cydlayout::x(238),cydlayout::y(36));',1)
    source=require_replace(source,'lv_obj_set_pos(kb,0,95);lv_obj_set_size(kb,320,145);',
       'lv_obj_set_pos(kb,0,cydlayout::y(95));lv_obj_set_size(kb,480,320-cydlayout::y(95));',1)
    # Artwork always uses portrait scaling. Never depend on keyboard orientation.
    source=source.replace('d.radius=cydlayout::x(s.r);','d.radius=s.r*4/3;').replace('origin.x1+cydlayout::x(s.x),origin.y1+cydlayout::y(s.y),origin.x1+cydlayout::x(s.x+s.w)-1,origin.y1+cydlayout::y(s.y+s.h)-1','origin.x1+s.x*4/3,origin.y1+s.y*3/2,origin.x1+(s.x+s.w)*4/3-1,origin.y1+(s.y+s.h)*3/2-1')
    return sd_recovery_header(cyd_features4.header(native_header(source)))

def sd_recovery_header(source):
    """Recover just the E32R40T SD SPI host; LCD/touch SPI2 stays untouched."""
    source=require_replace(source,'#include "driver/spi_master.h"',
        '#include "driver/spi_master.h"\n#include "cyd_sd4.h"',1)
    source=require_replace(source,'sdmmc_card_t *card=nullptr;bool bus_ready=false;uint16_t generation=0;',
        '''sdmmc_card_t *card=nullptr;bool bus_ready=false;uint16_t generation=0;
  bool conservative=false;
  std::atomic<int> mount_error{ESP_OK};
  static bool transport_error(int err){
    return err==ESP_ERR_TIMEOUT || err==ESP_ERR_INVALID_RESPONSE || err==ESP_ERR_INVALID_CRC;
  }
  bool recover_bus(){
    // Only SD owns SPI3. The mount wrapper removes its SDSPI device on failure.
    // Never free a mounted card or the LCD/touch host.
    if(card)return false;
    if(!bus_ready)return true;
    auto e=spi_bus_free(SPI3_HOST);
    if(e!=ESP_OK){ESP_LOGW("cyd_sd","SD SPI3 reset failed: %s",esp_err_to_name(e));return false;}
    bus_ready=false;
    ESP_LOGI("cyd_sd","SD SPI3 reset; next mount uses 1 MHz max transfer clock");
    return true;
  }
  int mount_once(int khz){
    if(!bus_ready){
      spi_bus_config_t bus{};bus.mosi_io_num=23;bus.miso_io_num=19;bus.sclk_io_num=18;bus.quadwp_io_num=-1;bus.quadhd_io_num=-1;bus.max_transfer_sz=4096;
      auto err=spi_bus_initialize(SPI3_HOST,&bus,SPI_DMA_CH_AUTO);
      if(err!=ESP_OK){ESP_LOGW("cyd_sd","SPI3 init failed: %s",esp_err_to_name(err));return err;}
      bus_ready=true;
    }
    sdmmc_host_t host=SDSPI_HOST_DEFAULT();host.slot=SPI3_HOST;host.max_freq_khz=khz;
    sdspi_device_config_t dev=SDSPI_DEVICE_CONFIG_DEFAULT();dev.host_id=SPI3_HOST;dev.gpio_cs=GPIO_NUM_5;
    esp_vfs_fat_mount_config_t config{};config.format_if_mount_failed=false;config.max_files=4;config.allocation_unit_size=4096;
    ESP_LOGI("cyd_sd","SD mount SPI3 CS=5 CLK=18 MISO=19 MOSI=23 max=%d kHz",khz);
    auto err=esp_vfs_fat_sdspi_mount("/sdcard",&host,&dev,&config,&card);
    if(err!=ESP_OK || !card){
      if(err==ESP_OK)err=ESP_FAIL;
      ESP_LOGW("cyd_sd","SD mount failed at max=%d kHz: %s (0x%x)",khz,esp_err_to_name(err),unsigned(err));
      card=nullptr;return err;
    }
    ESP_LOGI("cyd_sd","FAT card mounted at /sdcard (max %d kHz)",khz);
    ++generation;return ESP_OK;
  }''',1)
    a=source.index('  FsError mount(){')
    b=source.index('  Dir open_dir',a)
    source=source[:a]+'''  bool last_transport_error()const{return transport_error(mount_error.load());}
  FsError mount(bool allow_retry=true){
    if(card&&has_media()){mount_error.store(ESP_OK);return FsError::FS_ERROR_NONE;}
    if(card){esp_vfs_fat_sdcard_unmount("/sdcard",card);card=nullptr;++generation;}
    int err=cydsd4::mount(conservative,allow_retry,[this](int khz){return mount_once(khz);},
      [this](){return recover_bus();},transport_error);
    mount_error.store(err);
    return err==ESP_OK?FsError::FS_ERROR_NONE:FsError::FAILURE;
  }
'''+source[b:]
    # A single mount per background request. A failed mount latches the
    # fallback until the parent deliberately requests another SD check.
    source=require_replace(source,'if(retry)fs->mount();','if(retry)fs->mount(false);',1)
    source=require_replace(source,'msg="No readable SD card. Insert FAT32 card; tap Retry.";return;',
        'msg=fs->last_transport_error()?"SD timeout. Power off/reseat; tap Retry.":"No readable SD card. Insert FAT32 card; tap Retry.";return;',1)
    source=require_replace(source,'else {r.status=Status::NoCard;mount_failed_at.store',
        'else {r.status=cydfiles::sd_fs.last_transport_error()?Status::Timeout:Status::NoCard;mount_failed_at.store',1)
    source=require_replace(source,'if(mount_failed.load() && uint32_t(uint32_t(esp_timer_get_time()/1000)-mount_failed_at.load())<30000U){last_status=Status::NoCard;return 0;}',
        'if(mount_failed.load()){last_status=cydfiles::sd_fs.last_transport_error()?Status::Timeout:Status::NoCard;return 0;}',1)
    source=require_replace(source,'if(cydfiles::sd_fs.mount()==cydfiles::OK)',
        'if(cydfiles::sd_fs.mount(false)==cydfiles::OK)',1)
    source=require_replace(source,'xTaskCreate(worker,"cyd_quiz",6144,nullptr,tskIDLE_PRIORITY+1,nullptr)',
        'xTaskCreatePinnedToCore(worker,"cyd_quiz",6144,nullptr,tskIDLE_PRIORITY+1,nullptr,xPortGetCoreID())',1)
    source=require_replace(source,'inline bool busy(){return working.load(std::memory_order_acquire);}',
        '''// The UI owns the visible Manager. A worker owns a separate listing
// until its release-store; never touch LVGL or visible strings from a task.
inline bool files_pending=false,files_slow=false;
inline uint32_t files_started=0;
inline cydfiles::Manager files_snapshot;
inline bool busy(){return files_pending || working.load(std::memory_order_acquire);}
inline void files_worker(void*){
  files_snapshot.refresh(true);
  mount_failed.store(!files_snapshot.mounted);
  working.store(false,std::memory_order_release);
  vTaskDelete(nullptr);
}
inline bool request_files(bool root){
  if(busy())return false;
  auto &m=cydfiles::manager;
  m.setup(&cydfiles::sd_fs);
  if(root){m.cwd="/";m.offset=0;}
  m.selected.clear();m.move_source.clear();m.creating_folder=false;
  m.mounted=false;m.count=0;m.more=false;
  for(auto &row:m.rows)row={};
  const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  if(heap_caps_get_free_size(caps)<20000 || heap_caps_get_largest_free_block(caps)<8192){
    m.msg="Low memory; tap Retry";return false;
  }
  files_snapshot.setup(&cydfiles::sd_fs);
  files_snapshot.cwd=m.cwd;files_snapshot.offset=m.offset;
  m.msg="Checking SD card...";
  files_pending=true;files_slow=false;files_started=uint32_t(esp_timer_get_time()/1000);
  working.store(true,std::memory_order_release);
  if(xTaskCreatePinnedToCore(files_worker,"cyd_files",6144,nullptr,tskIDLE_PRIORITY+1,nullptr,xPortGetCoreID())!=pdPASS){
    working.store(false,std::memory_order_release);files_pending=false;
    m.msg="Cannot start SD check; tap Retry";return false;
  }
  return true;
}
inline bool poll_files(){
  if(!files_pending)return false;
  auto &m=cydfiles::manager;
  if(working.load(std::memory_order_acquire)){
    if(!files_slow && uint32_t(uint32_t(esp_timer_get_time()/1000)-files_started)>=5000U){
      files_slow=true;m.msg="SD slow. You can go Back.";return true;
    }
    return false;
  }
  m.rows=std::move(files_snapshot.rows);m.msg=std::move(files_snapshot.msg);
  m.mounted=files_snapshot.mounted;m.count=files_snapshot.count;m.more=files_snapshot.more;
  files_pending=false;
  return true;
}''',1)
    return source

# Branch-specific 320 x 480 layout. Keep the shared 2.8-inch source untouched.
VERSION = "1.4.3"

def native_layout(cfg, Lambda):
    pages={p['id']:p for p in cfg['lvgl']['pages']}
    def widgets(page, kind=None):
        return [v for w in pages[page]['widgets'] for k,v in w.items() if kind is None or k==kind]
    def find(page, name):
        return next(v for v in widgets(page) if v.get('id')==name)
    boot=next(a for a in cfg['esphome']['on_boot']['then'] if 'FastTouchEdges' in str(a.get('lambda','')))
    s=str(boot['lambda'])
    # Artwork replaces many permanent shape widgets, freeing internal heap.
    groups={'Math':'math','Spelling':'spell','Parents':'lock','Calibrate':'cal','Files':'files'}
    new_ids=[]
    for page in ('home_page','settings_page'):
        for button in widgets(page,'button'):
            art=button['widgets'][0]['obj']
            label=button['widgets'][-1]['label']
            name=label['text']
            col=round(button['x']/104); row=round((button['y']-70)/132)
            button.update(x=6+104*col,y=(48 if page=='home_page' else 68)+132*row,width=100,height=126)
            art.update(x=4,y=0,width=92,height=92,radius=22,shadow_width=0)
            label.update(x=0,y=96,width=100,text_font='montserrat_18' if name!='Brightness' else 'montserrat_14')
            if not art.get('id') and name in groups:
                aid='large_'+page+'_'+groups[name]
                art['id']=aid;art.pop('widgets',None)
                s+=f'\ncydart::attach(id({aid}), &cydart::large_{groups[name]});'
            bid='large_'+page+'_button_'+str(len(new_ids))
            button['id']=bid;new_ids.append(bid)
    # Two large cards instead of densely nested decorative objects.
    pet=widgets('pet_page','button')[1:]
    for i,b in enumerate(pet):
        b.update(x=8+i*154,y=132,width=150,height=260,shadow_width=0)
        name='Pixel' if i==0 else 'Shop'
        aid='large_pet_card_'+str(i)
        template={'id':aid,'x':29,'y':40,'width':92,'height':92,'radius':22,'bg_color':cfg['lvgl']['pages'][1]['bg_color'],'bg_opa':'COVER','border_width':0,'pad_all':0,'shadow_width':0,'scrollable':False,'clickable':False}
        # Use the original paw artwork and a new vector shop bag.
        s+=f'\ncydart::attach(id({aid}), &cydart::'+('group_0' if i==0 else 'large_shop')+');'
        b['widgets']=[{'obj':template},{'label':{'text':name,'x':2,'y':152,'width':146,'text_align':'CENTER','text_font':'montserrat_24','text_color':0xF5F8FC,'clickable':False}},{'label':{'text':'Care for Pixel' if i==0 else 'Spend coins','x':2,'y':194,'width':146,'text_align':'CENTER','text_font':'montserrat_14','text_color':0xF5F8FC,'clickable':False}}]
    # Native learning cards with a single obvious, full-width start action.
    for page,title,icon,desc in [('science_page','Science','group_2','Explore the world'),('math_page','Math','large_math','Practice numbers'),('read_page','Read','group_3','Discover words'),('spelling_page','Spelling','large_spell','Build spelling skills')]:
        b=widgets(page,'button')[-1]; b.update(x=12,y=305,width=296,height=104,shadow_width=0)
        b['widgets'][0]['label'].update(x=0,y=0,width=296,text_font='montserrat_30',align='CENTER')
        aid='large_'+page+'_art'
        pages[page]['widgets'].append({'obj':{'id':aid,'x':114,'y':147,'width':92,'height':92,'radius':22,'bg_color':0x417F8D,'bg_opa':'COVER','border_width':0,'pad_all':0,'scrollable':False,'clickable':False}})
        pages[page]['widgets'].append({'label':{'text':desc,'x':10,'y':254,'width':300,'text_align':'CENTER','text_font':'montserrat_20','text_color':0xF5F8FC,'clickable':False}})
        s+=f'\ncydart::attach(id({aid}), &cydart::{icon});'
    # Learning: visibly separate question, full-width rows, feedback and Next.
    q=find('pixel_quiz_page','quiz_question');q.update(x=12,y=91,width=296,text_font='montserrat_20')
    for i in range(3):
        b=find('pixel_quiz_page','quiz_button_'+str(i))
        b.update(x=8,y=192+62*i,width=304,height=56,radius=14)
        b['widgets'][0]['label'].update(width=284,text_font='montserrat_20',long_mode='WRAP')
    find('pixel_quiz_page','quiz_feedback').update(x=8,y=378,width=304,text_font='montserrat_18')
    nxt=find('pixel_quiz_page','quiz_next');nxt.update(x=8,y=408,width=304,height=64)
    nxt['widgets'][0]['label'].update(width=284,text_font='montserrat_24')
    find('pixel_quiz_page','quiz_wallet').update(x=8,y=62,width=102,text_font='montserrat_16')
    find('pixel_quiz_page','quiz_source').update(x=112,y=62,width=200,text_font='montserrat_14')
    # Larger pet scene and balanced controls, preserving the stored pet and accessories.
    find('pixel_page','pixel_scene').update(x=12,y=75,width=296,height=185)
    find('pixel_page','pixel_message').update(x=8,y=263,width=304,height=46,text_font='montserrat_18')
    for ident in ('pixel_stats','pixel_fun','pixel_rest'):
        find('pixel_page',ident).update(y=312,text_font='montserrat_16')
    for v in widgets('pixel_page','obj'):
        if any(w.get('obj',{}).get('id','').endswith('_bar') for w in v.get('widgets',[])):
            v.update(y=336,height=10)
            v['widgets'][0]['obj']['height']=10
    for b in widgets('pixel_page','button')[1:]:
        b.update(y=355,height=72,shadow_width=0)
        b['widgets'][0]['label'].update(y=21,text_font='montserrat_18')
    find('pixel_page','pixel_inventory').update(y=444,text_font='montserrat_16')
    # Keep touch behavior predictable and avoid adjacent row overlaps.
    cfg['substitutions']['touch_poll_interval']='6ms'
    s=require_replace(s,'lv_timer_set_period(timer, 10)','lv_timer_set_period(timer, 6)',1)
    s+='\nfor(auto *b : {'+', '.join('id('+i+')' for i in new_ids+['quiz_next'])+'}) lv_obj_add_flag(b, LV_OBJ_FLAG_PRESS_LOCK);'
    boot['lambda']=type(boot['lambda'])(s)
    for script in cfg['script']:
        if script['id']=='quiz_new':
            for a in script['then']:
                if 'lambda' in a and 'int kind=id(quiz_kind)' in a['lambda']:
                    t=str(a['lambda']).replace('&lv_font_montserrat_18','&lv_font_montserrat_20').replace('&lv_font_montserrat_14','&lv_font_montserrat_16')
                    # Fit long options in two lines; shrink only when needed.
                    needle='lv_label_set_text(id(quiz_feedback),"Choose your answer.");'
                    t=t.replace(needle,'''for(auto *opt : {id(quiz_option_0),id(quiz_option_1),id(quiz_option_2)}) {
        lv_obj_set_style_text_font(opt,&lv_font_montserrat_20,LV_PART_MAIN);
        lv_obj_update_layout(opt);
        if(lv_obj_get_height(opt)>48) lv_obj_set_style_text_font(opt,&lv_font_montserrat_16,LV_PART_MAIN);
      }
      '''+needle)
                    a['lambda']=type(a['lambda'])(t)
        if script['id']=='arcade_render':
            for a in script['then']:
                if 'lambda' not in a: continue
                t=str(a['lambda'])
                for old,new in [('"RED","BLUE","GREEN","PINK","GOLD","TEAL"','"RED","BLUE","GREEN","PINK","GOLD","TEAL","PLUM","ORANGE"'),('0x926018,0x147C84','0x926018,0x147C84,0x714D9B,0xA34D20'),('"SUN","MOON","TREE"','"SUN","MOON","TREE","HEART"'),('0x5951A8,0x237C52','0x5951A8,0x237C52,0xAB3D70'),('Pairs: %d / 3','Pairs: %d / 4'),('Found: %d / 5','Found: %d / 7'),('Stars: %d / 6','Stars: %d / 8'),('i<6','i<8'),('g.mode==MEMORY?3:g.mode==COLORS?2:g.score>=6?2:g.score>=3?1:0','g.mode==MEMORY?3:g.mode==COLORS?2:g.score>=8?2:g.score>=4?1:0')]:
                    t=require_replace(t,old,new)
                a['lambda']=type(a['lambda'])(t)
    for interval in cfg['interval']:
        for a in interval.get('then',[]):
            if 'lambda' in a and isinstance(a['lambda'],str) and 'arcade.tap(cmd' in a['lambda']:
                # Drain the single-command slot promptly in the arcade.
                interval['interval']='25ms'
                a['lambda']=type(a['lambda'])(require_replace(str(a['lambda']),'cmd<6','cmd<8',1))
    # Only animate when the pet scene is visible and no maintenance is active.
    cfg['interval'].append({'interval':'1100ms','then':[{'lambda':Lambda('''if(!id(pixel_page)->is_showing() || id(screen_sleeping) || id(touch_in_progress) || id(ota_installing) || id(ota_checking) || id(files_session_active) || cydquiz::busy() || cydpet::departed) return;
const bool old_bounce=cydpet::large_frame==2||cydpet::large_frame==3;
cydpet::large_frame=(cydpet::large_frame+1)%8;
const bool bounce=cydpet::large_frame==2||cydpet::large_frame==3;
if(old_bounce!=bounce)lv_obj_invalidate(id(pixel_scene));''')}]})
    return cfg

def native_header(source):
    # Four pairs, eight color targets, and a gradually faster 30-second star hunt.
    a=source.index('struct Game {'); b=source.index('static Game arcade;',a)
    game=source[a:b]
    for old,new in [('board[6]={0,1,2,0,1,2}, matched=0','board[8]={0,1,2,3,0,1,2,3}, matched=0'),('seconds=25','seconds=30'),('int i=5;i>0','int i=7;i>0'),('next()%5)%6','next()%7)%8'),('i<6','i<8'),('i%3:i','i%4:i'),('target=next()%6','target=next()%8'),('remaining=25-int(std::min<uint32_t>(25','remaining=30-int(std::min<uint32_t>(30'),('score>=3?1:0','score>=4?1:0'),('>=2000','>=uint32_t(std::max(950,2450-score*180))'),('i>=6','i>=8'),('score==3','score==4'),('++score>=5','++score>=7'),('>=25000','>=30000'),('++score>=6','++score>=8')]:
        game=require_replace(game,old,new)
    source=source[:a]+game+source[b:]
    source=require_replace(source,'*cells[6]{}, *labels[6]{}','*cells[8]{}, *labels[8]{}',1)
    source=require_replace(source,'for(int i=0;i<6;++i){\n      cells[i]=button(root,4+i%3*78,96+i/3*76,76,68,0x425F78,i);','for(int i=0;i<8;++i){\n      cells[i]=button(root,6+i%2*116,96+i/2*37,112,34,0x425F78,i);',1)
    source=require_replace(source,'labels[i]=label(cells[i],"?",0,24,76,','labels[i]=label(cells[i],"?",0,8,112,',1)
    # Only Star Catch gets a native-pixel 3-3-2 grid of square targets.
    # Keep eight positions, the other two arcade layouts and game rules unchanged.
    source=require_replace(source,'labels[i]=label(cells[i],"?",0,8,112,&lv_font_montserrat_22);',
       '''labels[i]=label(cells[i],"?",0,8,112,&lv_font_montserrat_22);
      if(arcade.mode==STARS){
        lv_obj_set_pos(cells[i],(i<6?44:84)+(i%3)*80,142+(i/3)*76);
        lv_obj_set_size(cells[i],72,72);
        lv_obj_set_style_radius(cells[i],6,LV_PART_MAIN);
        lv_obj_set_width(labels[i],72);
        lv_obj_align(labels[i],LV_ALIGN_CENTER,0,0);
      }''',1)
    # Uniform scaling for 92px icon artwork; pet/hat retain nonuniform scene mapping.
    old='d.radius=s.r*4/3;\n  lv_area_t a={origin.x1+s.x*4/3,origin.y1+s.y*3/2,origin.x1+(s.x+s.w)*4/3-1,origin.y1+(s.y+s.h)*3/2-1};'
    new='''const int ow=origin.x2-origin.x1+1, oh=origin.y2-origin.y1+1;
  const bool icon=ow>=90 && ow<=94 && oh>=90 && oh<=94;
  auto X=[&](int v){return icon?v*3/2:v*4/3;};
  auto Y=[&](int v){return v*3/2;};
  d.radius=X(s.r);
  lv_area_t a={origin.x1+X(s.x),origin.y1+Y(s.y),origin.x1+X(s.x+s.w)-1,origin.y1+Y(s.y+s.h)-1};'''
    source=require_replace(source,old,new,1)
    marker='inline constexpr Group group_12={shapes_12,sizeof(shapes_12)/sizeof(Shape),false};'
    shapes={
      'math':[(8,9,21,21,5,0xF5F8FC),(33,9,21,21,5,0xF5F8FC),(8,33,21,21,5,0xF5F8FC),(33,33,21,21,5,0xF5F8FC),(12,18,13,4,1,0x326578),(17,13,4,14,1,0x326578),(37,18,13,4,1,0x326578),(12,42,13,4,1,0x326578),(17,37,4,14,1,0x326578),(37,40,13,3,1,0x326578),(37,46,13,3,1,0x326578)],
      'spell':[(7,13,24,36,6,0xF9DF97),(32,13,24,36,6,0xF5F8FC),(12,20,4,21,1,0x723E6E),(23,20,4,21,1,0x723E6E),(16,20,7,4,1,0x723E6E),(16,29,7,4,1,0x723E6E),(37,20,4,21,1,0x723E6E),(41,20,9,9,3,0x723E6E),(41,32,10,9,3,0x723E6E)],
      'lock':[(18,9,26,31,13,0xF5F8FC),(23,14,16,26,8,0x425F78),(12,26,38,29,6,0xF5F8FC),(28,33,7,12,3,0x425F78)],
      'cal':[(8,8,46,46,23,0xF5F8FC),(14,14,34,34,17,0x425F78),(21,21,20,20,10,0xF5F8FC),(27,27,8,8,4,0x425F78)],
      'files':[(7,14,22,13,4,0xF5C95D),(7,22,48,30,5,0xF5C95D),(10,28,42,19,4,0xFFE5A9)],
      'shop':[(20,8,22,29,10,0xF5F8FC),(25,13,12,24,6,0x182D43),(10,23,42,31,6,0xF5C95D),(24,34,14,9,4,0xFFF2B5)]}
    defs=[]
    for name,items in shapes.items():
        defs.append('inline constexpr Shape large_'+name+'_shapes[]={'+','.join('{'+','.join(map(str,t))+'}' for t in items)+'};')
        defs.append('inline constexpr Group large_'+name+'={large_'+name+'_shapes,sizeof(large_'+name+'_shapes)/sizeof(Shape),false};')
    source=require_replace(source,marker,marker+'\n'+'\n'.join(defs),1)
    source=require_replace(source,'inline int growth=0,theme=0,equipped=0;','inline int growth=0,theme=0,equipped=0,large_frame=0;',1)
    source=require_replace(source,'  if(departed){','''  // Distinct flash-resident room details, no sprites or additional LVGL widgets.
  if(theme==0){box(15,20,35,43,6,0x23495D);box(19,24,27,35,4,0x90CEDA);box(31,24,3,35,1,0xF5F8FC);box(19,40,27,3,1,0xF5F8FC);}
  else if(theme==1){box(10,83,5,11,2,0x71C78C);box(6,77,13,9,4,0xF4A3B9);box(24,83,5,10,2,0x71C78C);box(20,77,13,9,4,0xF5D77A);}
  else if(theme==2){box(17,20,12,12,6,0xFFF3B8);box(24,18,11,11,5,0x343D70);box(185,15,4,4,2,0xFFFFFF);box(37,54,3,3,1,0xFFFFFF);}
  else {box(11,22,38,34,5,0xC18E51);box(15,26,30,26,4,0xFFDFA1);box(25,29,10,16,4,0xC18E51);}
  if(departed){''',1)
    source=require_replace(source,'box(107+(x-107)*z/100,106+(y-106)*z/100,','box(107+(x-107)*z/100,106+(y-106)*z/100-(large_frame==2||large_frame==3?2:0),',1)
    source=require_replace(source,'  if(equipped==1){scaled','  scaled(79,33,48,4,2,0xACF5DF);\n  if(smiling){box(166,37,5,13,2,0xFFF1B8);box(162,41,13,5,2,0xFFF1B8);}\n  if(equipped==1){scaled',1)
    return source
