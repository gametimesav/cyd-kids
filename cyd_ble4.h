#pragma once
// Opt-in, nonconnectable local scoreboard. No identity, BLE pairing, Internet,
// child data, external commands, or background discovery. Controller only.
#include "cyd_ble_protocol4.h"
#include "esp_bt.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include <atomic>
namespace cydble4 {
inline std::atomic<uint32_t> local_key{0},peer{0},ack{0};
inline bool initialized=false,enabled=false,running=false,waiting=false,failed=false;
inline uint8_t address[6]{},room=0,last_score=255,last_done=255;
inline uint16_t nonce=0,expected=0;
inline int stage=0;
inline uint32_t sent_at=0,finish_at=0,started_at=0;
inline int receive(uint8_t *p,uint16_t n){
  if(n<3||p[0]!=4||p[2]>n-3)return 0;
  if(p[1]==0x0e&&n>=7){
    uint16_t op=uint16_t(p[4])|(uint16_t(p[5])<<8);ack.store(uint32_t(op)|(uint32_t(p[6])<<16)|0x80000000UL);return 0;
  }
  if(p[1]==0x0f&&n>=7){
    uint16_t op=uint16_t(p[5])|(uint16_t(p[6])<<8);if(p[3])ack.store(uint32_t(op)|(uint32_t(p[3])<<16)|0x80000000UL);return 0;
  }
  if(p[1]!=0x3e||n<5||p[3]!=2)return 0;
  uint32_t k=local_key.load();if(!k)return 0;
  size_t end=3+p[2],off=5;
  for(unsigned i=0;i<p[4]&&off+10<=end;++i){
    size_t len=p[off+8];if(len>31||off+10+len>end)break;
    Packet d;
    if(decode(p+off+9,len,d)&&d.room==(k>>16)&&d.nonce!=(k&0xffff)){
      uint32_t prior=peer.load();
      if(!prior||(prior&0xffff)==d.nonce)peer.store(uint32_t(d.nonce)|(uint32_t(d.score)<<16)|(uint32_t(d.done)<<24));
    }
    off+=10+len;
  }return 0;
}
inline void available(){}
inline const esp_vhci_host_callback_t callbacks{available,receive};
inline void stop(){
  local_key.store(0);
  if(enabled){esp_bt_controller_disable();enabled=false;}
  if(initialized){esp_bt_controller_deinit();initialized=false;}
  running=waiting=false;
}
inline bool start(uint8_t r){
  stop();peer.store(0);ack.store(0);failed=false;room=r;stage=0;finish_at=0;started_at=0;last_score=last_done=255;
  // Leave enough contiguous heap for LVGL and Wi-Fi. Refuse rather than crash.
  auto caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  if(heap_caps_get_free_size(caps)<50000||heap_caps_get_largest_free_block(caps)<16000){failed=true;return false;}
  nonce=uint16_t(esp_random());if(!nonce)nonce=1;
  for(auto &v:address)v=uint8_t(esp_random());address[5]|=0xc0; // ephemeral random static address
  esp_bt_controller_config_t cfg=BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  if(esp_bt_controller_init(&cfg)!=ESP_OK){failed=true;return false;}
  initialized=true;
  if(esp_bt_controller_enable(ESP_BT_MODE_BLE)!=ESP_OK){stop();failed=true;return false;}
  enabled=true;
  if(esp_vhci_host_register_callback(&callbacks)!=ESP_OK){stop();failed=true;return false;}
  local_key.store((uint32_t(room)<<16)|nonce);return true;
}
inline bool send(uint16_t op,const uint8_t *p,uint8_t n,uint32_t now){
  if(waiting||!enabled||!esp_vhci_host_check_send_available()||n>32)return false;
  uint8_t cmd[36]{1,uint8_t(op),uint8_t(op>>8),n};if(n)std::memcpy(cmd+4,p,n);
  ack.store(0);expected=op;sent_at=now;waiting=true;esp_vhci_host_send_packet(cmd,n+4);return true;
}
inline void tick(uint32_t now,int score,bool done){
  if(!enabled)return;
  if(!started_at)started_at=now;
  if(stage<9&&uint32_t(now-started_at)>8000){stop();failed=true;return;}
  if(done&&!finish_at)finish_at=now;
  if(finish_at&&uint32_t(now-finish_at)>10000){stop();return;}
  if(waiting){
    uint32_t a=ack.exchange(0);
    if((a&0x80000000UL)&&uint16_t(a)==expected){
      waiting=false;if((a>>16)&255){stop();failed=true;return;}
      if(stage<9)++stage;
    }else if(uint32_t(now-sent_at)>2000){stop();failed=true;return;}
    if(waiting)return;
  }
  uint8_t adv[32];encode(adv,{room,nonce,uint8_t(score),done});
  switch(stage){
    case 0:send(0x0c03,nullptr,0,now);break; // Reset
    case 1:{const uint8_t mask[8]={0,0,0,0,0,0,0,0x20};send(0x0c01,mask,8,now);break;}
    case 2:{const uint8_t mask[8]={2,0,0,0,0,0,0,0};send(0x2001,mask,8,now);break;}
    case 3:send(0x2005,address,6,now);break;
    case 4:{const uint8_t params[15]={0xa0,0,0xa0,0,3,1,0,0,0,0,0,0,0,7,0};send(0x2006,params,15,now);break;}
    case 5:if(send(0x2008,adv,32,now)){last_score=score;last_done=done;}break;
    case 6:{const uint8_t on=1;send(0x200a,&on,1,now);break;}
    case 7:{const uint8_t params[7]={0,0x80,0,0x30,0,1,0};send(0x200b,params,7,now);break;}
    case 8:{const uint8_t on[2]={1,0};send(0x200c,on,2,now);break;}
    default:running=true;if(last_score!=score||last_done!=done){if(send(0x2008,adv,32,now)){last_score=score;last_done=done;}}break;
  }
}
inline int peer_score(){uint32_t p=peer.load();return p?int((p>>16)&255):-1;}
inline bool peer_done(){return (peer.load()>>24)&1;}
inline void release_for_maintenance(){
  // Safe-mode boot never offers games. Release unused controller memory for TLS.
  if(esp_bt_controller_get_status()==ESP_BT_CONTROLLER_STATUS_IDLE)esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
}
}
