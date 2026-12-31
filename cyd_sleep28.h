#pragma once
#include <cstdint>

namespace cydsleep28 {
// Sleep-only filter: reject the power-down transient and isolated short
// contact/release pulses. Awake touch handling and pressure are unchanged.
struct WakeGuard {
  uint32_t slept_at=0, pressed_at=0;
  bool candidate=false;
  void enter(uint32_t now){slept_at=now;pressed_at=0;candidate=false;}
  void press(uint32_t now){
    candidate=uint32_t(now-slept_at)>=250U;
    pressed_at=now;
  }
  bool release(uint32_t now){
    const bool wake=candidate && uint32_t(now-pressed_at)>=70U;
    candidate=false;
    return wake;
  }
};
inline WakeGuard guard;
inline constexpr uint32_t DARK=0x43595330UL, SCHEDULED=1U;
inline uint32_t marker(bool scheduled){return DARK|(scheduled?SCHEDULED:0U);}
inline bool valid_marker(uint32_t value){return value==DARK || value==(DARK|SCHEDULED);}
inline bool restore_dark(uint32_t value,bool software_reset){return software_reset&&valid_marker(value);}
}
