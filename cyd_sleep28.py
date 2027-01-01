"""2.8-inch-only screen sleep fixes, independent of display/touch tuning."""

HEADER="cyd_sleep28.h"
VERSION="1.2.37"

def replace_once(s, old, new):
    if s.count(old)!=1:
        raise ValueError("2.8-inch sleep reference changed: "+old[:100])
    return s.replace(old,new)

def configure(cfg, Lambda):
    cfg["esphome"]["includes"].append(HEADER)
    backlight=next(l for l in cfg["light"] if l["id"]=="backlight")
    # Start dark until normal boot determines whether this was maintenance.
    backlight["restore_mode"]="ALWAYS_OFF"
    boot=cfg["esphome"]["on_boot"]["then"]
    boot[0]["lambda"]=Lambda(str(boot[0]["lambda"])+'''
const uint32_t saved_dark=cydsleep28::consume_marker(esp_reset_reason()==ESP_RST_SW);
cydsleep28::boot_dark=cydsleep28::valid_marker(saved_dark) && !${force_touch_calibration} && id(touch_cal_data)[7];
cydsleep28::boot_scheduled=cydsleep28::boot_dark && (saved_dark&cydsleep28::SCHEDULED);
''')
    index=next(i for i,a in enumerate(boot) if "light.turn_on" in a)
    boot[index]={"if":{"condition":{"lambda":Lambda("return !cydsleep28::boot_dark;")},"then":[boot[index]]}}
    boot.append({"if":{
        "condition":{"lambda":Lambda("return cydsleep28::boot_dark;")},
        "then":[
            {"lvgl.page.show":"lock_page"},
            {"lambda":Lambda('''
id(screen_sleeping)=true;id(screen_dimmed)=false;id(touch_in_progress)=false;
id(scheduled_sleep)=cydsleep28::boot_scheduled;id(schedule_night_seen)=cydsleep28::boot_scheduled;
id(last_activity_ms)=millis();cydsleep28::guard.enter(millis());
ESP_LOGI("cyd_sleep","Maintenance finished; display remains asleep");
''')},
            {"lvgl.pause":None},
            {"lambda":Lambda("App.set_loop_interval(16);")}
        ]}})
    # Only the asleep gesture is debounced; normal taps and calibration keep
    # their existing response. Wake on release, not on the initial touch.
    touch=cfg["touchscreen"][0]
    press=touch["on_touch"][0]
    press["lambda"]=Lambda('''
if(id(screen_sleeping)){
  id(touch_in_progress)=true;cydsleep28::guard.press(millis());return;
}
'''+str(press["lambda"]))
    release=touch["on_release"][0]
    release["lambda"]=Lambda(replace_once(str(release["lambda"]),'''id(last_activity_ms) = millis();
id(touch_in_progress) = false;
if (id(screen_sleeping)) {
  id(scheduled_sleep)=false; id(screen_wake).execute();
  return;
}''','''id(touch_in_progress) = false;
if (id(screen_sleeping)) {
  const bool confirmed=cydsleep28::guard.release(millis());
  if(confirmed&&!id(ota_installing)){
    ESP_LOGI("cyd_sleep","Wake: confirmed touch");
    id(scheduled_sleep)=false;id(screen_wake).execute();
  }
  return;
}
id(last_activity_ms) = millis();'''))
    scripts={s["id"]:s for s in cfg["script"]}
    sleeping=scripts["screen_sleep"]["then"][1]["if"]["then"]
    flag=next(a for a in sleeping if "lambda" in a and "id(screen_sleeping) = true" in str(a["lambda"]))
    flag["lambda"]=Lambda(str(flag["lambda"])+'''
cydsleep28::guard.enter(millis());
ESP_LOGI("cyd_sleep","Display asleep");
''')
    # Maintenance still runs on its original schedule, including when asleep.
    # Save a one-shot marker before the software reboot; don't turn on the
    # screen or change pages in that case. Awake/manual checks retain their UI.
    def maintenance(node):
        hits=0
        if isinstance(node,list):
            for i in range(len(node)-1):
                if node[i].get("script.execute")=="screen_wake" and node[i+1].get("lvgl.page.show")=="ota_busy_page":
                    node[i:i+2]=[{"if":{
                        "condition":{"lambda":Lambda("return id(screen_sleeping);")},
                        "then":[{"lambda":Lambda('''
if(!cydsleep28::save_marker(id(scheduled_sleep)))
  ESP_LOGW("cyd_sleep","Could not save asleep state before maintenance");
else ESP_LOGI("cyd_sleep","Starting maintenance without waking display");
''')}],
                        "else":[{"script.execute":"screen_wake"},{"lvgl.page.show":"ota_busy_page"}]
                    }}]
                    return 1
            for a in node:hits+=maintenance(a)
        elif isinstance(node,dict):
            for a in node.values():hits+=maintenance(a)
        return hits
    for name in ("ota_install","monitor_check"):
        if maintenance(scripts[name]["then"])!=1:raise ValueError("Unexpected maintenance action: "+name)
    # Scheduled wake is intentional; log it separately for diagnosis.
    for interval in cfg["interval"]:
        for a in interval.get("then",[]):
            if "lambda" in a and "if(id(scheduled_sleep))" in str(a["lambda"]):
                a["lambda"]=Lambda(replace_once(str(a["lambda"]),
                    "if(id(screen_sleeping)) id(screen_wake).execute();",
                    'if(id(screen_sleeping)) { ESP_LOGI("cyd_sleep","Wake: parent schedule"); id(screen_wake).execute(); }'))
    return cfg

def header(source):
    # Preferences already exist in the shared header. A separate key avoids
    # changing saved learning, OTA, monitor, or Wi-Fi state layouts.
    return source+'''
#include "cyd_sleep28.h"
namespace cydsleep28 {
inline bool boot_dark=false,boot_scheduled=false;
inline auto &sleep_pref(){
  static auto pref=esphome::global_preferences->make_preference<uint32_t>(0x43595328UL,true);
  return pref;
}
inline bool save_marker(bool scheduled){
  uint32_t value=marker(scheduled);
  return sleep_pref().save(&value)&&esphome::global_preferences->sync();
}
inline uint32_t consume_marker(bool software_reset){
  uint32_t value=0;
  if(!sleep_pref().load(&value)||!valid_marker(value))return 0;
  uint32_t clear=0;
  if(!sleep_pref().save(&clear)||!esphome::global_preferences->sync())
    ESP_LOGW("cyd_sleep","Could not clear maintenance sleep marker");
  return restore_dark(value,software_reset)?value:0;
}
}
'''
