#!/usr/bin/env python3
"""Build credential-free factory binaries and ESP Web Tools manifests.
Run from any directory using Python 3.12+, ESPHome 2026.12.2.
"""
import argparse
import json
import hashlib
import re
import shutil
import subprocess
import sys
from pathlib import Path
import yaml
import cyd_4inch
import cyd_features4
import cyd_features_ili
import cyd_sleep28

ROOT = Path(__file__).resolve().parent

MODELS = {"ili9341": "ESP32-2432S028", "ili9341-battery": "ESP32-2432S028", "st7789": "ESP32-2432S028-7789", "ili9342": "ESP32-2432S028-9342", "st7796-4inch": "ST7796"}
ILI_VARIANTS = {"ili9341", "ili9341-battery", "ili9342"}
class Tagged(str):
    pass
class Lambda(Tagged):
    pass
class Secret(Tagged):
    pass
class Hex(str):
    pass
class Loader(yaml.SafeLoader):
    pass
class Dumper(yaml.SafeDumper):
    pass
Loader.add_constructor("!lambda", lambda l,n: Lambda(l.construct_scalar(n)))
Loader.add_constructor("!secret", lambda l,n: Secret(l.construct_scalar(n)))
def int_constructor(l,n):
    raw=l.construct_scalar(n)
    return Hex(raw) if raw.lower().startswith("0x") else yaml.SafeLoader.construct_yaml_int(l,n)
Loader.add_constructor("tag:yaml.org,2002:int",int_constructor)
Dumper.add_representer(Lambda,lambda d,v:d.represent_scalar("!lambda",v,style="|"))
Dumper.add_representer(Secret,lambda d,v:d.represent_scalar("!secret",v))
Dumper.add_representer(Hex,lambda d,v:d.represent_scalar("tag:yaml.org,2002:int",v))
VERSION = str(yaml.load((ROOT/"cyd-kids.yaml").read_text(),Loader=Loader)["substitutions"]["firmware_version"])
if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", VERSION):
    raise ValueError("Firmware version must be MAJOR.MINOR.PATCH")
def version_for(variant):
    if variant == "st7796-4inch": return cyd_4inch.VERSION
    if variant in MODELS: return cyd_sleep28.VERSION
    return VERSION
def build_config(variant, work):
    work.mkdir(parents=True,exist_ok=True)
    if variant == "probe":
        shutil.copyfile(ROOT/"display-probe.yaml",work/"firmware.yaml")
        shutil.copyfile(ROOT/"display_probe.h",work/"display_probe.h")
        return work/"firmware.yaml", "cyd-display-probe"
    cfg=yaml.load((ROOT/"cyd-kids.yaml").read_text(),Loader=Loader)
    cfg["substitutions"]["display_model"]=MODELS[variant]
    cfg["substitutions"]["device_name"]="cyd-kids"
    cfg["esphome"]["friendly_name"]="CYD Kids"
    cfg["esphome"]["name_add_mac_suffix"]=True
    cfg["substitutions"]["firmware_version"]=version_for(variant)
    cfg["esphome"]["project"]={"name":"gametimesav.cyd-kids","version":version_for(variant)}
    # Every factory image pulls only its own controller's OTA manifest.
    cfg["substitutions"]["ota_variant"]=variant
    # The shared baseline is kept for ST7789; independent overlays tune the other boards.
    cfg["substitutions"]["battery_builtin"]="true" if variant == "ili9341-battery" else "false"
    home_pin = {"ili9341": "GPIO27", "ili9342": "GPIO27",
                "ili9341-battery": "GPIO27", "st7796-4inch": "GPIO32"}.get(variant)
    if home_pin:
        # Pulse meter latches a short press in its ISR. On E32R40T, GPIO27
        # is the backlight, so its Home input is GPIO32 on the I2C header.
        # Unlike delayed_on on a GPIO binary sensor, the total survives if the
        # button is already released before the application loop can process it.
        cfg.setdefault("sensor", []).append({
            "platform": "pulse_meter", "id": "physical_home_button", "internal": True,
            "pin": {"number": home_pin, "mode": {"input": True, "pullup": True}, "inverted": True},
            "internal_filter": "12ms", "internal_filter_mode": "PULSE",
            "total": {
                "id": "physical_home_press_count", "internal": True,
                "on_value": [{"lambda": Lambda("""if(x<=0 || !id(home_input_ready))return;
static bool seen=false;
static uint32_t last=0;
const uint32_t now=millis();
if(seen && uint32_t(now-last)<150UL)return;
seen=true;last=now;
ESP_LOGI("cyd_home","Button pulse captured (total=%u)",(unsigned)x);
id(physical_home).execute();""")}],
            },
        })
    else:
        # ST7789 does not configure a physical Home input or install the action.
        cfg["script"] = [entry for entry in cfg["script"] if entry.get("id") != "physical_home"]
        cfg["globals"] = [entry for entry in cfg["globals"] if entry.get("id") != "home_input_ready"]
        cfg["esphome"]["on_boot"]["then"] = [entry for entry in cfg["esphome"]["on_boot"]["then"] if str(entry.get("lambda","")) != "id(home_input_ready)=true;"]
    if variant == "st7796-4inch":
        cyd_4inch.configure(cfg, Lambda)
    elif variant in ILI_VARIANTS:
        cyd_features_ili.configure(cfg, Lambda)
    if variant != "st7796-4inch":
        cyd_sleep28.configure(cfg, Lambda)
    assert "api" not in cfg and "mqtt" not in cfg
    assert cfg["ota"][0]["platform"]=="http_request"
    source=yaml.dump(cfg,Dumper=Dumper,sort_keys=False,allow_unicode=True,width=110)
    if "!secret" in source:
        raise RuntimeError("Refusing to build factory firmware with secret references")
    if variant == "st7796-4inch":
        (work/"cyd_files.h").write_text(cyd_4inch.header((ROOT/"cyd_files.h").read_text()))
        for header in cyd_features4.HEADERS:
            shutil.copyfile(ROOT/header,work/header)
    elif variant in ILI_VARIANTS:
        (work/"cyd_files.h").write_text(cyd_sleep28.header(cyd_features_ili.header((ROOT/"cyd_files.h").read_text())))
        for header in cyd_features_ili.HEADERS:
            shutil.copyfile(ROOT/header,work/header)
    else:
        (work/"cyd_files.h").write_text(cyd_sleep28.header((ROOT/"cyd_files.h").read_text()))
    if variant != "st7796-4inch":
        shutil.copyfile(ROOT/cyd_sleep28.HEADER,work/cyd_sleep28.HEADER)
    shutil.copyfile(ROOT/"cyd_pet_lifecycle.h",work/"cyd_pet_lifecycle.h")
    target=work/"firmware.yaml"
    target.write_text(source)
    return target,"cyd-kids"
