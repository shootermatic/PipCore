#include <helpers/ui/DisplayDriver.h>
#include "FieldTerminalUI.h"
#include "PipPairing.h"
#include "PipMessageIndicator.h"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
ColorVal UIColor::window_bkg=0, UIColor::title_bkg=0, UIColor::title_txt=1, UIColor::primary_txt=1,
  UIColor::secondary_txt=1, UIColor::warning_txt=1, UIColor::popup_bkg=0, UIColor::popup_txt=1, UIColor::corp_blue=1;
struct Mock : DisplayDriver {
  int x=0,y=0,size=1; std::vector<std::string> texts;
  Mock():DisplayDriver(128,64){}
  void bounds(int a,int b,int w,int h) { assert(a>=0 && b>=0 && w>=0 && h>=0 && a+w<=128 && b+h<=64); }
  bool isOn() override{return true;} void turnOn() override{} void turnOff() override{} void clear() override{}
  void startFrame(ColorVal) override{} void setTextSize(int s) override{size=s;} void setColor(ColorVal) override{}
  void setCursor(int a,int b) override{x=a;y=b;}
  void print(const char* s) override{bounds(x,y,strlen(s)*6*size,8*size);texts.emplace_back(s);}
  void fillRect(int a,int b,int w,int h) override{bounds(a,b,w,h);}
  void drawRect(int a,int b,int w,int h) override{bounds(a,b,w,h);}
  void drawXbm(int a,int b,const uint8_t*,int w,int h) override{bounds(a,b,w,h);}
  uint16_t getTextWidth(const char* s) override{return strlen(s)*6*size;} void endFrame() override{}
  bool has(const std::string& s) {for(auto& t:texts) if(t==s)return true;return false;}
};
int main(){
  fieldui::Snapshot s; Mock d;
  for(int i=0;i<fieldui::COUNT;++i)fieldui::render(d,(fieldui::Page)i,s);
  assert(d.has("No recent adverts")); assert(d.has("No preview yet"));
  s.node="A very long node name 1234567890"; s.millivolts=4012; s.bluetooth=true; s.pin=123456;
  s.contacts=350; s.queued=256; s.advert[0]="A very long contact name that needs clipping"; s.advert[1]="Base";
  s.age[0]="5m";s.age[1]="99999h"; s.sender="(12) Channel with a very long name";
  s.message="Hello there!\nThis is a very long UTF-8 message: \xE2\x98\x83 and more characters to fill the remaining preview.";
  s.freq=917.375;s.bandwidth=62.5;s.sf=8;s.tx=22;
  for(int i=0;i<fieldui::COUNT;++i)fieldui::render(d,(fieldui::Page)i,s);
  assert(d.has("PWR 4.01V")); assert(d.has("CONTACTS: 350")); assert(d.has("BLE PIN: 123456")); assert(d.has("RF 917.375 MHz"));
  s.wifiEnabled=true;s.wifiConfigured=true;s.wifiConnected=true;s.ip="255.255.255.255";s.rssi=-110;
  fieldui::render(d,fieldui::NET,s);assert(d.has("IP 255.255.255.255"));assert(d.has("SIGNAL -110 dBm"));
  s.connected=true;fieldui::render(d,fieldui::STAT,s);assert(d.has("APP CONNECTED"));
  fieldui::frame(d,fieldui::MSG,"MSG // INCOMING 32");fieldui::messageLines(d,s.message,24,3);
  fieldui::line(d,36,43,90,"INITIALISING");fieldui::mascot(d);
  d.texts.clear();
  fieldui::pairing(d, 12345, false); assert(d.has("012345")); assert(d.has("PRG: SKIP"));
  d.texts.clear();
  fieldui::pairing(d, 999999, true); assert(d.has("PAIRED")); assert(!d.has("999999"));
  d.texts.clear();
  s.connected=true; s.bleConnected=false;
  fieldui::render(d,fieldui::SYS,s); assert(d.has("BLE PIN: 123456")); // Wi-Fi alone must not hide the PIN
  d.texts.clear();
  s.bleConnected=true;
  fieldui::render(d,fieldui::SYS,s); assert(d.has("BLE ON / LINK")); assert(!d.has("BLE PIN: 123456"));
  using P=pippair::Flow;
  P pairing; pairing.begin(true,true,false,false,100);
  assert(pairing.phase==P::Waiting); assert(pairing.keepAwake(100));
  pairing.update(true,false,100+P::VisibleMs);
  assert(pairing.phase==P::Waiting && !pairing.keepAwake(100+P::VisibleMs));
  pairing.update(true,true,100+P::VisibleMs+1);
  assert(pairing.phase==P::Success && pairing.keepAwake(100+P::VisibleMs+1));
  pairing.update(true,false,100+P::VisibleMs+1+P::SuccessMs);
  assert(pairing.phase==P::Normal);
  pairing.update(true,false,999999); assert(pairing.phase==P::Normal);
  pairing.begin(true,true,true,false,0); assert(pairing.phase==P::Normal); // previously bonded
  pairing.begin(true,true,false,false,0); pairing.skip(); assert(pairing.phase==P::Normal);
  pairing.begin(true,true,false,false,0); assert(pairing.phase==P::Waiting); // skip not persistent
  pairing.update(false,false,10); assert(pairing.phase==P::Normal);
  pairing.begin(false,true,false,false,0); assert(pairing.phase==P::Normal);
  pairing.begin(true,false,false,false,0); assert(pairing.phase==P::Normal);
  pairing.begin(true,true,false,false,UINT32_MAX-50); assert(pairing.keepAwake(20));
  pipnotify::Pulse pulse;
  pulse.received(1000);
  assert(pulse.on(1000,true)); assert(pulse.on(1099,true)); assert(!pulse.on(1100,true));
  assert(pulse.on(1200,true)); assert(pulse.on(1299,true)); assert(!pulse.on(1300,true));
  assert(!pulse.on(3999,true)); assert(pulse.on(4000,true));
  assert(!pulse.on(4000,false)); // clearing local unread also clears notification
  pulse.received(4500); assert(pulse.on(4500,true)); // restart on new arrival
  pulse.received(UINT32_MAX-50); assert(pulse.on(20,true)); // millis rollover
  assert(pipnotify::ledLevel(true,false)); assert(pipnotify::ledLevel(true,true));
  assert(pipnotify::ledLevel(false,true)); assert(!pipnotify::ledLevel(false,false));
  std::cout<<"PASS: all five screens, live-value formatting, empty states, long text, UTF-8, incoming preview, startup and pairing screens fit within 128x64; pairing state and unread LED timing tests passed.\n";
}
