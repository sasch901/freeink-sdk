// LilyGo T5 S3: a gauge that is ready and holds the board's profile must come
// through a boot without a reset, which would make it estimate the charge anew.
#include <cstdio>
#include <map>
#include <vector>

#include "../../src/BatteryMonitor.cpp"

namespace {
constexpr uint16_t INITCOMP = 0x0020;  // OperationStatus bit 5 (TRM)

std::map<uint16_t, uint8_t> memory;
uint16_t opStatus = 0;
uint16_t selected = 0;
uint16_t lastControl = 0;
int badReads = 0;  // data-memory reads to garble
int resets = 0;
int configUpdates = 0;

void loadProfile() {
  memory.clear();
  for (const auto& e : BQ27220_DATA_MEMORY) {
    for (int i = 0; i < e.size; ++i) memory[e.address + i] = static_cast<uint8_t>(e.value >> (8 * (e.size - 1 - i)));
  }
}
void sec(const uint16_t value) { opStatus = static_cast<uint16_t>((opStatus & ~0x0006) | value << 1); }
}  // namespace

bool hostI2cWrite(const uint8_t addr, const std::vector<uint8_t>& b) {
  if (addr != 0x55) return false;
  if (b.size() < 3) return b.size() == 1;
  const uint16_t word = static_cast<uint16_t>(b[1] | b[2] << 8);
  if (b[0] == 0x00) {
    if (word == 0x3672 && lastControl == 0x0414) sec(2);
    if (word == 0xFFFF && lastControl == 0xFFFF) sec(1);
    if (word == 0x0030) sec(3);
    if (word == 0x0041) ++resets, opStatus |= INITCOMP;
    if (word == 0x0090) ++configUpdates, opStatus |= 0x0400;
    if (word == 0x0091) opStatus &= ~0x0400;
    lastControl = word;
  } else if (b[0] == 0x3E) {
    selected = word;
    for (size_t i = 3; i < b.size(); ++i) memory[static_cast<uint16_t>(word + i - 3)] = b[i];
  }
  return true;
}

bool hostI2cRead(const uint8_t addr, const uint8_t reg, uint8_t* out, const size_t length) {
  if (addr != 0x55) return false;
  uint16_t word = 0;
  if (reg == 0x3A) word = opStatus;
  if (reg == 0x40 && lastControl == BQ27220_CONTROL_DEVICE_NUMBER) {
    word = BQ27220_DEVICE_ID;
    lastControl = 0;
  } else if (reg == 0x40) {
    for (size_t i = 0; i < length; ++i) out[i] = memory[static_cast<uint16_t>(selected + i)];
    if (badReads > 0) --badReads, out[0] ^= 0xFF;
    return true;
  }
  for (size_t i = 0; i < length; ++i) out[i] = static_cast<uint8_t>(word >> (8 * i));
  return true;
}

int main() {
  int failed = 0;
  const auto check = [&](const bool ok, const char* what) {
    if (!ok) ++failed, std::printf("FAIL %s\n", what);
  };
  const auto boot = [&](const uint16_t status) {
    resets = configUpdates = 0;
    lastControl = 0;
    opStatus = status;
    sec(3);
    return bq27220EnsureProfile(0x55);
  };

  loadProfile();
  check(boot(INITCOMP), "a ready gauge is accepted");
  check(resets == 0 && configUpdates == 0, "a ready gauge is not reset");
  check(!BatteryMonitor::gaugeWasReset(), "and not reported as reset");

  badReads = 1;
  check(boot(INITCOMP) && resets == 0, "one garbled read does not reset the gauge");

  memory[0x929F] ^= 0xFF;
  check(boot(INITCOMP), "a gauge without the profile is loaded");
  check(resets == 1 && configUpdates == 1, "by one reset and one update");
  check(BatteryMonitor::gaugeWasReset(), "and reported as reset");
  check(boot(INITCOMP) && resets == 0, "the next boot leaves it alone");

  check(boot(0) && resets == 1, "a gauge that never finished starting is reset");
  if (!failed) std::puts("BQ27220 T5 S3 profile tests passed");
  return failed != 0;
}