def factory_filename(variant):
    return "probe.factory.bin" if variant=="probe" else f"{variant}.{version_for(variant)}.factory.bin"
def manifest(variant):
    probe=variant=="probe"
    return {"name":"CYD Display Probe" if probe else "CYD Kids "+variant.upper(),
            "version":"1.0" if probe else version_for(variant),
            "new_install_prompt_erase":True,
            "new_install_improv_wait_time":0 if probe else 20,
            "builds":[{"chipFamily":"ESP32","parts":[{"path":factory_filename(variant),"offset":0}]}]}
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--variant",choices=["all","probe",*MODELS],default="all")
    parser.add_argument("--output",type=Path,default=ROOT/"installer-dist")
    parser.add_argument("--validate-only",action="store_true")
    args=parser.parse_args()
    variants=["probe",*MODELS] if args.variant=="all" else [args.variant]
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    for name in variants:
        work=ROOT/".factory-build"/name
        source,device=build_config(name,work)
        subprocess.run([sys.executable,"-m","esphome","config" if args.validate_only else "compile",str(source)],cwd=work,check=True)
        if args.validate_only: continue
        merged=list((work/".esphome"/"build").rglob("firmware.factory.bin"))
        if len(merged)!=1 or merged[0].stat().st_size<100000:
            raise RuntimeError(f"Expected one merged factory binary for {name}, got {merged}")
        shutil.copyfile(merged[0],out/factory_filename(name))
        payload=json.dumps(manifest(name),indent=2)+"\n"
        (out/(name+".json")).write_text(payload)
        if name != "probe":
            (out/f"{name}.{version_for(name)}.json").write_text(payload)
        if name != "probe":
            ota=list((work/".esphome"/"build").rglob("firmware.ota.bin"))
            if len(ota)!=1 or ota[0].stat().st_size<100000:
                raise RuntimeError(f"Expected one OTA application image for {name}, got {ota}")
            filename=f"{name}.{version_for(name)}.ota.bin"
            shutil.copyfile(ota[0],out/filename)
            digest=hashlib.md5((out/filename).read_bytes()).hexdigest()
            data={"name":"CYD Kids "+name.upper(),"version":version_for(name),
                  "builds":[{"chipFamily":"ESP32","ota":{"path":"https://gametimesav.github.io/cyd-kids/"+filename,
                    "md5":digest,"release_url":"https://github.com/gametimesav/cyd-kids/blob/main/CHANGELOG.md",
                    "summary":"CYD Kids "+version_for(name)}}]}
            (out/(name+".ota.json")).write_text(json.dumps(data,indent=2)+"\n")
    if not args.validate_only:
        shutil.copyfile(ROOT/"installer.html",out/"index.html")
        shutil.copyfile(ROOT/"installer-guide.md",out/"README.md")
        shutil.copyfile(ROOT/"start-installer.py",out/"start-installer.py")
if __name__=="__main__":main()
