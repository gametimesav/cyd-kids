#pragma once
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esphome/core/log.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace cyd_probe {
// The CYD 2.8-inch display SPI bus. GPIO12 is MISO: always input.
constexpr gpio_num_t CS=GPIO_NUM_15, DC=GPIO_NUM_2, CLK=GPIO_NUM_14,
                     MOSI=GPIO_NUM_13, MISO=GPIO_NUM_12;
inline void begin() {
  gpio_config_t out{};
  out.pin_bit_mask=(1ULL<<CS)|(1ULL<<DC)|(1ULL<<CLK)|(1ULL<<MOSI);
  out.mode=GPIO_MODE_OUTPUT;
  out.pull_up_en=GPIO_PULLUP_DISABLE;
  out.pull_down_en=GPIO_PULLDOWN_DISABLE;
  out.intr_type=GPIO_INTR_DISABLE;
  gpio_config(&out);
  gpio_set_level(CS,1); gpio_set_level(DC,1); gpio_set_level(CLK,0); gpio_set_level(MOSI,0);
  gpio_config_t in{};
  in.pin_bit_mask=1ULL<<MISO; in.mode=GPIO_MODE_INPUT;
  in.pull_up_en=GPIO_PULLUP_DISABLE; in.pull_down_en=GPIO_PULLDOWN_DISABLE;
  in.intr_type=GPIO_INTR_DISABLE; gpio_config(&in);
}
inline uint8_t transfer(uint8_t value) {
  uint8_t result=0;
  for(int bit=7;bit>=0;--bit){
    gpio_set_level(MOSI,(value>>bit)&1);
    esp_rom_delay_us(2);
    gpio_set_level(CLK,1); esp_rom_delay_us(2);
    result=(result<<1)|gpio_get_level(MISO);
    gpio_set_level(CLK,0); esp_rom_delay_us(2);
  }
  return result;
}
inline void write_data(uint8_t cmd,uint8_t val){
  gpio_set_level(CS,0); gpio_set_level(DC,0); transfer(cmd);
  gpio_set_level(DC,1); transfer(val); gpio_set_level(CS,1);
}
template<size_t N> inline std::array<uint8_t,N> read(uint8_t cmd){
  std::array<uint8_t,N> bytes{};
  gpio_set_level(CS,0); gpio_set_level(DC,0); transfer(cmd);
  gpio_set_level(DC,1);
  for(auto &b:bytes)b=transfer(0);
  gpio_set_level(CS,1);
  return bytes;
}
inline uint8_t indexed(uint8_t cmd,uint8_t index){
  write_data(0xD9,0x10+index);
  return read<1>(cmd)[0];
}
// Detect known signatures only. Blank or vendor-specific unreadable IDs stay UNKNOWN.
// Scan plausible register dummy-byte/bit alignments, not arbitrary patterns.
template<size_t N> inline bool matches(const std::array<uint8_t,N>& raw,
                                      const uint8_t* signature,size_t n) {
  for(size_t offset=0;offset<=9 && offset+n*8<=N*8;offset++){
    bool equal=true;
    for(size_t i=0;i<n;i++){
      uint8_t value=0;
      for(int bit=0;bit<8;bit++){
        size_t p=offset+i*8+bit;
        value=(value<<1)|((raw[p/8]>>(7-p%8))&1);
      }
      if(value!=signature[i]){equal=false;break;}
    }
    if(equal)return true;
  }
  return false;
}
struct Scan {
  std::array<uint8_t,5> r04{}, d3{};
  std::array<uint8_t,4> index{};
  const char* model="UNKNOWN";
};
inline Scan scan(){
  Scan s;
  s.r04=read<5>(0x04);
  s.d3=read<5>(0xD3);
  for(uint8_t i=0;i<4;i++)s.index[i]=indexed(0xD3,i);
  const uint8_t ili1[]={0x00,0x93,0x41},ili2[]={0x00,0x93,0x42},st[]={0x85,0x85,0x52},st_alt[]={0x81,0x81,0xB3};
  bool a=matches(s.d3,ili1,3)||(s.index[2]==0x93&&s.index[3]==0x41);
  bool b=matches(s.d3,ili2,3)||(s.index[2]==0x93&&s.index[3]==0x42);
  // Alternate documented ST7789 module ID; includes one-bit shifted reads.
  // Observed register 04: 40 C0 D9 FF 80 -> 81 81 B3.
  bool c=matches(s.r04,st,3)||matches(s.r04,st_alt,3);
  if(int(a)+int(b)+int(c)==1)s.model=a?"ILI9341":b?"ILI9342":"ST7789";
  return s;
}
inline void report(float adc34){
  const auto a=scan(), b=scan();
  auto same=a.r04==b.r04 && a.d3==b.d3 && a.index==b.index && !strcmp(a.model,b.model);
  const char* model=same?a.model:"UNKNOWN";
  ESP_LOGI("cyd_probe","CYD_PROBE_V1 model=%s r04=%02X%02X%02X%02X%02X d3=%02X%02X%02X%02X%02X idx=%02X%02X%02X%02X adc34_mv=%d",
    model,a.r04[0],a.r04[1],a.r04[2],a.r04[3],a.r04[4],a.d3[0],a.d3[1],a.d3[2],a.d3[3],a.d3[4],a.index[0],a.index[1],a.index[2],a.index[3], std::isfinite(adc34) ? int(adc34 * 1000.0f + 0.5f) : -1);
}
}
