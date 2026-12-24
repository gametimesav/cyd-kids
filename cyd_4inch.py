"""LCDWIKI E32R40T resistive 320x480 hardware and layout port.

Only applied by build-factory.py to the explicit st7796-4inch profile.
Reference: https://www.lcdwiki.com/4.0inch_ESP32-32E_Display
"""
import re

FONT = {12:14, 14:18, 16:20, 18:22, 20:24, 24:30, 28:34, 48:48}

def fonts(value):
    return re.sub(r'(?<=montserrat_)\d+', lambda m: str(FONT.get(int(m[0]), int(m[0]))), value)

def sx(v):
    return v*4//3

def sy(v):
    return v*3//2

def scale_widgets(value, Lambda):
    """Scale only LVGL geometry keys, never trigger data, ADC, IDs or colors."""
    if isinstance(value, dict):
        for k, v in value.items():
            if type(v) is int and k in ('x','width'):
                value[k] = sx(v)
            elif type(v) is int and k in ('y','height'):
                value[k] = sy(v)
            elif type(v) is int and k in ('radius','border_width','shadow_width'):
                value[k] = sx(v)
            elif isinstance(v, str) and k in ('text_font','default_font'):
                value[k] = fonts(v)
            else:
                scale_widgets(v, Lambda)
    elif isinstance(value, list):
        for v in value:
            scale_widgets(v, Lambda)

def require_replace(s, old, new, count=None):
    n=s.count(old)
    if not n or (count is not None and n!=count):
        raise ValueError(f'4-inch port: expected {count or "one or more"} occurrences of {old!r}, got {n}')
    return s.replace(old,new)

def configure(cfg, Lambda):
    """Use reference board pin assignments, keeping original 2.8-inch settings untouched."""
    cfg['substitutions']['battery_builtin']='true'
    cfg['spi']=[{'id':'lcd_spi','clk_pin':14,'mosi_pin':13,'miso_pin':12,'interface':'spi2'}]
    panel=cfg['display'][0]
    panel.update(cs_pin=15,dc_pin=2,color_order='BGR',invert_colors=False,
                 dimensions={'width':320,'height':480})
    touch=cfg['touchscreen'][0]
    touch.update(spi_id='lcd_spi', interrupt_pin=36, calibration={'x_min':250,'x_max':3850,'y_min':250,'y_max':3850},
                 transform={'swap_xy':False,'mirror_x':False,'mirror_y':True})
    next(o for o in cfg['output'] if o['id']=='backlight_pwm')['pin']=27
    # External SPI CS must be inactive; SD itself is managed on SPI3 by cyd_files.h.
    cfg.setdefault('switch',[]).append({'platform':'gpio','id':'external_spi_deselect','internal':True,
         'pin':{'number':21,'inverted':True},'restore_mode':'ALWAYS_OFF'})
    next(g for g in cfg['globals'] if g['id']=='touch_cal_data')['initial_value']='{250,3850,250,3850,0,0,1,0}'
    # 2% of 320x480 RGB565 is about 6 KiB, not a full framebuffer.
    cfg['lvgl']['buffer_size']='2%'
    scale_widgets(cfg['lvgl'], Lambda)
    # Calibration math and direct-size updates live in lambdas, not widget YAML.
    edits=[
       ('239-int(touch.x)','319-int(touch.x)'),
       ('319-int(touch.y)','479-int(touch.y)'),
       ('{20,219,219,20,120}','{27,292,292,27,160}'),
       ('{20,20,299,299,160}','{30,30,449,449,240}'),
       ('tx[n]-11,ty[n]-11','tx[n]-14,ty[n]-16'),
       ('/199.f, dy=(b-t)/279.f','/265.f, dy=(b-t)/419.f'),
       ('l-20*dx, x1=r+20*dx','l-27*dx, x1=r+27*dx'),
       ('t-20*dy, y1=b+20*dy','t-30*dy, y1=b+30*dy'),
       ('-tx[i])>22','-tx[i])>29'),
       ('-ty[i])>25','-ty[i])>38'),
       ('(64,p[4]*64/100)','(85,p[4]*85/100)'),
       ('(64,p[5]*64/100)','(85,p[5]*85/100)'),
       ('(64,p[6]*64/100)','(85,p[6]*85/100)'),
       ('(25*p+50)/100','(33*p+50)/100'),
       ('lv_obj_get_height(id(quiz_question))>64','lv_obj_get_height(id(quiz_question))>96'),
       ('240x320 panel','320x480 panel')
    ]
    hits={old:0 for old,_ in edits}
    def rewrite(o):
        if isinstance(o, dict):
            for k,v in o.items():
                if k=='lambda' and isinstance(v,str):
                    s=fonts(v)
                    for old,new in edits:
                        hits[old]+=s.count(old);s=s.replace(old,new)
                    o[k]=type(v)(s)
                else: rewrite(v)
        elif isinstance(o,list):
            for v in o: rewrite(v)
    rewrite(cfg)
    if not all(hits.values()): raise ValueError(f'4-inch layout references changed: {hits}')
    return cfg

