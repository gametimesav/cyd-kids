#pragma once
// Standalone rules for the 4-inch arcade. No display, SD, network or heap dependencies.
#include <algorithm>
#include <cstdint>
namespace cydgames {
enum Mode { MEMORY=0, COLORS=1, STARS=2, TRAIL=3, SUM=4, PATTERN=5, DUEL=6 };
enum Feedback { READY, PICK, MATCH, MISS, NICE, WRONG, FINISHED, TIME_UP };
struct Update { bool changed=false; int reward=0; int sound=0; };
struct Game {
  int mode=MEMORY,feedback=READY,score=0,first=-1,second=-1,target=0;
  int seconds=30, a=1,b=1,step=1,room=0,earned=0;
  bool done=false;
  uint8_t board[8]{}, matched=0;
  uint32_t flip_at=0,start_at=0,move_at=0,rng=1;
  uint32_t next(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
  void shuffle(){for(int i=7;i>0;--i){int j=next()%(i+1);std::swap(board[i],board[j]);}}
  int another(int prev){return (prev+1+next()%7)%8;}
  void numbers(){for(int i=0;i<8;++i)board[i]=i;shuffle();}
  void problem(){
    numbers();
    if(mode==SUM){a=1+next()%4;b=1+next()%(8-a);target=a+b-1;}
    else {step=1+next()%2;a=1+next()%(8-3*step);target=a+3*step-1;}
  }
  void start(int m,uint32_t now,uint32_t seed){
    *this=Game{};mode=m>=MEMORY&&m<=DUEL?m:MEMORY;rng=seed?seed:1;
    start_at=move_at=now;
    if(mode==SUM||mode==PATTERN){problem();return;}
    for(int i=0;i<8;++i)board[i]=mode==MEMORY?i%4:i;
    shuffle();target=(mode==TRAIL||mode==DUEL)?0:next()%8;
  }
  Update finish(int reward,int f=FINISHED){
    if(done)return {};
    done=true;feedback=f;earned=reward;return {true,reward,reward?1:0};
  }
  Update tick(uint32_t now,bool touching=false){
    if(done)return {};
    if(mode==MEMORY&&second>=0&&uint32_t(now-flip_at)>=900){first=second=-1;feedback=READY;return {true,0,0};}
    if(mode!=STARS&&mode!=DUEL)return {};
    if(mode==DUEL&&!room)return {};
    int remaining=30-int(std::min<uint32_t>(30,uint32_t(now-start_at)/1000));
    if(!remaining){seconds=0;return finish(mode==STARS&&score>=4?1:0,TIME_UP);}
    bool changed=remaining!=seconds;seconds=remaining;
    if(mode==STARS&&!touching&&uint32_t(now-move_at)>=uint32_t(std::max(950,2450-score*180))){
      target=another(target);move_at=now;changed=true;
    }
    return {changed,0,0};
  }
  Update tap(int i,uint32_t now){
    if(done||i<0||i>=8)return {};
    if(mode==MEMORY){
      if(second>=0||i==first||(matched&(1<<i)))return {};
      if(first<0){first=i;feedback=PICK;return {true,0,0};}
      if(board[first]==board[i]){matched|=(1<<first)|(1<<i);first=-1;if(++score==4)return finish(3);feedback=MATCH;return {true,0,1};}
      second=i;flip_at=now;feedback=MISS;return {true,0,-1};
    }
    if(mode==COLORS){
      if(board[i]!=target){feedback=WRONG;return {true,0,-1};}
      if(++score>=7)return finish(2);
      target=another(target);shuffle();feedback=NICE;return {true,0,1};
    }
    if(mode==STARS){
      if(uint32_t(now-start_at)>=30000)return tick(now,true);
      if(i!=target){feedback=WRONG;return {true,0,0};}
      if(++score>=8)return finish(2);
      target=another(target);move_at=now;feedback=NICE;return {true,0,1};
    }
    if(mode==DUEL&&!room){
      if(i>=4)return {};
      room=i+1;start_at=now;seconds=30;numbers();return {true,0,0};
    }
    if(mode==DUEL&&uint32_t(now-start_at)>=30000)return tick(now,true);
    if(board[i]!=target){feedback=WRONG;return {true,0,-1};}
    ++score;feedback=NICE;
    if(mode==TRAIL){
      if(score==8)return finish(2);
      ++target;
    }else if(mode==SUM||mode==PATTERN){
      if(score>=5)return finish(2);
      problem();
    }else if(mode==DUEL){
      if(score>=99)return finish(0);
      target=(target+1)%8;if(target==0)numbers();
    }
    return {true,0,1};
  }
};
inline Game arcade;
}
