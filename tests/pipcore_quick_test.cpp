#include "PipQuickSend.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main() {
  using namespace pipquick;
  Flow f;
  assert(f.phase==Flow::Idle); f.open(false); assert(f.phase==Flow::Channels);
  f.open(true); assert(f.phase==Flow::Menu && f.selection==0);
  assert(!f.confirm(1));
  const char* expected[]={"Roger that","Negative","All OK","On my way","I'm safe","Need pickup","Help!"};
  for(int i=0;i<MessageCount;++i) assert(strcmp(message(i),expected[i])==0);
  f.menuMove(-1); assert(f.selection==Back); f.menuMove(1); assert(f.selection==0);
  f.arm(100); assert(f.phase==Flow::Confirm); assert(f.confirm(200)); assert(f.phase==Flow::Menu);
  f.queued(200); assert(!f.canSend(5199)); assert(f.canSend(5200));
  f.selection=MessageCount-1; f.arm(6000); assert(!f.confirm(6100)); assert(f.phase==Flow::HelpConfirm); assert(f.confirm(6200));
  f.arm(10000); assert(!f.confirm(22000)); assert(f.phase==Flow::Menu);
  f.arm(0xfffffffaU); assert(!f.expired(3)); assert(f.expired(12000));
  f.cancel(); assert(f.phase==Flow::Idle && !f.confirm(123));
  uint8_t key[32]={1}; uint8_t zero[32]={};
  uint8_t pub[32]={0x8b,0x33,0x87,0xe9,0xc5,0xcd,0xea,0x6a,0xc9,0xe5,0xed,0xba,0xa1,0x15,0xcd,0x72};
  assert(eligible(1,"Family",key,32)); assert(!eligible(0,"Family",key,32));
  assert(!eligible(1,"Public",key,32)); assert(!eligible(1,"#public",key,32));
  assert(!eligible(1,"",key,32)); assert(!eligible(1,"Family",zero,32)); assert(!eligible(1,"Renamed",pub,32));
  std::cout << "PASS: 7 messages, no public or empty channels, confirm/help confirm/timeout/cooldown/wraparound and cancel.\n";
}
