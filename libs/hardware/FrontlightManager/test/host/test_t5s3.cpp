// LilyGo T5 S3: BL_EN gates a PT4103 boost whose soft start takes about 180 us
// and restarts on every EN low. Every non-zero brightness has to hold EN high
// for longer than that in each PWM period, or the light stays dark.
#include <BoardConfig.h>
#include <FrontlightManager.h>

#include <cassert>
#include <cstdio>

uint32_t fakeFreq = 0, fakeDuty = 0;
uint8_t fakeBits = 0;
int8_t fakePin = -1;

int main() {
  constexpr double kSoftStartUs = 180.0;
  FrontlightManager light;
  assert(light.begin());
  assert(fakePin == 11);
  assert(fakeFreq > 0 && fakeFreq <= 1000);
  assert(fakeDuty == 0);
  const uint32_t full = (1u << fakeBits) - 1u;
  uint32_t last = 0;
  for (int pct = 1; pct <= 100; ++pct) {
    light.setBrightness(static_cast<uint8_t>(pct));
    const double onUs = 1e6 / fakeFreq * fakeDuty / full;
    assert(onUs > kSoftStartUs);
    assert(fakeDuty >= last);
    last = fakeDuty;
  }
  assert(last == full);
  light.setBrightness(0);
  assert(fakeDuty == 0);
  puts("LilyGo T5 S3 frontlight tests passed");
}
