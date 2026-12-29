"""ILI934x-only performance and offline educational games (240x320)."""
import re

VERSION="1.2.35"
HEADERS=("cyd_arcade_ili.h",)

def replace(s,old,new):
    if old not in s: raise ValueError("ILI feature reference changed: "+old[:100])
    return s.replace(old,new)

def configure(cfg, Lambda):
    cfg["esphome"]["includes"].extend(HEADERS)
    # Conservative first increase for the ILI934x LCD bus. The independent
    # bit-banged touch SPI bus, pins, calibration, rotation, and buffer stay intact.
    cfg["display"][0]["data_rate"]="20MHz"
    cfg["substitutions"]["touch_poll_interval"]="5ms"
    cfg["substitutions"]["touch_pressure"]="150"
    boot=cfg["esphome"]["on_boot"]["then"]
    edge=next(a for a in boot if "FastTouchEdges" in str(a.get("lambda","")))
    edge["lambda"]=Lambda(str(edge["lambda"]).replace("lv_timer_set_period(timer, 10)","lv_timer_set_period(timer, 5)")
        .replace("App.set_loop_interval(8)","App.set_loop_interval(5)"))
    # 2.8-inch quiz rows have only a three-pixel gap: retain their 1px extension
    # to avoid overlap. Add press lock to launcher tiles and widen the test targets.
    for page in cfg["lvgl"]["pages"]:
        if page["id"] not in ("home_page","settings_page"):continue
        buttons=[w["button"] for w in page["widgets"] if "button" in w]
        ids=[]
        for i,b in enumerate(buttons):
            b.setdefault("id",f"ili_{page['id']}_tile_{i}");ids.append(b["id"])
        if ids:
            edge["lambda"]=Lambda(str(edge["lambda"])+"\nfor(auto *b : {"+", ".join("id("+i+")" for i in ids)+"}) { lv_obj_add_flag(b, LV_OBJ_FLAG_PRESS_LOCK); }")
    edge["lambda"]=Lambda(str(edge["lambda"])+"\nlv_obj_add_flag(id(quiz_next),LV_OBJ_FLAG_PRESS_LOCK);\nlv_obj_set_ext_click_area(id(touch_test_upper),2);\nlv_obj_set_ext_click_area(id(touch_test_lower),2);")
    # Existing touch calibration and per-device thresholds remain intact.
    for script in cfg["script"]:
        if script["id"]=="screen_wake":
            def speed_wake(v):
                if isinstance(v,dict):
                    for k,val in v.items():
                        if k=="lambda" and isinstance(val,str):
                            v[k]=Lambda(val.replace("App.set_loop_interval(8)","App.set_loop_interval(5)"))
                        else:speed_wake(val)
                elif isinstance(v,list):
                    for item in v:speed_wake(item)
            speed_wake(script["then"])
    for script in cfg["script"]:
        sid=script["id"]
        for a in script["then"]:
            if "lambda" not in a:continue
            s=str(a["lambda"])
            if sid=="arcade_render":
                s="cydgames::render_ili();"
            elif sid=="pet_refresh":
                # Do not invalidate static pet decorations on unchanged refresh.
                s=replace(s,"lv_obj_invalidate(id(pixel_scene));lv_obj_add_flag", "if(id(pixel_page)->is_showing() && !id(screen_sleeping))lv_obj_invalidate(id(pixel_scene));lv_obj_add_flag")
                s=s.replace("lv_label_set_text(","cydgames::set_text(")
            a["lambda"]=Lambda(s) if isinstance(a["lambda"],type(Lambda(""))) else s
    for interval in cfg["interval"]:
        for a in interval.get("then",[]):
            if "lambda" not in a:continue
            s=str(a["lambda"])
            if "arcade.tap(cmd" in s:
                interval["interval"]="25ms"
                a["lambda"]=Lambda('''using namespace cydgames;
if(!id(games_page)->is_showing() || id(screen_sleeping) || id(ota_installing)) {
  if(view.root)view.clear();
  return;
}
if(!view.root)return;
const int cmd=view.command;view.command=-1;
if(cmd==100 && view.menu){id(arcade_home).execute();return;}
if(cmd>=110 && cmd<=116 && view.menu){id(arcade_start).execute(cmd-110);return;}
if(cmd==104 && view.menu){id(arcade_quiz).execute();return;}
if(cmd==105 && !view.menu){id(arcade_menu).execute();return;}
if(cmd==106 && !view.menu){id(arcade_start).execute(arcade.mode);return;}
if(view.menu)return;
const auto e=(cmd>=0 && cmd<6)?arcade.tap(cmd,millis()):arcade.tick(millis(),id(touch_in_progress));
if(e.changed)id(arcade_event).execute(e.reward,e.sound);
''')
            if "App.set_loop_interval(8)" in s:
                a["lambda"]=Lambda(s.replace("App.set_loop_interval(8)","App.set_loop_interval(5)"))
            if "if(!id(touch_cal_active)) return;" in s and "touch_cal_samples" in s:
                interval["interval"]="20ms"
    # Clock/battery and settings labels only change when values differ. Keep timers
    # and displays on their existing schedule, but stop repeated invalidation.
    for interval in cfg["interval"]:
        for a in interval.get("then",[]):
            if isinstance(a.get("if"),dict):
                for action in a["if"].get("then",[]):
                    if "lvgl.label.update" in action:
                        u=action["lvgl.label.update"]
                        if u.get("id") in {"home_clock","lock_clock","lock_date","ota_status","wake_ota_status","saver_label","timeout_label"} and isinstance(u.get("text"),Lambda):
                            val=str(u["text"])
                            action.clear()
                            action["lambda"]=Lambda(f"auto value=[&]() -> std::string {{ {val} }}(); cydgames::set_text(id({u['id']}),value.c_str());")
                    if "lambda" in action and "battery_pct_label" in str(action["lambda"]):
                        t=str(action["lambda"])
                        t=replace(t,"const lv_color_t color = lv_color_hex(c);","static int previous=-999; if(p==previous)return; previous=p; const lv_color_t color = lv_color_hex(c);")
                        action["lambda"]=Lambda(t)
    return cfg

