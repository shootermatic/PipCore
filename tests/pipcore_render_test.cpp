#include <helpers/ui/DisplayDriver.h>
#include "FieldTerminalUI.h"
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
  std::cout<<"PASS: all five screens, live-value formatting, empty states, long text, UTF-8, incoming preview and startup elements fit within 128x64.\n";
}
