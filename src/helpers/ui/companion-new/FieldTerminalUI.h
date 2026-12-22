#pragma once
// Original monochrome field-terminal renderer, for the 128x64 SSD1306.
#include <helpers/ui/DisplayDriver.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

namespace fieldui {
enum Page : uint8_t { STAT, MESH, MSG, NET, SYS, COUNT };
struct Snapshot {
  const char* node = "";
  uint16_t millivolts = 0;
  bool externalPower = false, bluetooth = false, connected = false, bleConnected = false;
  uint32_t pin = 0;
  int contacts = 0, queued = 0;
  const char* advert[2] = {"", ""};
  const char* age[2] = {"", ""};
  const char* sender = "";
  const char* message = "";
  float freq = 0, bandwidth = 0;
  int sf = 0, tx = 0;
  bool wifiEnabled = false, wifiConfigured = false, wifiConnected = false;
  const char* ip = "";
  int rssi = 0;
};
inline void line(DisplayDriver& d, int x, int y, int w, const char* src) {
  // SSD1306's built-in 6x8 font. Strip controls and collapse UTF-8 glyphs.
  char buf[22]; size_t n = 0; const size_t cap = (size_t)(w / 6);
  while (*src && n < cap && n < sizeof(buf)-1) {
    unsigned char c = (unsigned char)*src++;
    if (c >= 0x80) {
      buf[n++] = '?';
      while (((unsigned char)*src & 0xC0) == 0x80) ++src;
    } else buf[n++] = (c < 32 || c == 127) ? ' ' : (char)c;
  }
  if (*src && n) buf[n-1] = '~';
  buf[n] = 0;
  d.setCursor(x, y); d.print(buf);
}
inline void rule(DisplayDriver& d, int y) { d.fillRect(0, y, 128, 1); }
inline void frame(DisplayDriver& d, Page page, const char* heading) {
  d.setTextSize(1); d.setColor(UIColor::primary_txt);
  line(d, 2, 1, 124, heading); rule(d, 10); rule(d, 53);
  static const char* tabs[] = {"STAT", "MESH", "MSG", "NET", "SYS"};
  for (int i = 0; i < COUNT; ++i) {
    const int x = i * 128 / COUNT;
    const int w = (i+1)*128/COUNT - x;
    if (i == page) { d.fillRect(x, 55, w, 9); d.setColor(UIColor::window_bkg); }
    int tx = x + (w - (int)strlen(tabs[i])*6)/2;
    d.setCursor(tx, 56); d.print(tabs[i]); d.setColor(UIColor::primary_txt);
  }
}
inline void pairing(DisplayDriver& d, uint32_t pin, bool success) {
  d.setTextSize(1); d.setColor(UIColor::primary_txt);
  line(d,2,1,124,"PIPCORE / SETUP"); rule(d,10); rule(d,53);
  if (success) {
    d.setTextSize(2); d.setCursor(28,20); d.print("PAIRED");
    d.setTextSize(1);
    line(d,16,42,112,"Pairing complete");
    line(d,28,56,100,"Opening STAT");
  } else {
    line(d,13,13,112,"BLUETOOTH PAIRING");
    char code[7]; snprintf(code,sizeof(code),"%06lu",(unsigned long)(pin % 1000000));
    d.setTextSize(2); d.setCursor(28,23); d.print(code); d.setTextSize(1);
    line(d,13,43,112,"Open MeshCore app");
    line(d,37,56,90,"PRG: SKIP");
  }
}
inline void mascot(DisplayDriver& d) {
  // Pip: original 28x38 monochrome human portrait (MSB = left pixel).
  static constexpr uint32_t pip[38] = {
    0x000FC00u, // ............######..........
    0x007FF80u, // .........############.......
    0x01FFFE0u, // .......################.....
    0x03FFFF0u, // ......##################....
    0x07FFFF8u, // .....####################...
    0x07FFFF8u, // .....####################...
    0x0FF3FF8u, // ....########..###########...
    0x0F8FFF8u, // ....#####...#############...
    0x0E3FFF8u, // ....###...###############...
    0x08FFFF8u, // ....#...#################...
    0x09FFF98u, // ....#..##############..##...
    0x0EFFF38u, // ....###.############..###...
    0x1FFFFF8u, // ...######################...
    0x3FFFFFCu, // ..########################..
    0x3F1FC7Cu, // ..######...#######...#####..
    0x3F1FC7Cu, // ..######...#######...#####..
    0x1FFFFFCu, // ...#######################..
    0x0FF9FF8u, // ....#########..##########...
    0x0FF9FF8u, // ....#########..##########...
    0x07FFFF0u, // .....###################....
    0x077FFD0u, // .....###.#############.#....
    0x03BFF60u, // ......###.##########.##.....
    0x01C00C0u, // .......###..........##......
    0x00FFF00u, // ........############........
    0x007FE00u, // .........##########.........
    0x003FC00u, // ..........########..........
    0x003FC00u, // ..........########..........
    0x01F0F80u, // .......#####....#####.......
    0x078F1E0u, // .....####...####...####.....
    0x1C70E38u, // ...###...###....###...###...
    0x301980Cu, // ..##.......##..##.......##..
    0x6006006u, // .##..........##..........##.
    0x6006006u, // .##..........##..........##.
    0xC7C6003u, // ##...#####...##...........##
    0xC7C6003u, // ##...#####...##...........##
    0xC006003u, // ##...........##...........##
    0xC006003u, // ##...........##...........##
    0xFFFFFFFu, // ############################
  };
  d.setColor(UIColor::primary_txt);
  for (int y = 0; y < 38; ++y) {
    for (int x = 0; x < 28;) {
      if (!(pip[y] & (1u << (27-x)))) { ++x; continue; }
      const int start = x;
      do { ++x; } while (x < 28 && (pip[y] & (1u << (27-x))));
      d.fillRect(4 + start, 13 + y, x - start, 1);
    }
  }
}
inline void messageLines(DisplayDriver& d, const char* s, int y, int rows) {
  // 21 ASCII cells per row; screen previews are intentionally bounded.
  for (int row = 0; row < rows && *s; ++row) {
    char buf[22]; size_t n = 0;
    while (*s && n < 21) {
      unsigned char c = (unsigned char)*s++;
      if (c >= 0x80) { buf[n++] = '?'; while (((unsigned char)*s & 0xC0) == 0x80) ++s; }
      else if (c == '\n' || c == '\r') { if(c=='\r' && *s=='\n') ++s; break; }
      else buf[n++] = (c < 32 || c == 127) ? ' ' : (char)c;
    }
    if (row == rows-1 && *s && n) buf[n-1] = '~';
    buf[n] = 0; d.setCursor(1, y + row*9); d.print(buf);
  }
}
inline void render(DisplayDriver& d, Page p, const Snapshot& s) {
  char buf[48];
  switch (p) {
    case STAT:
      frame(d,p,"PIPCORE / TERMINAL"); mascot(d);
      line(d,35,13,92,s.node);
      if (s.millivolts) snprintf(buf,sizeof(buf),"%s %u.%02uV",s.externalPower?"USB":"PWR",(unsigned)s.millivolts/1000,(unsigned)(s.millivolts%1000)/10);
      else snprintf(buf,sizeof(buf),"PWR --");
      line(d,35,23,92,buf);
      line(d,35,33,92,s.connected?"APP CONNECTED":(s.bluetooth?"BLE READY":"BLE OFF"));
      snprintf(buf,sizeof(buf),"QUEUE %d",s.queued); line(d,35,43,92,buf); break;
    case MESH:
      frame(d,p,"MESH // RECENT ADV");
      snprintf(buf,sizeof(buf),"CONTACTS: %d",s.contacts); line(d,2,13,124,buf);
      if (!s.advert[0][0]) { line(d,2,27,124,"No recent adverts"); break; }
      for (int i=0;i<2;++i) if (s.advert[i][0]) {
        line(d,2,27+i*12,88,s.advert[i]); line(d,92,27+i*12,36,s.age[i]);
      } break;
    case MSG:
      frame(d,p,"MSG // LAST RECEIVED");
      if (!s.sender[0]) { line(d,2,16,124,"No preview yet"); line(d,2,28,124,"Use MeshCore app"); }
      else { line(d,2,13,124,s.sender); messageLines(d,s.message,23,2); }
      line(d,2,43,124,"Hold: quick send"); break;
    case NET:
      frame(d,p,"NET // WIFI");
      line(d,2,13,124,s.wifiConnected?"WIFI CONNECTED":(!s.wifiEnabled?"WIFI DISABLED":(!s.wifiConfigured?"NOT CONFIGURED":"WIFI DISCONNECTED")));
      if (s.wifiConnected) {
        snprintf(buf,sizeof(buf),"IP %s",s.ip); line(d,2,23,124,buf);
        snprintf(buf,sizeof(buf),"SIGNAL %d dBm",s.rssi); line(d,2,33,124,buf);
      } else line(d,2,28,124,"Set via MeshCore app");
      line(d,2,43,124,"LoRa independent"); break;
    case SYS:
      frame(d,p,"SYS // RADIO");
      snprintf(buf,sizeof(buf),"RF %.3f MHz",s.freq); line(d,2,13,124,buf);
      snprintf(buf,sizeof(buf),"BW %.2f SF%d TX%d",s.bandwidth,s.sf,s.tx); line(d,2,23,124,buf);
      if (!s.bleConnected && s.bluetooth && s.pin) snprintf(buf,sizeof(buf),"BLE PIN: %06lu",(unsigned long)s.pin);
      else snprintf(buf,sizeof(buf),"BLE %s / %s",s.bluetooth?"ON":"OFF",s.bleConnected?"LINK":"IDLE");
      line(d,2,33,124,buf); line(d,2,43,124,"Hold PRG: stock UI"); break;
    default: break;
  }
}
}
