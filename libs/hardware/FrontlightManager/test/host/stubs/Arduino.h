#pragma once
#include <cstddef>
#include <cstdint>
inline unsigned long fakeNow = 0;
inline unsigned long millis() { return fakeNow; }
inline void delay(unsigned long ms) { fakeNow += ms; }
// Defined by test_t5s3.cpp, which checks the LEDC setup; the Picco has no LEDC light.
#if FREEINK_DEVICE_LILYGO
extern uint32_t fakeFreq, fakeDuty;
extern uint8_t fakeBits;
extern int8_t fakePin;
inline void ledcSetup(uint8_t, uint32_t freq, uint8_t bits) { fakeFreq = freq, fakeBits = bits; }
inline void ledcAttachPin(int8_t pin, uint8_t) { fakePin = pin; }
inline void ledcWrite(uint8_t, uint32_t duty) { fakeDuty = duty; }
#else
inline void ledcSetup(uint8_t, uint32_t, uint8_t) {}
inline void ledcAttachPin(int8_t, uint8_t) {}
inline void ledcWrite(uint8_t, uint32_t) {}
#endif
inline void ledcDetachPin(int8_t) {}
#include <initializer_list>
constexpr int HIGH = 1, LOW = 0, OUTPUT = 3;
inline int Serial = 0;
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
