#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace pipquick {
static constexpr int MessageCount = 7;
static constexpr int ChangeChannel = MessageCount;
static constexpr int Back = MessageCount + 1;
static constexpr int MenuCount = MessageCount + 2;
static constexpr uint32_t ConfirmMs = 12000;
static constexpr uint32_t CooldownMs = 5000;
inline const char* message(int index) {
  static const char* const messages[MessageCount] = {
    "Roger that", "Negative", "All OK", "On my way", "I'm safe", "Need pickup", "Help!"
  };
  return index >= 0 && index < MessageCount ? messages[index] : "";
}
// Reject open, uninitialised and externally known public channels even when renamed.
// The firmware also rejects a key derived from its visible hashtag/name.
inline bool eligible(int slot, const char* name, const uint8_t* key, size_t len) {
  static constexpr uint8_t publicKey[16] = {0x8b,0x33,0x87,0xe9,0xc5,0xcd,0xea,0x6a,0xc9,0xe5,0xed,0xba,0xa1,0x15,0xcd,0x72};
  if (slot <= 0 || !name || !name[0] || name[0] == '#' || !key || len < 16 || strcmp(name,"Public")==0) return false;
  bool nonzero = false;
  for (size_t i=0;i<16;++i) nonzero |= key[i]!=0;
  return nonzero && memcmp(key,publicKey,16)!=0;
}
struct Flow {
  enum Phase : uint8_t { Idle, Menu, Channels, Confirm, HelpConfirm };
  Phase phase = Idle;
  int selection = 0;
  uint32_t started = 0;
  bool sentBefore = false;
  uint32_t lastSent = 0;
  void open(bool bound) { selection=0; phase=bound?Menu:Channels; }
  void cancel() { phase=Idle; }
  void menuMove(int delta) { selection=(selection+delta+MenuCount)%MenuCount; }
  void arm(uint32_t now) { if (selection>=0 && selection<MessageCount) { started=now; phase=Confirm; } }
  bool expired(uint32_t now) const { return (phase==Confirm || phase==HelpConfirm) && uint32_t(now-started)>=ConfirmMs; }
  bool confirm(uint32_t now) {
    if (expired(now)) { phase=Menu; return false; }
    if (phase==Confirm && selection==MessageCount-1) { phase=HelpConfirm; started=now; return false; }
    if (phase==Confirm || phase==HelpConfirm) { phase=Menu; return true; }
    return false;
  }
  bool canSend(uint32_t now) const { return !sentBefore || uint32_t(now-lastSent)>=CooldownMs; }
  void queued(uint32_t now) { sentBefore=true; lastSent=now; }
};
}