def header(source):
    """Scale dynamic arcade, Wi-Fi overlays and vector artwork in the generated header."""
    source=fonts(source)
    source=require_replace(source,'namespace cydgames {\nstruct View {',
        '''namespace cydlayout {
inline bool landscape=false;
inline int x(int v){ return landscape ? v*3/2 : v*4/3; }
inline int y(int v){ return landscape ? v*4/3 : v*3/2; }
}
namespace cydgames {
struct View {''',1)
    source=require_replace(source,'lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);',
       'lv_obj_set_pos(o,cydlayout::x(x),cydlayout::y(y));lv_obj_set_width(o,cydlayout::x(w));',1)
    source=require_replace(source,'lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);',
       'lv_obj_set_pos(o,cydlayout::x(x),cydlayout::y(y));lv_obj_set_size(o,cydlayout::x(w),cydlayout::y(h));',2)
    source=require_replace(source,'d.radius=s.r;', 'd.radius=cydlayout::x(s.r);',1)
    source=require_replace(source,'lv_area_t a={origin.x1+s.x,origin.y1+s.y,origin.x1+s.x+s.w-1,origin.y1+s.y+s.h-1};',
       'lv_area_t a={origin.x1+cydlayout::x(s.x),origin.y1+cydlayout::y(s.y),origin.x1+cydlayout::x(s.x+s.w)-1,origin.y1+cydlayout::y(s.y+s.h)-1};',1)
    source=require_replace(source,'root=nullptr;status=nullptr;input=nullptr;connection=nullptr;reveal_label=nullptr;revealed=false;command=0;',
       'root=nullptr;status=nullptr;input=nullptr;connection=nullptr;reveal_label=nullptr;revealed=false;command=0;cydlayout::landscape=false;',1)
    source=require_replace(source,'root=Reminder::box(screen,0,0,320,240,0x182D43,0);',
       'cydlayout::landscape=true;root=Reminder::box(screen,0,0,320,240,0x182D43,0);',1)
    source=require_replace(source,'lv_obj_set_pos(input,5,41);lv_obj_set_size(input,238,36);',
       'lv_obj_set_pos(input,cydlayout::x(5),cydlayout::y(41));lv_obj_set_size(input,cydlayout::x(238),cydlayout::y(36));',1)
    source=require_replace(source,'lv_obj_set_pos(kb,0,95);lv_obj_set_size(kb,320,145);',
       'lv_obj_set_pos(kb,0,cydlayout::y(95));lv_obj_set_size(kb,480,320-cydlayout::y(95));',1)
    # Artwork always uses portrait scaling. Never depend on keyboard orientation.
    source=source.replace('d.radius=cydlayout::x(s.r);','d.radius=s.r*4/3;').replace('origin.x1+cydlayout::x(s.x),origin.y1+cydlayout::y(s.y),origin.x1+cydlayout::x(s.x+s.w)-1,origin.y1+cydlayout::y(s.y+s.h)-1','origin.x1+s.x*4/3,origin.y1+s.y*3/2,origin.x1+(s.x+s.w)*4/3-1,origin.y1+(s.y+s.h)*3/2-1')
    return source
