#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace cydble4 {
inline constexpr uint8_t UUID[16]={0x7a,0x84,0x29,0x62,0x35,0x6b,0x4e,0x36,0x99,0x7d,0xa8,0x57,0x47,0x30,0x9b,0x15};
struct Packet {uint8_t room=0;uint16_t nonce=0;uint8_t score=0;bool done=false;};
inline void encode(uint8_t (&data)[32],const Packet &p){
  std::memset(data,0,32);data[0]=26;data[1]=2;data[2]=1;data[3]=6;
  data[4]=22;data[5]=0x21;std::memcpy(data+6,UUID,16);
  data[22]=p.room;data[23]=uint8_t(p.nonce);data[24]=uint8_t(p.nonce>>8);
  data[25]=p.score;data[26]=p.done?1:0;
}
inline bool decode(const uint8_t *data,size_t n,Packet &out){
  for(size_t i=0;i<n;){
    size_t len=data[i++];if(!len||len>n-i)return false;
    if(len==22&&data[i]==0x21&&std::memcmp(data+i+1,UUID,16)==0){
      auto *p=data+i+17;uint16_t nonce=uint16_t(p[1])|(uint16_t(p[2])<<8);
      if(p[0]<1||p[0]>4||!nonce||p[3]>99||p[4]>1)return false;
      out={p[0],nonce,p[3],p[4]!=0};return true;
    }
    i+=len;
  }return false;
}
}