def header(source):
    a=source.index("// Small, offline arcade state machine.")
    b=source.index("// Arcade widgets are allocated only on demand",a)
    source=source[:a]+'#include "cyd_arcade_ili.h"\n\n'+source[b:]
    # Cache changes per View lifetime; no redundant re-render on the timers.
    source=replace(source,"  bool menu=false;\n  int command=-1;","  bool menu=false;\n  uint32_t cell_color[6]{},prompt_color=0,feedback_color=0;\n  uint8_t cell_font[6]{};\n  int command=-1;")
    source=replace(source,"lv_obj_set_ext_click_area(cells[i],1);","lv_obj_set_ext_click_area(cells[i],2);")
    source=replace(source,"lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);\n    lv_obj_add_event_cb(o,click", "lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_flag(o,LV_OBJ_FLAG_PRESS_LOCK);\n    lv_obj_add_event_cb(o,click")
    a=source.index("  void show_menu(lv_obj_t *parent,int32_t coins)")
    b=source.index("  void show_game(lv_obj_t *parent)",a)
    source=source[:a]+'''  void show_menu(lv_obj_t *parent,int32_t coins) {
    begin(parent,true);back(100);
    label(root,"Games",64,10,168,&lv_font_montserrat_20);
    const char *names[]={"Memory","Color Hunt","Star Catch","Number Trail","Sum Sprint","Patterns","Number Race","Quiz"};
    const char *subs[]={"Match pairs","Find colors","Catch stars","Order 1-6","Add numbers","Next number","30s challenge","Questions"};
    const uint32_t colors[]={0x7756A7,0x23796B,0x9D6628,0x326A91,0x417F8D,0x714D9B,0xA34D20,0x366DA0};
    for(int i=0;i<8;++i){
      auto *b=button(root,6+(i%2)*116,48+(i/2)*62,112,56,colors[i],i==7?104:110+i);
      label(b,names[i],2,9,108,&lv_font_montserrat_14);
      label(b,subs[i],2,32,108,&lv_font_montserrat_12);
    }
    char tmp[32];snprintf(tmp,sizeof(tmp),"Coins: %ld",(long)coins);
    label(root,tmp,8,303,224,&lv_font_montserrat_12,0xF5C95D);
  }
'''+source[b:]
    source=replace(source,"cells[i]=button(root,4+i%3*78,96+i/3*76,76,68,0x425F78,i);","cells[i]=button(root,7+i%3*78,96+i/3*76,70,70,0x425F78,i);")
    source=replace(source,'labels[i]=label(cells[i],"?",0,24,76,&lv_font_montserrat_18);','labels[i]=label(cells[i],"?",0,0,70,&lv_font_montserrat_18);lv_obj_align(labels[i],LV_ALIGN_CENTER,0,0);')
    marker="} // namespace cydgames\n\n\n// Immutable artwork"
    render='''inline void set_text(lv_obj_t *obj,const char *s){
  if(obj&&std::strcmp(lv_label_get_text(obj),s)!=0)lv_label_set_text(obj,s);
}
inline void render_ili(){
  auto &g=arcade;auto &v=view;if(!v.root||v.menu||!v.title)return;
  static const char *titles[]={"Memory Match","Color Hunt","Star Catch","Number Trail","Sum Sprint","Patterns","Number Race"};
  static const char *names[]={"RED","BLUE","GREEN","PINK","GOLD","TEAL"};
  static const uint32_t colors[]={0xA62A3B,0x285BBD,0x23804D,0xB23E8B,0x926018,0x147C84};
  static const char *symbols[]={"SUN","MOON","TREE"};
  static const uint32_t pairs[]={0x986322,0x5951A8,0x237C52};
  char prompt[64]{},score[64]{},status[64]{};
  set_text(v.title,titles[g.mode]);
  switch(g.mode){
    case MEMORY:snprintf(prompt,sizeof(prompt),"Find the matching pairs");snprintf(score,sizeof(score),"Pairs: %d / 3",g.score);break;
    case COLORS:snprintf(prompt,sizeof(prompt),"Find %s!",names[g.target]);snprintf(score,sizeof(score),"Found: %d / 5",g.score);break;
    case STARS:snprintf(prompt,sizeof(prompt),"Catch the moving star!");snprintf(score,sizeof(score),"Stars: %d / 6   %ds",g.score,g.seconds);break;
    case TRAIL:snprintf(prompt,sizeof(prompt),g.done?"Trail complete!":"Find number %d",g.target+1);snprintf(score,sizeof(score),"Trail: %d / 6",g.score);break;
    case SUM:snprintf(prompt,sizeof(prompt),"%d + %d = ?",g.a,g.b);snprintf(score,sizeof(score),"Correct: %d / 5",g.score);break;
    case PATTERN:snprintf(prompt,sizeof(prompt),"%d, %d, %d, ?",g.a,g.a+g.step,g.a+2*g.step);snprintf(score,sizeof(score),"Correct: %d / 5",g.score);break;
    case RACE:
      snprintf(prompt,sizeof(prompt),g.done?"Race complete!":"Tap number %d",g.target+1);
      snprintf(score,sizeof(score),"Score: %d   %ds",g.score,g.seconds);
      break;
  }
  set_text(v.prompt,prompt);set_text(v.score,score);
  uint32_t pc=g.mode==COLORS?colors[g.target]:0x182D43;
  if(v.prompt_color!=pc){v.prompt_color=pc;lv_obj_set_style_bg_color(v.prompt,lv_color_hex(pc),LV_PART_MAIN);lv_obj_set_style_bg_opa(v.prompt,g.mode==COLORS?LV_OPA_COVER:LV_OPA_TRANSP,LV_PART_MAIN);}
  for(int i=0;i<6;++i){
    uint32_t color=0x425F78;const char *word="-";char number[20]{};
    if(g.mode==MEMORY){
      bool visible=g.done||(g.matched&(1<<i))||i==g.first||i==g.second;
      word=visible?symbols[g.board[i]]:"?";color=visible?pairs[g.board[i]]:0x425F78;
      if(g.matched&(1<<i))color=0x267D55;
    }else if(g.mode==COLORS){word=names[g.board[i]];color=colors[g.board[i]];}
    else if(g.mode==STARS){if(i==g.target&&!g.done){word="* STAR";color=0xA66C20;}}
    else{snprintf(number,sizeof(number),"%d",g.board[i]+1);word=number;
      if(g.mode==TRAIL&&(g.done||g.board[i]<g.target))color=0x267D55;}
    if(v.cell_color[i]!=color){v.cell_color[i]=color;lv_obj_set_style_bg_color(v.cells[i],lv_color_hex(color),LV_PART_MAIN);}
    set_text(v.labels[i],word);
    uint8_t f=(g.mode>=TRAIL)?2:(g.mode==MEMORY&&word[0]=='?'?1:0);
    if(v.cell_font[i]!=f+1){v.cell_font[i]=f+1;lv_obj_set_style_text_font(v.labels[i],f==2?&lv_font_montserrat_24:f==1?&lv_font_montserrat_18:&lv_font_montserrat_14,LV_PART_MAIN);lv_obj_align(v.labels[i],LV_ALIGN_CENTER,0,0);}
  }
  const char *msg="Tap a tile";uint32_t tint=0xF5F8FC;
  if(g.mode==RACE&&g.done){
    snprintf(status,sizeof(status),"Final score: %d",g.score);msg=status;tint=0x70E89A;
  }else if(g.done){
    if(g.earned)snprintf(status,sizeof(status),"Great job! +%d coins",g.earned);else snprintf(status,sizeof(status),"Nice try! Play again");
    msg=status;tint=0x70E89A;
  }else if(g.feedback==PICK)msg="Find its match";
  else if(g.feedback==MATCH||g.feedback==NICE){msg="Great job!";tint=0x70E89A;}
  else if(g.feedback==MISS||g.feedback==WRONG){msg="Try again!";tint=0xFFD49A;}
  set_text(v.feedback,msg);
  if(v.feedback_color!=tint){v.feedback_color=tint;lv_obj_set_style_text_color(v.feedback,lv_color_hex(tint),LV_PART_MAIN);}
  set_text(v.again,g.done?"Play again":"Restart");
}
'''
    return replace(source,marker,render+marker)
