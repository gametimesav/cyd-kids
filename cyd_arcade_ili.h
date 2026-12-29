#pragma once
// Offline six-tile arcade for 240x320 ILI934x boards; no heap or radio.
#include <algorithm>
#include <cstdint>
namespace cydgames {
constexpr int TILES=6, STAR_SECONDS=25, RACE_SECONDS=30;
enum Mode { MEMORY=0, COLORS, STARS, TRAIL, SUM, PATTERN, RACE };
enum Feedback { READY, PICK, MATCH, MISS, NICE, WRONG, FINISHED, TIME_UP };
struct Update { bool changed=false; int reward=0; int sound=0; };
struct Game {
  int mode=MEMORY,feedback=READY,score=0,first=-1,second=-1,target=0;
  int seconds=STAR_SECONDS,a=1,b=1,step=1,earned=0;
  bool done=false;
  uint8_t board[TILES]{},matched=0;
  uint32_t flip_at=0,start_at=0,move_at=0,rng=1;
  uint32_t next(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
  void shuffle(){for(int i=TILES-1;i>0;--i){int j=next()%(i+1);std::swap(board[i],board[j]);}}
  int another(int previous){return (previous+1+next()%(TILES-1))%TILES;}
  void numbers(){for(int i=0;i<TILES;++i)board[i]=i;shuffle();}
  void problem(){
    numbers();
    if(mode==SUM){a=1+next()%3;b=1+next()%(TILES-a);target=a+b-1;}
    else {step=(next()&1)?1:-1;a=step>0?1+next()%3:4+next()%3;target=a+3*step-1;}
  }
  void start(int m,uint32_t now,uint32_t seed){
    *this=Game{};mode=m>=MEMORY&&m<=RACE?m:MEMORY;rng=seed?seed:1;
    start_at=move_at=now;seconds=mode==RACE?RACE_SECONDS:STAR_SECONDS;
    if(mode==SUM||mode==PATTERN){problem();return;}
    for(int i=0;i<TILES;++i)board[i]=mode==MEMORY?i%3:i;
    shuffle();target=mode==TRAIL||mode==RACE?0:next()%TILES;
  }
  Update finish(int reward,int f=FINISHED){
    if(done)return {};
    done=true;feedback=f;earned=reward;return {true,reward,reward?1:0};
  }
  Update tick(uint32_t now,bool touching=false){
    if(done)return {};
    if(mode==MEMORY&&second>=0&&uint32_t(now-flip_at)>=900){first=second=-1;feedback=READY;return {true,0,0};}
    if(mode!=STARS&&mode!=RACE)return {};
    const int duration=mode==STARS?STAR_SECONDS:RACE_SECONDS;
    const int remaining=duration-int(std::min<uint32_t>(duration,uint32_t(now-start_at)/1000));
    if(!remaining){seconds=0;return finish(mode==STARS&&score>=3?1:0,TIME_UP);}
    bool changed=remaining!=seconds;seconds=remaining;
    if(mode==STARS&&!touching&&uint32_t(now-move_at)>=2000){target=another(target);move_at=now;changed=true;}
    return {changed,0,0};
  }
  Update tap(int i,uint32_t now){
    if(done||i<0||i>=TILES)return {};
    if(mode==MEMORY){
      if(second>=0||i==first||(matched&(1<<i)))return {};
      if(first<0){first=i;feedback=PICK;return {true,0,0};}
      if(board[first]==board[i]){matched|=(1<<first)|(1<<i);first=-1;if(++score==3)return finish(3);feedback=MATCH;return {true,0,1};}
      second=i;flip_at=now;feedback=MISS;return {true,0,-1};
    }
    if(mode==COLORS){
      if(board[i]!=target){feedback=WRONG;return {true,0,-1};}
      if(++score>=5)return finish(2);
      target=another(target);shuffle();feedback=NICE;return {true,0,1};
    }
    if(mode==STARS){
      if(uint32_t(now-start_at)>=STAR_SECONDS*1000U)return tick(now,true);
      if(i!=target){feedback=WRONG;return {true,0,0};}
      if(++score>=TILES)return finish(2);
      target=another(target);move_at=now;feedback=NICE;return {true,0,1};
    }
    if(mode==RACE&&uint32_t(now-start_at)>=RACE_SECONDS*1000U)return tick(now,true);
    if(board[i]!=target){feedback=WRONG;return {true,0,-1};}
    ++score;feedback=NICE;
    if(mode==TRAIL){
      if(score==TILES)return finish(2);
      ++target;
    }else if(mode==SUM||mode==PATTERN){
      if(score>=5)return finish(2);
      problem();
    }else if(mode==RACE){
      if(score>=99)return finish(0);
      target=(target+1)%TILES;if(target==0)numbers();
    }
    return {true,0,1};
  }
};
inline Game arcade;
}
