// LilyGo T5 S3: powering off through the BQ25896 @0x6B (REG09 bit 5 opens the
// BATFET; bit 3 would delay that) against a register-file model of the charger.
#include <cstdio>
#include <vector>

#include "../../src/BatteryMonitor.cpp"

namespace {
uint8_t regs[32] = {};
bool present = true;
}  // namespace

bool hostI2cWrite(const uint8_t addr, const std::vector<uint8_t>& bytes) {
  if (addr != 0x6B || !present || bytes.size() != 2 || bytes[0] >= sizeof(regs)) return false;
  regs[bytes[0]] = bytes[1];
  return true;
}
bool hostI2cRead(const uint8_t addr, const uint8_t reg, uint8_t* out, const size_t length) {
  if (addr != 0x6B || !present || length != 1 || reg >= sizeof(regs)) return false;
  *out = regs[reg];
  return true;
}

int main() {
  int failed = 0;
  const auto check = [&](const bool ok, const char* what) {
    if (!ok) ++failed, std::printf("FAIL %s\n", what);
  };
  regs[0x06] = 0x5E;
  regs[0x09] = 0x4C;  // delay bit and two unrelated bits set
  check(BatteryMonitor::enterShipMode(), "ship mode accepted");
  check(regs[0x09] == 0x64, "BATFET off at once, other bits kept");
  check(regs[0x06] == 0x5E, "charge voltage untouched");
  present = false;
  check(!BatteryMonitor::enterShipMode(), "a silent charger is reported");
  if (!failed) std::puts("BQ25896 power-off tests passed");
  return failed != 0;
}
