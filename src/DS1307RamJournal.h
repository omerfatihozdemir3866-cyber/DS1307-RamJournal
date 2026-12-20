// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <Wire.h>

class DS1307RamJournal {
 public:
  explicit DS1307RamJournal(TwoWire &bus = Wire) : bus_(bus) {}
  // The complete 56-byte backup RAM is reserved for two 28-byte slots.
  static constexpr uint8_t Capacity = 23;
  enum class Result { Ok, EmptyOrCorrupt, IoError, BadArgument };
  struct Record { uint8_t size, data[Capacity]; };

  Result load(Record &out) {
    uint8_t slots[2][28];
    if (!readBoth(slots)) return Result::IoError;
    const int i = latest(slots);
    if (i < 0) return Result::EmptyOrCorrupt;
    out = {};
    out.size = slots[i][2];
    for (uint8_t j=0; j<out.size; ++j) out.data[j] = slots[i][3+j];
    return Result::Ok;
  }

  Result save(const uint8_t *data, size_t n) {
    if (n > Capacity || (!data && n)) return Result::BadArgument;
    uint8_t slots[2][28];
    if (!readBoth(slots)) return Result::IoError;
    const int prev = latest(slots);
    const uint8_t base = prev == 0 ? 0x24 : 0x08;
    uint8_t next[28] = {};
    next[1] = prev < 0 ? 0 : uint8_t(slots[prev][1] + 1);
    next[2] = uint8_t(n);
    for (size_t j=0; j<n; ++j) next[3+j] = data[j];
    const uint16_t crc = checksum(next);
    next[26] = uint8_t(crc);
    next[27] = uint8_t(crc >> 8);
    // Invalidate the alternate slot first. Commit only after the payload.
    if (!store(base, next, 1) || !store(base+1, next+1, 27)) return Result::IoError;
    next[0] = 0xA7;
    if (!store(base, next, 1)) return Result::IoError;
    uint8_t check[28];
    if (!fetch(base, check, sizeof check)) return Result::IoError;
    for (int j=0; j<28; ++j) if (check[j]!=next[j]) return Result::IoError;
    return Result::Ok;
  }

 private:
  bool readBoth(uint8_t (&s)[2][28]) {
    return fetch(0x08, s[0], 28) && fetch(0x24, s[1], 28);
  }
  static uint16_t checksum(const uint8_t *s) {
    uint16_t crc = 0xFFFF;
    for (int i=1; i<26; ++i) {
      crc ^= uint16_t(s[i]) << 8;
      for (int j=0; j<8; ++j)
        crc = uint16_t((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0));
    }
    return crc;
  }
  static bool valid(const uint8_t *s) {
    return s[0]==0xA7 && s[2]<=Capacity && checksum(s)==(s[26] | (uint16_t(s[27]) << 8));
  }
  static int latest(const uint8_t (&s)[2][28]) {
    if (!valid(s[0])) return valid(s[1]) ? 1 : -1;
    if (!valid(s[1])) return 0;
    const uint8_t delta = uint8_t(s[1][1] - s[0][1]);
    return delta && delta < 128 ? 1 : 0;
  }
  TwoWire &bus_;
  static constexpr uint8_t address = 0x68;
  bool fetch(uint8_t reg, uint8_t *dst, size_t n) {
    bus_.beginTransmission(address);
    const bool queued = bus_.write(reg) == 1;
    if (bus_.endTransmission(!queued) || !queued) return false;
    if (bus_.requestFrom(address, n, true) != n) return false;
    for (size_t i=0; i<n; ++i) {
      const int v = bus_.read();
      if (v < 0) return false;
      dst[i] = uint8_t(v);
    }
    return true;
  }
  bool store(uint8_t reg, const uint8_t *data, size_t n) {
    bus_.beginTransmission(address);
    const bool queued = bus_.write(reg)==1 && bus_.write(data,n)==n;
    return bus_.endTransmission()==0 && queued;
  }
};
