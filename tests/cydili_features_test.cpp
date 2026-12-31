#include "../cyd_arcade_ili.h"
#include "../cyd_sleep28.h"
#include <cassert>
#include <iostream>
using namespace cydgames;
static int find(const Game &g,int value){
  for(int i=0;i<TILES;++i)if(g.board[i]==value)return i;
  return -1;
}
int main(){
  // Wake only on a real press/release after the sleep transition.
  cydsleep28::WakeGuard wake;
  wake.enter(1000);
  assert(!wake.release(1500)); // stale/unpaired release
  wake.press(1100);assert(!wake.release(1400)); // power-down transient
  wake.press(1500);assert(!wake.release(1520)); // brief electrical noise
  wake.press(1600);assert(!wake.release(1669)); // just below threshold
  wake.press(1700);assert(wake.release(1770)); // intentional tap
  assert(!wake.release(1800)); // consume contact only once
  wake.enter(0xffffff00U);
  wake.press(0xffffff00U+300U);
  assert(wake.release(0xffffff00U+400U)); // millis rollover
  assert(cydsleep28::restore_dark(cydsleep28::marker(false),true));
  assert(cydsleep28::restore_dark(cydsleep28::marker(true),true));
  assert(!cydsleep28::restore_dark(cydsleep28::marker(false),false));
  assert(!cydsleep28::restore_dark(0,true));
  assert(!cydsleep28::restore_dark(0x1234,true));
  Game g;
  bool descending=false,ascending=false;
  for(int seed=1;seed<=100;++seed){
    g.start(MEMORY,100,seed);
    int other=find(g,(g.board[0]+1)%3);
    assert(g.tap(0,101).changed && !g.tap(0,102).changed);
    assert(g.tap(other,103).sound==-1 && !g.tick(1002).changed);
    assert(g.tick(1003).changed && g.first==-1 && g.second==-1);
    for(int value=0;value<3;++value){
      int first=find(g,value),second=-1;
      for(int i=first+1;i<TILES;++i)if(g.board[i]==value)second=i;
      assert(first>=0 && second>=0);
      g.tap(first,1100);g.tap(second,1101);
    }
    assert(g.done && g.score==3 && g.earned==3 && !g.tap(0,1102).reward);
    g.start(COLORS,0,seed);
    assert(g.tap(find(g,(g.target+1)%6),1).sound==-1 && g.score==0);
    for(int i=0;i<5;++i)g.tap(find(g,g.target),10+i);
    assert(g.done && g.earned==2);
    g.start(STARS,0,seed);
    int target=g.target;
    g.tick(2000,true);assert(g.target==target);
    g.tick(2001,false);assert(g.target!=target);
    assert(!g.tap((g.target+1)%6,2002).reward && g.score==0);
    for(int i=0;i<6;++i)g.tap(g.target,2003+i);
    assert(g.done && g.earned==2 && !g.tick(25000).reward);
    g.start(STARS,0,seed);
    for(int i=0;i<3;++i)g.tap(g.target,100+i);
    assert(g.tick(24999).changed && !g.done);
    assert(g.tick(25000).reward==1 && g.done && !g.tick(26000).reward);
    g.start(STARS,0,seed);assert(g.tap(g.target,25000).reward==0 && g.done && g.score==0);
    g.start(TRAIL,0,seed);
    for(int i=0;i<6;++i){assert(g.target==i);g.tap(find(g,i),10+i);}
    assert(g.done && g.earned==2);
    for(int mode:{SUM,PATTERN}){
      g.start(mode,0,seed);
      for(int i=0;i<5;++i){
        assert(g.target>=0 && g.target<6);
        assert(g.target+1==(mode==SUM?g.a+g.b:g.a+3*g.step));
        if(mode==PATTERN){ascending|=g.step==1;descending|=g.step==-1;}
        assert(g.tap(find(g,(g.target+1)%6),10).sound==-1 && g.score==i);
        g.tap(find(g,g.target),20+i);
      }
      assert(g.done && g.earned==2 && !g.tap(1,30).reward);
    }
    g.start(RACE,50000,seed);assert(g.seconds==30 && g.score==0);
    for(int i=0;i<18;++i)g.tap(find(g,g.target),50001+i);
    assert(g.score==18 && g.target==0);
    assert(g.tick(79999).changed && !g.done);
    assert(g.tick(80000).changed && g.done && g.earned==0);
    g.start(RACE,0xfffffff0U,seed);assert(g.tick(0xfffffff0U+30000U).changed && g.done);
  }
  assert(descending && ascending);
  std::cout<<"ILI934x six-tile arcade tests passed (100 seeds; seven games)\n";
}
