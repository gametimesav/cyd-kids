#include "../cyd_arcade4.h"
#include <cassert>
#include <iostream>
using namespace cydgames;
static int find(Game &g,int v){for(int i=0;i<8;i++)if(g.board[i]==v)return i;return -1;}
int main(){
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
