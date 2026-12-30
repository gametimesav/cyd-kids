#include "../cyd_arcade4.h"
#include "../cyd_sd4.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace cydgames;
static int find(Game &g,int v){for(int i=0;i<8;i++)if(g.board[i]==v)return i;return -1;}
static void test_sd_recovery(){
  constexpr int timeout=0x107, fat_error=-1;
  bool conservative=false, reset_ok=true;
  int resets=0;
  std::vector<int> clocks, errors;
  auto attempt=[&](int khz){clocks.push_back(khz);assert(!errors.empty());int err=errors.front();errors.erase(errors.begin());return err;};
  auto recover=[&](){++resets;return reset_ok;};
  auto retryable=[](int err){return err==timeout;};
  auto run=[&](std::vector<int> results,bool retry=true){errors=results;clocks.clear();resets=0;int e=cydsd4::mount(conservative,retry,attempt,recover,retryable);assert(errors.empty());return e;};
  assert(run({0})==0 && clocks==std::vector<int>({4000}) && !resets && !conservative);
  assert(run({fat_error})==fat_error && !resets && !conservative);
  assert(run({timeout,0})==0 && clocks==std::vector<int>({4000,1000}) && resets==1 && !conservative);
  assert(run({timeout,timeout})==timeout && resets==2 && conservative);
  assert(run({0},false)==0 && clocks==std::vector<int>({1000}) && !resets && !conservative);
  assert(run({timeout},false)==timeout && resets==1 && conservative);
  reset_ok=false;
  assert(run({timeout})==timeout && clocks==std::vector<int>({1000}) && resets==1 && conservative);
}
int main(){
  test_sd_recovery();
  Game g;
  for(int seed=1;seed<=100;seed++){
    g.start(MEMORY,0,seed);for(int v=0;v<4;v++){int first=-1,second=-1;for(int i=0;i<8;i++)if(g.board[i]==v){if(first<0)first=i;else second=i;}assert(first>=0&&second>=0);g.tap(first,1);g.tap(second,2);}
    assert(g.done&&g.score==4&&g.earned==3&&!g.tap(0,3).reward);
    g.start(COLORS,0,seed);for(int i=0;i<7;i++)g.tap(find(g,g.target),100+i);assert(g.done&&g.earned==2);
    g.start(STARS,0,seed);for(int i=0;i<8;i++)g.tap(g.target,100+i);assert(g.done&&g.earned==2);
    g.start(STARS,0,seed);assert(g.tick(30000).changed&&g.done&&g.earned==0);
    g.start(TRAIL,0,seed);for(int i=0;i<8;i++){assert(g.target==i);g.tap(find(g,i),10+i);}assert(g.done&&g.earned==2);
    for(int mode:{SUM,PATTERN}){
      g.start(mode,0,seed);
      for(int i=0;i<5;i++){
        assert(g.target>=0&&g.target<8);
        assert(g.target+1==(mode==SUM?g.a+g.b:g.a+3*g.step));
        auto wrong=g.tap(find(g,(g.target+1)%8),10);assert(wrong.sound==-1&&g.score==i);
        g.tap(find(g,g.target),20+i);
      }
      assert(g.done&&g.earned==2);
    }
    g.start(RACE,50000,seed);assert(g.seconds==30&&g.score==0);
    for(int i=0;i<16;i++)g.tap(find(g,g.target),50001+i);
    assert(g.score==16&&g.target==0);
    assert(g.tick(80000).changed&&g.done&&g.earned==0);
  }
  std::cout<<"CYD 4-inch offline game tests passed\n";
}
