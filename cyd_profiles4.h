#pragma once
#include <cstdint>
#include <cstring>
// Local profile state contains no name, credential, or telemetry.
namespace cydprofiles4 {
constexpr uint32_t MAGIC=0x43595034, KEY=0x43595046;
constexpr int COUNT=3, GUEST=3;
struct Player {
  int32_t pet[7]{0,2,1,0,80,80,80};
  int32_t growth[10]{0,0,0,0,0,0,1,0,0,0};
  uint32_t stats[5]{};
  int32_t grade=0,level=0;
};
struct Store {
  uint32_t magic=MAGIC;
  uint32_t active=0;
  Player players[COUNT]{};
};
inline Player capture(const int32_t *pet,const int32_t *growth,const uint32_t *stats,int grade,int level) {
  Player p{};std::memcpy(p.pet,pet,sizeof(p.pet));std::memcpy(p.growth,growth,sizeof(p.growth));
  std::memcpy(p.stats,stats,sizeof(p.stats));p.grade=grade;p.level=level;return p;
}
inline void apply(const Player &p,int32_t *pet,int32_t *growth,uint32_t *stats,int &grade,int &level) {
  std::memcpy(pet,p.pet,sizeof(p.pet));std::memcpy(growth,p.growth,sizeof(p.growth));
  std::memcpy(stats,p.stats,sizeof(p.stats));grade=p.grade;level=p.level;
}
inline bool valid(const Store &s){return s.magic==MAGIC&&s.active<COUNT;}
inline const char *name(int i){return i==0?"Player 1":i==1?"Player 2":i==2?"Player 3":"Guest";}
}
#ifndef CYD_PROFILE_HOST_TEST
namespace cydprofiles4 {
inline Store saved{};
inline int current=0;
inline bool ready=false;
inline esphome::ESPPreferenceObject &pref(){
  static auto p=esphome::global_preferences->make_preference<Store>(KEY,true);return p;
}
inline bool boot(int32_t *pet,int32_t *growth,uint32_t *stats,int &grade,int &level){
  if(!pref().load(&saved)||!valid(saved)){
    saved=Store{};saved.players[0]=capture(pet,growth,stats,grade,level);
    if(!pref().save(&saved)||!esphome::global_preferences->sync())return false;
  }
  ready=true;current=int(saved.active);apply(saved.players[current],pet,growth,stats,grade,level);return true;
}
inline bool snapshot(const Player &p){
  if(!ready||current==GUEST)return true;
  if(std::memcmp(&p,&saved.players[current],sizeof(p))==0)return true;
  auto old=saved.players[current];saved.players[current]=p;
  if(pref().save(&saved))return true;
  saved.players[current]=old;return false;
}
inline bool select(int pick,int32_t *pet,int32_t *growth,uint32_t *stats,int &grade,int &level){
  if(pick<0||pick>GUEST||!ready)return false;
  if(pick==current)return true;
  Store next=saved;
  if(current!=GUEST)next.players[current]=capture(pet,growth,stats,grade,level);
  if(pick!=GUEST)next.active=pick;
  if(!pref().save(&next)||!esphome::global_preferences->sync()){
    pref().save(&saved);return false;
  }
  saved=next;current=pick;
  Player p=pick==GUEST?Player{}:saved.players[pick];apply(p,pet,growth,stats,grade,level);return true;
}
}
#endif
