#pragma once

#include <stdint.h>

// One-shot OTA power continuity record. The record is only a hint to restore
// the previously active state once after a confirmed OTA restart; it is never
// a request to force power on beyond an explicitly saved ATX override.
static constexpr uint16_t kOtaPowerHandoffMagic = 0x4F54;  // "OT"
static constexpr uint8_t kOtaPowerHandoffVersion = 2;

struct OtaPowerHandoffRecord {
  uint8_t psonMask = 0;
  bool policyAutomatic = true;
  bool atxTrackAutomatic = true;
  bool atxRequestAsserted = false;
};

struct OtaPowerHandoffDecision {
  bool accepted = false;
  uint8_t psonMask = 0;
  bool atxOverride = false;
  bool atxRequestAsserted = false;
};

inline uint32_t encodeOtaPowerHandoff(const OtaPowerHandoffRecord &record) {
  return (static_cast<uint32_t>(kOtaPowerHandoffMagic) << 16) |
         (static_cast<uint32_t>(kOtaPowerHandoffVersion) << 8) |
         (record.policyAutomatic ? (1U << 3) : 0U) |
         (record.atxTrackAutomatic ? (1U << 4) : 0U) |
         (record.atxRequestAsserted ? (1U << 5) : 0U) |
         (static_cast<uint32_t>(record.psonMask) & 0x07U);
}

inline bool decodeOtaPowerHandoff(uint32_t raw, OtaPowerHandoffRecord &record) {
  if ((raw >> 16) != kOtaPowerHandoffMagic) {
    return false;
  }
  if (((raw >> 8) & 0xFFU) != kOtaPowerHandoffVersion) {
    return false;
  }
  if ((raw & 0xC0U) != 0) {
    return false;
  }
  record.psonMask = static_cast<uint8_t>(raw & 0x07U);
  record.policyAutomatic = (raw & 0x08U) != 0;
  record.atxTrackAutomatic = (raw & 0x10U) != 0;
  record.atxRequestAsserted = (raw & 0x20U) != 0;
  return true;
}

inline OtaPowerHandoffDecision decideOtaPowerHandoff(bool valid, bool softwareReset,
                                                      const OtaPowerHandoffRecord &record,
                                                      bool rawAtxRequested) {
  OtaPowerHandoffDecision decision;
  if (!valid || !softwareReset) {
    return decision;
  }

  decision.accepted = true;
  if (!record.atxTrackAutomatic) {
    decision.atxOverride = true;
    decision.atxRequestAsserted = record.atxRequestAsserted;
  }

  if (!record.policyAutomatic) {
    // Manual PSON mode owns its active mask and ignores the ATX request.
    decision.psonMask = record.psonMask;
  } else if (!record.atxTrackAutomatic) {
    // Deliberate ATX override: preserve forced-on, and never force on after
    // a deliberate forced-off.
    decision.psonMask = record.atxRequestAsserted ? record.psonMask : 0;
  } else {
    // Normal automatic mode follows the live motherboard PS_ON# request.
    decision.psonMask = rawAtxRequested ? record.psonMask : 0;
  }
  return decision;
}
