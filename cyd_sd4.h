#pragma once

// 4-inch only: one normal mount and at most one recovery attempt.
// A reset must succeed before retrying. Keep a conservative transfer speed
// until the card mounts successfully; never format or change files here.
namespace cydsd4 {
inline constexpr int normal_khz=4000, recovery_khz=1000;
template<class Attempt, class Recover, class Retryable>
int mount(bool &conservative, bool allow_retry, Attempt attempt, Recover recover, Retryable retryable) {
  int err=attempt(conservative?recovery_khz:normal_khz);
  if(err==0){conservative=false;return 0;}
  if(!retryable(err))return err;
  conservative=true;
  if(!recover()||!allow_retry)return err;
  err=attempt(recovery_khz);
  if(err==0)conservative=false;
  else if(retryable(err))recover();
  return err;
}
}
