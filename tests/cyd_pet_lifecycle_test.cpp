#include "../cyd_pet_lifecycle.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace cydpetlife;
int main(){
  int32_t p[]={41,0,0,1,80,80,80};
  int32_t g[]={987,75,1000,0,7,2,15,3,0,ALIVE};
  assert(press(p,g,2000)==Action::None);
  // Existing decay/care thresholds: care above 10 clears the neglect streak.
  g[8]=20;
  assert(!care_hour(p,g,false));
  assert(p[4]==77&&p[5]==78&&p[6]==78&&g[8]==0);
  p[4]=10;p[5]=10;p[6]=98;
  for(int i=0;i<47;i++)assert(!care_hour(p,g,true));
  assert(g[8]==47&&g[9]==ALIVE&&p[6]==100);
  assert(care_hour(p,g,true));
  assert(g[9]==DEPARTED&&g[8]==48);
  int32_t oldp[7],oldg[10];
  std::memcpy(oldp,p,sizeof(p));std::memcpy(oldg,g,sizeof(g));
  for(int i=0;i<100;++i)assert(!care_hour(p,g,false));
  assert(std::memcmp(oldp,p,sizeof(p))==0&&std::memcmp(oldg,g,sizeof(g))==0);
  assert(press(p,g,2000)==Action::Acknowledged);
  // First tap only acknowledges, even when data was saved before upgrading.
  assert(g[9]==ACKNOWLEDGED&&g[0]==987&&g[1]==75&&p[0]==41);
  assert(!care_hour(p,g,true));
  assert(press(p,g,2000)==Action::NewPet);
  assert(g[9]==ALIVE&&g[0]==0&&g[1]==0&&g[2]==2000&&g[3]==0&&g[8]==0);
  assert(p[4]==80&&p[5]==80&&p[6]==80&&p[1]==2&&p[2]==1);
  assert(p[0]==41&&p[3]==1&&g[4]==7&&g[5]==2&&g[6]==15&&g[7]==3);
  assert(press(p,g,2001)==Action::None);
  // Second lifecycle and offline adoption; keep any already-purchased supplies.
  g[9]=DEPARTED;p[1]=7;p[2]=6;
  assert(press(p,g,0)==Action::Acknowledged);
  assert(press(p,g,0)==Action::NewPet);
  assert(g[2]==0&&p[1]==7&&p[2]==6&&g[9]==ALIVE);
  std::puts("Pet lifecycle tests passed: neglect, one-shot death, acknowledgement, new pet, saved purchases.");
}
