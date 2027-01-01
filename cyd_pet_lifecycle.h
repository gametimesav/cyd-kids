#pragma once
#include <algorithm>
#include <cstdint>

// Shared persistent Pixel lifecycle. The old g[9] flag remains compatible:
// 0 alive, 1 departed/unacknowledged, 2 departed/acknowledged.
namespace cydpetlife {
inline constexpr int32_t ALIVE=0, DEPARTED=1, ACKNOWLEDGED=2;
enum class Action { None, Acknowledged, NewPet };

inline bool care_hour(int32_t *p, int32_t *g, bool resting) {
  if(g[9]!=ALIVE)return false;
  p[4]=std::max<int32_t>(0,p[4]-3);
  p[5]=std::max<int32_t>(0,p[5]-2);
  p[6]=resting?std::min<int32_t>(100,p[6]+4):std::max<int32_t>(0,p[6]-2);
  if(p[4]<=10||p[5]<=10)++g[8];else g[8]=0;
  if(g[8]<48)return false;
  g[9]=DEPARTED;
  return true; // transition only; drives the one-time death sound
}

inline Action press(int32_t *p,int32_t *g,int32_t epoch) {
  if(g[9]==ALIVE)return Action::None;
  if(g[9]!=ACKNOWLEDGED){
    g[9]=ACKNOWLEDGED;
    return Action::Acknowledged;
  }
  // Adoption resets only the pet's age, XP, needs and neglect state.
  // Keep earned coins, items, clothing, rooms and device preferences.
  g[0]=0;g[1]=0;g[2]=std::max<int32_t>(0,epoch);g[3]=0;
  g[8]=0;g[9]=ALIVE;
  p[1]=std::max<int32_t>(2,p[1]);p[2]=std::max<int32_t>(1,p[2]);
  p[4]=p[5]=p[6]=80;
  return Action::NewPet;
}
}
