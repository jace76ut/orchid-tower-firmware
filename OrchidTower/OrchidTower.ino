/*
  OrchidTower  -  smart orchid tower controller  (ESP32-S3, Lonely Binary N16R8)
  ---------------------------------------------------------------------------
  * Joins your home Wi-Fi (set it on the Setup tab) -> open  http://orchid-XXXX.local  (shown on Setup)
  * Always keeps its own network too:  OrchidTower-XXXX / orchid1234  -> http://192.168.4.1
  * Watering programs (like a sprinkler controller): days of the week OR every N days,
    up to 4 start times, run length in seconds.
  * Light schedule: one master schedule for all light rings - on/off times, days, brightness, instant or dawn/dusk fade.
  * Water-remaining estimate: pump run time x flow x "kept" % + daily evaporation.
  * Fertilizer reminders with a periodic flush / fresh-water reminder.
  * One-tap updates: every push to github.com/jace76ut/orchid-tower-firmware is built by GitHub and published
    as a release; Setup -> Firmware -> "Check for updates" / "Update now" downloads and installs it.
  * Manual wireless update: Setup tab -> upload a .bin from Sketch > Export Compiled Binary,
    or Arduino IDE network port "orchid-XXXX" (password orchid1234) when the PC is on the same Wi-Fi.
  * Several towers: they find each other on home Wi-Fi; each tower can keep its own rain / light
    schedule or follow another tower's (copied every 5 min, kept if that tower goes offline).
  Wiring (controller box v3.x):
    GPIO 4  -> pump switch PWM      GPIO 5 -> light switch PWM      GPIO 48 -> on-board RGB LED
  Settings are kept in flash, so they survive power cuts.  Tools settings in Arduino IDE:
    Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI PSRAM
*/
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include <WiFiClientSecure.h>
#include <HTTPUpdate.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "page.h"

// Version: set automatically by the GitHub build (YYYY.MM.DD.N); "dev" for builds made in Arduino IDE.
#define FW_STR2(x) #x
#define FW_STR(x) FW_STR2(x)
#ifdef FW_VERSION_NUM
const char* FW_VERSION = FW_STR(FW_VERSION_NUM);
#else
const char* FW_VERSION = "dev";
#endif
const char* FW_REPO = "jace76ut/orchid-tower-firmware";     // where finished builds are published (GitHub Releases)
// ------------------------------------------------------------------ pins & limits
const int PUMP_PIN = 4, LIGHT_PIN = 5, RGB_PIN = 48;
const int LIGHT_FREQ = 1000, LIGHT_BITS = 10;          // 1 kHz, 0..1023 for smooth fades
const uint16_t PUMP_MAX_S = 300;                       // no single run longer than 5 min
String apSsid;                                         // "OrchidTower-XXXX" (last 4 of this board's MAC)
String apPass = "orchid1234";                          // tower network + Arduino IDE upload password (changeable on Setup)

// ------------------------------------------------------------------ settings
const uint16_t CFG_VER = 4;          // bumped: clears the old sample schedules on boards that saved them
const uint16_t NO_START = 0xFFFF;
struct WaterProg { uint8_t en, mode, days, interval; uint16_t starts[4]; uint16_t dur; int32_t anchor; char name[20]; };
struct LightProg { uint8_t en, days, level, ramp; uint16_t on, off; char name[20]; };
struct Config {
  uint16_t ver;
  WaterProg w[3];
  LightProg l[2];
  uint32_t tankMl, flowMlMin;
  uint16_t evapMlDay;
  uint8_t keptPct, lowPct;
  uint8_t fertEn, fertDays, flushEvery;
  char tz[48];
};
struct TankState { float ml; uint32_t lastFed, lastRefill; uint16_t fedCount; };

Config cfg;
TankState tank;
Preferences prefs;
WebServer server(80);

// ------------------------------------------------------------------ runtime state
bool pumpOn = false; uint32_t pumpStartMs = 0, pumpDurMs = 0; String pumpWhy;
// ---- variable pump speed (PWM on GPIO 4). Settings live in their own flash keys so older settings are kept.
const int PUMP_FREQ = 1000, PUMP_BITS = 10;
uint8_t pumpPct = 100;          // power used by schedules and hand watering (Care tab)
uint8_t pumpRunPct = 100;       // power of the current run (test runs can differ)
uint16_t towerH10 = 0;          // height from the pump to the top of the cap, tenths of an inch (0 = not set)
struct CalPt { uint8_t p; uint16_t h10; };          // measured: at p % the water rose h10/10 inches
CalPt cal[11]; uint8_t calN = 0;
bool softStarting = false;
bool manualMode = false; uint8_t manualLevel = 100;      // Manual: lights stay at this level until switched back to Schedule (kept through restarts)
int previewLevel = -1; uint32_t previewUntilMs = 0;       // shown while editing the schedule, ends on save / stop / leaving the tab
float lightNow = 0;                                       // % actually output
float lightDutyPct = 0;                                   // PWM duty sent to the light switch (after the brightness curve)
int32_t lastMinuteKey = -1;
uint32_t lastEvapMs = 0, lastSaveMs = 0, lastLedMs = 0;
bool staOK = false;
// ---- firmware updates
String fwLatest = "", fwUrl = "", fwMsg = "", fwPendingUrl = "";
uint32_t fwLastCheckMs = 0; bool fwBusy = false;
String staMsg = "No home network saved yet";
String wifiReason(int st, const String& ssid) {
  if (st == WL_NO_SSID_AVAIL) return "Can't see \"" + ssid + "\" - check the name (capitals matter) and that it's a 2.4 GHz network";
  if (st == WL_CONNECT_FAILED) return "\"" + ssid + "\" refused the connection - most likely a wrong password";
  return "Couldn't join \"" + ssid + "\" - check the password, and that it's 2.4 GHz, not 5 GHz";
}

// ---- multi-tower
String towerName, hostId;                                  // hostId e.g. "orchid-a1b2" -> http://orchid-a1b2.local
String followW, followL;                                   // hostId of the tower whose rain / light schedule we copy ("" = own)
struct Peer { String name, host, ip; };
Peer peers[10]; int peerN = 0;
uint32_t lastScanMs = 0, lastSyncMs = 0; String syncStatus = "";

struct LogE { uint32_t t; char m[48]; };
LogE logBuf[24]; int logN = 0, logHead = 0;
void addLog(const String& m) {
  logBuf[logHead].t = time(nullptr);
  strncpy(logBuf[logHead].m, m.c_str(), 47); logBuf[logHead].m[47] = 0;
  logHead = (logHead + 1) % 24; if (logN < 24) logN++;
  Serial.println(m);
}

// ------------------------------------------------------------------ helpers
bool timeValid() { return time(nullptr) > 1700000000; }
static int32_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2; const int era = (y >= 0 ? y : y - 399) / 400; const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
int32_t dayNum(const tm& t) { return daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday); }
tm localNow() { time_t n = time(nullptr); tm t; localtime_r(&n, &t); return t; }
tm dayStart(int offset) {                       // local midnight, today + offset days
  tm t = localNow(); t.tm_mday += offset; t.tm_hour = 0; t.tm_min = 0; t.tm_sec = 0; t.tm_isdst = -1; mktime(&t); return t;
}
time_t atMinute(tm day, int minute) { day.tm_hour = 0; day.tm_min = minute; day.tm_sec = 0; day.tm_isdst = -1; return mktime(&day); }
bool waterDay(const WaterProg& p, const tm& d) {
  if (p.mode == 0) return p.days & (1 << d.tm_wday);
  int32_t dn = dayNum(d); int iv = p.interval ? p.interval : 1;
  return dn >= p.anchor && ((dn - p.anchor) % iv) == 0;
}
void cleanName(char* dst, const String& src, const char* def) {
  String s; for (unsigned i = 0; i < src.length(); i++) { char c = src[i]; if (isalnum((unsigned char)c) || c == ' ' || c == '-') s += c; }
  s.trim(); if (!s.length()) s = def; strncpy(dst, s.c_str(), 19); dst[19] = 0;
}
int parseHM(const String& s) {                  // "HH:MM" -> minutes, or NO_START
  int c = s.indexOf(':'); if (c < 1) return NO_START;
  int h = s.substring(0, c).toInt(), m = s.substring(c + 1).toInt();
  if (h < 0 || h > 23 || m < 0 || m > 59) return NO_START; return h * 60 + m;
}
String hm(int m) { char b[6]; snprintf(b, 6, "%02d:%02d", m / 60, m % 60); return b; }
void setRGB(uint8_t r, uint8_t g, uint8_t b) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(RGB_PIN, r, g, b);
#else
  neopixelWrite(RGB_PIN, r, g, b);
#endif
}

// ------------------------------------------------------------------ settings storage
void defaults() {
  memset(&cfg, 0, sizeof(cfg)); cfg.ver = CFG_VER;
  for (int i = 0; i < 3; i++) { WaterProg& p = cfg.w[i]; for (int k = 0; k < 4; k++) p.starts[k] = NO_START; p.days = 0x7F; p.interval = 2; p.dur = 20; }
  // no schedules out of the box: every program starts switched off with no start times
  strcpy(cfg.w[0].name, "Rain 1"); strcpy(cfg.w[1].name, "Rain 2"); strcpy(cfg.w[2].name, "Rain 3");
  for (int i = 0; i < 2; i++) { LightProg& l = cfg.l[i]; l.en = 0; l.days = 0x7F; l.on = 7 * 60; l.off = 19 * 60; l.level = 80; l.ramp = 30; }
  strcpy(cfg.l[0].name, "Light 1"); strcpy(cfg.l[1].name, "Light 2");
  cfg.tankMl = 4000; cfg.flowMlMin = 1600; cfg.evapMlDay = 60; cfg.keptPct = 5; cfg.lowPct = 15;
  cfg.fertEn = 1; cfg.fertDays = 7; cfg.flushEvery = 4;
  strcpy(cfg.tz, "MST7MDT,M3.2.0,M11.1.0");
}
void saveCfg() { prefs.putBytes("cfg", &cfg, sizeof(cfg)); }
void saveTank() { prefs.putBytes("tank", &tank, sizeof(tank)); lastSaveMs = millis(); }
void loadAll() {
  if (prefs.getBytesLength("cfg") == sizeof(cfg)) { prefs.getBytes("cfg", &cfg, sizeof(cfg)); if (cfg.ver != CFG_VER) defaults(); }
  else defaults();
  if (prefs.getBytesLength("tank") == sizeof(tank)) prefs.getBytes("tank", &tank, sizeof(tank));
  else { tank.ml = cfg.tankMl; tank.lastFed = 0; tank.lastRefill = 0; tank.fedCount = 0; }
}

// ------------------------------------------------------------------ pump
void pumpDuty(uint8_t pct) {
  uint32_t d = (uint32_t)pct * ((1 << PUMP_BITS) - 1) / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PUMP_PIN, d);
#else
  ledcWrite(1, d);
#endif
}
void pumpStartP(uint16_t sec, const String& why, uint8_t pct) {   // pct 0 = the tower's pump power setting
  if (sec == 0) return; if (sec > PUMP_MAX_S) sec = PUMP_MAX_S;
  if (pumpOn) return;
  pumpRunPct = pct ? pct : pumpPct;
  pumpOn = true; pumpStartMs = millis(); pumpDurMs = sec * 1000UL; pumpWhy = why;
  softStarting = pumpRunPct < 100; pumpDuty(100);        // soft start: 1 s at full power to get the water moving, then settle
  addLog("Water: " + why + " (" + String(sec) + " s at " + String(pumpRunPct) + "%)");
}
void pumpStop(bool early) {
  if (!pumpOn) return;
  float ran = (millis() - pumpStartMs) / 1000.0f;
  pumpDuty(0); pumpOn = false; softStarting = false;
  tank.ml -= cfg.flowMlMin * pumpRunPct / 100.0f * ran / 60.0f * cfg.keptPct / 100.0f; if (tank.ml < 0) tank.ml = 0;
  saveTank(); if (early) addLog("Water stopped after " + String((int)ran) + " s");
}
void setManual(bool m, int lvl) {
  bool was = manualMode; manualMode = m; if (lvl >= 0) manualLevel = constrain(lvl, 0, 100);
  if (prefs.getUChar("lman", 255) != (uint8_t)manualMode) prefs.putUChar("lman", manualMode);
  if (prefs.getUChar("llvl", 255) != manualLevel) prefs.putUChar("llvl", manualLevel);
  if (was != manualMode) addLog(manualMode ? "Lights on manual" : "Lights following the schedule");
}
void loadPumpCfg() {
  manualMode = prefs.getUChar("lman", 0) == 1; manualLevel = prefs.getUChar("llvl", 100); if (manualLevel > 100) manualLevel = 100;
  pumpPct = 100;   // speed control removed: this brushless pump ignores PWM, so always run full power
  towerH10 = prefs.getUShort("towerH10", 0);
  calN = 0; if (prefs.getBytesLength("cal") == sizeof(cal)) { prefs.getBytes("cal", cal, sizeof(cal)); calN = prefs.getUChar("calN", 0); if (calN > 11) calN = 0; }
}
void saveCal() { prefs.putBytes("cal", cal, sizeof(cal)); prefs.putUChar("calN", calN); }
void pumpStart(uint16_t sec, const String& why) { pumpStartP(sec, why, 0); }
float tankPct() { return cfg.tankMl ? 100.0f * tank.ml / cfg.tankMl : 0; }

// ------------------------------------------------------------------ lights
float progFactor(const LightProg& p, float m, const tm& today, const tm& yday) {
  int dur = ((int)p.off - (int)p.on + 1440) % 1440; if (dur == 0) dur = 1440;
  float best = 0;
  for (int k = 0; k < 2; k++) {
    const tm& d = k == 0 ? today : yday;
    if (!(p.days & (1 << d.tm_wday))) continue;
    float s = k == 0 ? m - p.on : m + 1440 - p.on;
    if (s < 0 || s >= dur) continue;
    float f = 1;
    if (p.ramp) { f = min(f, s / p.ramp); f = min(f, (dur - s) / p.ramp); }
    best = max(best, f);
  }
  return best * p.level;
}
float scheduledLight() {
  if (!timeValid()) return 0;
  time_t n = time(nullptr); tm t; localtime_r(&n, &t);
  tm y = dayStart(-1);
  float m = t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.0f, lv = 0;
  if (cfg.l[0].en) lv = progFactor(cfg.l[0], m, t, y);    // one master schedule drives every light ring
  return lv;
}
void outputLight(float pct) {
  lightNow = pct;
  float g = powf(constrain(pct, 0, 100) / 100.0f, 2.2f);          // perceptual curve: fades look even
  uint32_t duty = (uint32_t)(g * ((1 << LIGHT_BITS) - 1) + 0.5f);
  lightDutyPct = 100.0f * duty / ((1 << LIGHT_BITS) - 1);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LIGHT_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

// ------------------------------------------------------------------ schedule
void everyMinute() {
  tm t = localNow(); int32_t key = dayNum(t) * 1440 + t.tm_hour * 60 + t.tm_min;
  if (key == lastMinuteKey) return; lastMinuteKey = key;
  int m = t.tm_hour * 60 + t.tm_min;
  for (auto& p : cfg.w) {
    if (!p.en || !waterDay(p, t)) continue;
    for (int k = 0; k < 4; k++) if (p.starts[k] == m) {
      if (tankPct() < cfg.lowPct) addLog(String("Skipped ") + p.name + ": water low");
      else pumpStart(p.dur, p.name);
    }
  }
}
time_t nextWater(String& name, uint16_t& dur) {
  if (!timeValid()) return 0;
  time_t now = time(nullptr), best = 0;
  for (int off = 0; off < 15 && !best; off++) {
    tm d = dayStart(off);
    for (auto& p : cfg.w) {
      if (!p.en || !waterDay(p, d)) continue;
      for (int k = 0; k < 4; k++) if (p.starts[k] != NO_START) {
        time_t e = atMinute(d, p.starts[k]);
        if (e > now && (!best || e < best)) { best = e; name = p.name; dur = p.dur; }
      }
    }
  }
  return best;
}
float dailyUseMl() {
  float use = cfg.evapMlDay;
  for (auto& p : cfg.w) {
    if (!p.en) continue; int n = 0; for (int k = 0; k < 4; k++) if (p.starts[k] != NO_START) n++;
    float perDay = p.mode == 0 ? __builtin_popcount(p.days) / 7.0f : 1.0f / (p.interval ? p.interval : 1);
    use += n * perDay * p.dur / 60.0f * cfg.flowMlMin * pumpPct / 100.0f * cfg.keptPct / 100.0f;
  }
  return use;
}

// ------------------------------------------------------------------ JSON
String jstr(const char* s) { String o = "\""; for (const char* c = s; *c; c++) { if (*c == '"' || *c == '\\') o += '\\'; o += *c; } return o + "\""; }
String configJson() {
  String j = "{\"w\":[";
  for (int i = 0; i < 3; i++) {
    const WaterProg& p = cfg.w[i]; if (i) j += ",";
    j += "{\"en\":" + String(p.en) + ",\"mode\":" + p.mode + ",\"days\":" + p.days + ",\"iv\":" + p.interval + ",\"dur\":" + p.dur + ",\"name\":" + jstr(p.name) + ",\"st\":[";
    for (int k = 0; k < 4; k++) { if (k) j += ","; j += p.starts[k] == NO_START ? String("\"\"") : "\"" + hm(p.starts[k]) + "\""; }
    j += "]}";
  }
  j += "],\"l\":[";
  for (int i = 0; i < 2; i++) {
    const LightProg& p = cfg.l[i]; if (i) j += ",";
    j += "{\"en\":" + String(p.en) + ",\"days\":" + p.days + ",\"on\":\"" + hm(p.on) + "\",\"off\":\"" + hm(p.off) + "\",\"lvl\":" + p.level + ",\"ramp\":" + p.ramp + ",\"name\":" + jstr(p.name) + "}";
  }
  j += "],\"tank\":" + String(cfg.tankMl) + ",\"flow\":" + cfg.flowMlMin + ",\"evap\":" + cfg.evapMlDay + ",\"kept\":" + cfg.keptPct + ",\"low\":" + cfg.lowPct;
  j += ",\"fertEn\":" + String(cfg.fertEn) + ",\"fertDays\":" + cfg.fertDays + ",\"flush\":" + cfg.flushEvery + ",\"tz\":" + jstr(cfg.tz);
  j += ",\"ssid\":" + jstr(prefs.getString("ssid", "").c_str());
  j += ",\"passSaved\":" + String(prefs.getString("pass", "").length() ? 1 : 0);
  j += ",\"name\":" + jstr(towerName.c_str()) + ",\"host\":" + jstr(hostId.c_str()) + ",\"ap\":" + jstr(apSsid.c_str()) + ",\"staMsg\":" + jstr(staMsg.c_str());
  j += ",\"pumpPct\":" + String(pumpPct) + ",\"towerH\":" + String(towerH10 / 10.0f, 1) + ",\"cal\":[";
  for (int i = 0; i < calN; i++) { if (i) j += ","; j += "[" + String(cal[i].p) + "," + String(cal[i].h10 / 10.0f, 1) + "]"; }
  j += "]";
  j += ",\"fw\":" + jstr(FW_VERSION) + ",\"fwLatest\":" + jstr(fwLatest.c_str()) + ",\"fwMsg\":" + jstr(fwMsg.c_str());
  j += ",\"fwAvail\":" + String(fwLatest.length() && fwLatest != FW_VERSION ? 1 : 0) + ",\"fwBusy\":" + String(fwBusy || fwPendingUrl.length() ? 1 : 0);
  j += ",\"followW\":" + jstr(followW.c_str()) + ",\"followL\":" + jstr(followL.c_str()) + ",\"sync\":" + jstr(syncStatus.c_str()) + "}";
  return j;
}
String stateJson() {
  time_t now = time(nullptr); bool tv = timeValid();
  String j = "{\"name\":" + jstr(towerName.c_str()) + ",\"host\":" + jstr(hostId.c_str()) + ",\"tv\":" + String(tv ? 1 : 0) + ",\"now\":" + String((uint32_t)now);
  if (tv) { tm t = localNow(); char b[40]; strftime(b, 40, "%a %b %d  %H:%M", &t); j += ",\"clock\":\"" + String(b) + "\""; }
  uint32_t ranMs = (uint32_t)(millis() - pumpStartMs);
  uint32_t left = pumpOn ? (pumpDurMs - (ranMs < pumpDurMs ? ranMs : pumpDurMs)) / 1000 + 1 : 0;
  j += ",\"pumpPctNow\":" + String(pumpOn ? (softStarting ? 100 : pumpRunPct) : 0) + ",\"pump\":" + String(pumpOn ? 1 : 0) + ",\"left\":" + left + ",\"why\":" + jstr(pumpWhy.c_str());
  j += ",\"light\":" + String(lightNow, 1) + ",\"sched\":" + String(scheduledLight(), 1) + ",\"manual\":" + String(manualMode ? 1 : 0) + ",\"man\":" + manualLevel + ",\"prev\":" + previewLevel + ",\"duty\":" + String(lightDutyPct, 1);
  float use = dailyUseMl();
  j += ",\"ml\":" + String((int)tank.ml) + ",\"pct\":" + String(tankPct(), 1) + ",\"daysLeft\":" + String(use > 0 ? tank.ml / use : 999, 1) + ",\"use\":" + String((int)use);
  String nn; uint16_t nd = 0; time_t nw = nextWater(nn, nd);
  j += ",\"next\":" + String((uint32_t)nw) + ",\"nextName\":" + jstr(nn.c_str()) + ",\"nextDur\":" + nd;
  long fertIn = 0; bool flushNext = cfg.flushEvery && (tank.fedCount % cfg.flushEvery) == (uint16_t)(cfg.flushEvery - 1);
  if (cfg.fertEn) fertIn = tank.lastFed ? ((long)tank.lastFed + (long)cfg.fertDays * 86400L - (long)now) : 0;
  j += ",\"fertIn\":" + String(fertIn) + ",\"flushNext\":" + String(flushNext ? 1 : 0) + ",\"lastFed\":" + tank.lastFed + ",\"lastRefill\":" + tank.lastRefill;
  j += ",\"fwAvail\":" + String(fwLatest.length() && fwLatest != FW_VERSION ? 1 : 0) + ",\"fwLatest\":" + jstr(fwLatest.c_str()) + ",\"fwBusy\":" + String(fwBusy || fwPendingUrl.length() ? 1 : 0) + ",\"fwMsg\":" + jstr(fwMsg.c_str());
  j += ",\"sta\":" + String(staOK ? 1 : 0) + ",\"ip\":\"" + (staOK ? WiFi.localIP().toString() : String("")) + "\"";
  j += ",\"log\":[";
  for (int i = 0; i < logN; i++) {
    int idx = (logHead - 1 - i + 24) % 24; if (i) j += ",";
    j += "[" + String(logBuf[idx].t) + "," + jstr(logBuf[idx].m) + "]";
  }
  return j + "]}";
}

// ------------------------------------------------------------------ web handlers
void sendJ(const String& s) { server.sendHeader("Access-Control-Allow-Origin", "*"); server.send(200, "application/json", s); }
void sendState() { sendJ(stateJson()); }
void handleSave() {
  tm today = localNow(); int32_t dn = timeValid() ? dayNum(today) : 0;
  for (int i = 0; i < 3; i++) {
    String p = "w" + String(i); if (!server.hasArg(p + "en") || followW.length()) continue;
    WaterProg& w = cfg.w[i];
    uint8_t oldMode = w.mode, oldIv = w.interval;
    w.en = server.arg(p + "en") == "1"; w.mode = server.arg(p + "mode").toInt() ? 1 : 0;
    w.days = server.arg(p + "days").toInt() & 0x7F; w.interval = constrain(server.arg(p + "iv").toInt(), 1, 30);
    w.dur = constrain(server.arg(p + "dur").toInt(), 1, PUMP_MAX_S);
    for (int k = 0; k < 4; k++) w.starts[k] = parseHM(server.arg(p + "s" + k));
    cleanName(w.name, server.arg(p + "name"), "Program");
    if (w.mode == 1 && (oldMode != 1 || oldIv != w.interval || w.anchor == 0)) w.anchor = dn;   // "every N days" counts from today
  }
  bool lightSaved = false;
  for (int i = 0; i < 1; i++) {
    String p = "l" + String(i); if (!server.hasArg(p + "en") || followL.length()) continue;
    lightSaved = true;
    LightProg& l = cfg.l[i];
    l.en = server.arg(p + "en") == "1"; l.days = server.arg(p + "days").toInt() & 0x7F;
    int on = parseHM(server.arg(p + "on")), off = parseHM(server.arg(p + "off"));
    if (on != NO_START) l.on = on; if (off != NO_START) l.off = off;
    l.level = constrain(server.arg(p + "lvl").toInt(), 0, 100); l.ramp = constrain(server.arg(p + "ramp").toInt(), 0, 120);
    cleanName(l.name, server.arg(p + "name"), "Lights");
  }
  cfg.l[1].en = 0;                                       // single master schedule
  if (lightSaved) { previewLevel = -1; setManual(false, -1); }      // saving the schedule ends the preview; the lights follow it now
  if (server.hasArg("tank")) {
    cfg.tankMl = constrain(server.arg("tank").toInt(), 100, 100000); cfg.flowMlMin = constrain(server.arg("flow").toInt(), 50, 20000);
    cfg.evapMlDay = constrain(server.arg("evap").toInt(), 0, 5000); cfg.keptPct = constrain(server.arg("kept").toInt(), 0, 100);
    cfg.lowPct = constrain(server.arg("low").toInt(), 0, 90);
    if (tank.ml > cfg.tankMl) tank.ml = cfg.tankMl;
  }
  if (server.hasArg("fertDays")) {
    cfg.fertEn = server.arg("fertEn") == "1"; cfg.fertDays = constrain(server.arg("fertDays").toInt(), 1, 60);
    cfg.flushEvery = constrain(server.arg("flush").toInt(), 0, 12);
  }
  if (server.hasArg("tz") && server.arg("tz").length() > 2 && server.arg("tz").length() < 47) {
    strcpy(cfg.tz, server.arg("tz").c_str()); setenv("TZ", cfg.tz, 1); tzset();
  }
  saveCfg(); saveTank(); lastMinuteKey = -1; addLog("Settings saved");
  sendJ(configJson());
}

// ------------------------------------------------------------------ multi-tower
String schedText() {                       // compact schedule export another tower can copy
  String t;
  for (int i = 0; i < 3; i++) { const WaterProg& p = cfg.w[i]; char b[96];
    snprintf(b, sizeof b, "W %d %d %d %d %d %d %ld %u %u %u %u|%s\n", i, p.en, p.mode, p.days, p.interval, p.dur, (long)p.anchor,
             p.starts[0], p.starts[1], p.starts[2], p.starts[3], p.name); t += b; }
  for (int i = 0; i < 2; i++) { const LightProg& p = cfg.l[i]; char b[80];
    snprintf(b, sizeof b, "L %d %d %d %u %u %d %d|%s\n", i, p.en, p.days, p.on, p.off, p.level, p.ramp, p.name); t += b; }
  return t;
}
String peerIp(const String& host) { for (int i = 0; i < peerN; i++) if (peers[i].host == host) return peers[i].ip; return ""; }
String peerName(const String& host) { for (int i = 0; i < peerN; i++) if (peers[i].host == host) return peers[i].name; return host; }
void scanPeers() {
  lastScanMs = millis(); if (!staOK) return;
  int n = MDNS.queryService("orchid", "tcp"); int k = 0;
  for (int i = 0; i < n && k < 10; i++) {
    String h = MDNS.hostname(i); if (h.endsWith(".local")) h = h.substring(0, h.length() - 6);
    if (h == hostId) continue;
    peers[k].host = h; peers[k].ip = MDNS.address(i).toString(); peers[k].name = MDNS.txt(i, "name"); if (!peers[k].name.length()) peers[k].name = h; k++;
  }
  peerN = k;
}
void syncFollow() {
  lastSyncMs = millis();
  if (!followW.length() && !followL.length()) { syncStatus = ""; return; }
  bool changed = false; String st;
  const String* who[2] = { &followW, &followL };
  for (int part = 0; part < 2; part++) {
    const String& h = *who[part]; if (!h.length()) continue;
    String ip = peerIp(h);
    if (!ip.length()) { if (st.length()) st += "; "; st += peerName(h) + " not found - keeping last copy"; continue; }
    HTTPClient http; http.setTimeout(3000);
    if (!http.begin("http://" + ip + "/api/sched") || http.GET() != 200) { http.end(); if (st.length()) st += "; "; st += peerName(h) + " offline - keeping last copy"; continue; }
    String body = http.getString(); http.end();
    int pos = 0;
    while (pos < (int)body.length()) {
      int nl = body.indexOf('\n', pos); if (nl < 0) nl = body.length();
      String line = body.substring(pos, nl); pos = nl + 1;
      int bar = line.indexOf('|'); if (bar < 0) continue;
      String nm = line.substring(bar + 1); line = line.substring(0, bar);
      if (part == 0 && line[0] == 'W') {
        int i, en, mode, days, iv, dur; long anchor; unsigned s0, s1, s2, s3;
        if (sscanf(line.c_str(), "W %d %d %d %d %d %d %ld %u %u %u %u", &i, &en, &mode, &days, &iv, &dur, &anchor, &s0, &s1, &s2, &s3) == 11 && i >= 0 && i < 3) {
          WaterProg& p = cfg.w[i]; p.en = en; p.mode = mode; p.days = days; p.interval = iv; p.dur = dur; p.anchor = anchor;
          p.starts[0] = s0; p.starts[1] = s1; p.starts[2] = s2; p.starts[3] = s3; strncpy(p.name, nm.c_str(), 19); p.name[19] = 0; changed = true;
        }
      }
      if (part == 1 && line[0] == 'L') {
        int i, en, days, lvl, ramp; unsigned on, off;
        if (sscanf(line.c_str(), "L %d %d %d %u %u %d %d", &i, &en, &days, &on, &off, &lvl, &ramp) == 7 && i >= 0 && i < 2) {
          LightProg& p = cfg.l[i]; p.en = en; p.days = days; p.on = on; p.off = off; p.level = lvl; p.ramp = ramp;
          strncpy(p.name, nm.c_str(), 19); p.name[19] = 0; changed = true;
        }
      }
    }
    if (st.length()) st += "; ";
    st += String(part == 0 ? "rain" : "light") + " copied from " + peerName(h);
  }
  if (changed) { saveCfg(); lastMinuteKey = -1; }
  syncStatus = st;
}
String towersJson() {
  String j = "[{\"name\":" + jstr(towerName.c_str()) + ",\"host\":" + jstr(hostId.c_str()) + ",\"ip\":\"" + (staOK ? WiFi.localIP().toString() : String("192.168.4.1")) + "\",\"self\":1}";
  for (int i = 0; i < peerN; i++) j += ",{\"name\":" + jstr(peers[i].name.c_str()) + ",\"host\":" + jstr(peers[i].host.c_str()) + ",\"ip\":\"" + peers[i].ip + "\",\"self\":0}";
  return j + "]";
}

// ------------------------------------------------------------------ one-tap firmware updates (GitHub Releases)
String jsonStr(const String& b, const String& key, int from = 0) {      // tiny JSON string-field reader
  int k = b.indexOf("\"" + key + "\"", from); if (k < 0) return "";
  int c = b.indexOf(':', k); int q1 = b.indexOf('"', c + 1); int q2 = b.indexOf('"', q1 + 1);
  return (c < 0 || q1 < 0 || q2 < 0) ? "" : b.substring(q1 + 1, q2);
}
bool fwCheck() {
  fwLastCheckMs = millis();
  if (!staOK) { fwMsg = "Needs home Wi-Fi to check for updates"; return false; }
  WiFiClientSecure cl; cl.setInsecure(); HTTPClient h; h.setTimeout(10000);
  if (!h.begin(cl, "https://api.github.com/repos/" + String(FW_REPO) + "/releases/latest")) { fwMsg = "Couldn't start the check"; return false; }
  h.addHeader("User-Agent", "OrchidTower"); h.addHeader("Accept", "application/vnd.github+json");
  int code = h.GET();
  if (code != 200) { h.end(); fwMsg = code == 404 ? "No published builds yet" : "Couldn't reach GitHub (" + String(code) + ")"; return false; }
  String b = h.getString(); h.end();
  String tag = jsonStr(b, "tag_name"); if (tag.startsWith("v")) tag = tag.substring(1);
  String url = ""; int at = 0;
  while ((at = b.indexOf("\"browser_download_url\"", at)) >= 0) { String u = jsonStr(b, "browser_download_url", at); at += 10; if (u.endsWith(".bin")) { url = u; break; } }
  if (!tag.length() || !url.length()) { fwMsg = "Latest build has no firmware file"; return false; }
  fwLatest = tag; fwUrl = url;
  fwMsg = fwLatest == FW_VERSION ? "Up to date" : "Version " + fwLatest + " is available";
  return true;
}
void fwRunUpdate() {                       // called from loop(): downloads, installs, restarts
  String u = fwPendingUrl; fwPendingUrl = ""; fwBusy = true;
  pumpStop(true); pumpDuty(0); outputLight(0); setRGB(30, 0, 30);
  addLog("Updating to " + fwLatest);
  WiFiClientSecure cl; cl.setInsecure();
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); httpUpdate.rebootOnUpdate(true);
  t_httpUpdate_return r = httpUpdate.update(cl, u);                   // restarts by itself when it succeeds
  fwBusy = false;
  if (r == HTTP_UPDATE_FAILED) { fwMsg = "Update failed: " + httpUpdate.getLastErrorString(); addLog(fwMsg.substring(0, 47)); }
}

void setupWeb() {
  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", sendState);
  server.on("/api/config", []() { sendJ(configJson()); });
  server.on("/api/save", HTTP_POST, handleSave);
  server.on("/api/pump", []() { pumpStart(server.arg("s").toInt(), "Hand watering"); sendState(); });
  server.on("/api/stop", []() { pumpStop(true); sendState(); });
  server.on("/api/light", []() {                     // manual control: ?mode=schedule | ?mode=manual[&v=0..100] | ?v=0..100 (manual)
    if (server.arg("mode") == "schedule") setManual(false, -1);
    else setManual(true, server.hasArg("v") ? server.arg("v").toInt() : -1);
    if (manualMode && previewLevel < 0) outputLight(manualLevel);   // jump straight there
    sendState();
  });
  server.on("/api/preview", []() {                   // schedule editor: show this level now, whatever the time
    if (server.hasArg("off")) previewLevel = -1;
    else { previewLevel = constrain(server.arg("v").toInt(), 0, 100); previewUntilMs = millis() + 15UL * 60 * 1000; outputLight(previewLevel); }
    sendState();
  });
  server.on("/api/resume", []() { previewLevel = -1; setManual(false, -1); sendState(); });
  server.on("/api/refill", []() {
    float ml = server.hasArg("ml") ? server.arg("ml").toFloat() : cfg.tankMl;
    tank.ml = constrain(ml, 0, (float)cfg.tankMl); tank.lastRefill = time(nullptr); saveTank();
    addLog("Tank set to " + String((int)tank.ml) + " mL"); sendState();
  });
  server.on("/api/fed", []() {
    bool wasFlush = cfg.flushEvery && (tank.fedCount % cfg.flushEvery) == (uint16_t)(cfg.flushEvery - 1);
    tank.fedCount++; tank.lastFed = time(nullptr); saveTank();
    addLog(wasFlush ? "Flushed with fresh water" : "Fed the orchids"); sendState();
  });
  server.on("/api/time", []() {                       // phone sends its clock when the board has no internet time
    uint32_t t = server.arg("t").toInt();
    if (t > 1700000000 && !timeValid()) { timeval tv = { (time_t)t, 0 }; settimeofday(&tv, nullptr); addLog("Clock set from phone"); }
    sendState();
  });
  // ---- wireless firmware update: browser uploads the .bin made by Sketch > Export Compiled Binary
  server.on("/update", HTTP_POST, []() {
    bool ok = !Update.hasError();
    server.sendHeader("Access-Control-Allow-Origin", "*"); server.sendHeader("Connection", "close");
    server.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
    if (ok) { delay(800); ESP.restart(); }
  }, []() {
    HTTPUpload& up = server.upload();
    if (up.status == UPLOAD_FILE_START) {
      pumpStop(true); pumpDuty(0); outputLight(0); setRGB(30, 0, 30);
      addLog("Firmware update started"); Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (up.status == UPLOAD_FILE_WRITE) {
      Update.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END) {
      if (!Update.end(true)) addLog("Firmware update failed");
    } else if (up.status == UPLOAD_FILE_ABORTED) { Update.abort(); addLog("Firmware update aborted"); }
  });
  server.on("/api/fwcheck", []() { fwCheck(); sendJ(configJson()); });
  server.on("/api/fwupdate", HTTP_POST, []() {
    if (!fwUrl.length() && !fwCheck()) { sendJ("{\"ok\":0}"); return; }
    fwPendingUrl = fwUrl; fwMsg = "Downloading " + fwLatest + "..."; sendJ("{\"ok\":1}");
  });
  server.on("/api/appass", HTTP_POST, []() {
    String p = server.arg("p");
    if (p.length() < 8 || p.length() > 63) { sendJ("{\"ok\":0}"); return; }
    prefs.putString("appass", p); sendJ("{\"ok\":1}"); delay(500); ESP.restart();
  });
  server.on("/api/test", []() {                       // troubleshooting: plain on/off, no schedules, no fades
    String dev = server.arg("dev"); bool on = server.arg("on") == "1";
    if (dev == "pump") {
      uint8_t p = server.hasArg("p") ? constrain(server.arg("p").toInt(), 10, 100) : 100;
      if (on) { if (!pumpOn) pumpStartP(60, "Test", p); else { pumpRunPct = p; if (!softStarting) pumpDuty(p); } }
      else pumpStop(true);
    }
    if (dev == "light") {
      setManual(true, server.hasArg("v") ? server.arg("v").toInt() : (on ? 100 : 0));        // same as the manual control
      previewLevel = -1; outputLight(manualLevel);
    }
    sendState();
  });
  server.on("/api/pumpcfg", HTTP_POST, []() {          // pump power for schedules + tower height
    if (server.hasArg("pumpPct")) { pumpPct = constrain(server.arg("pumpPct").toInt(), 10, 100); prefs.putUChar("pumpPct", pumpPct); }
    if (server.hasArg("towerH")) { towerH10 = constrain((int)(server.arg("towerH").toFloat() * 10 + 0.5f), 0, 1200); prefs.putUShort("towerH10", towerH10); }
    addLog("Pump power " + String(pumpPct) + "%"); sendJ(configJson());
  });
  server.on("/api/calib", HTTP_POST, []() {             // record "at p %, water rose h inches"; replaces an earlier point at the same p
    if (server.arg("clear") == "1") calN = 0;
    else {
      uint8_t p = constrain(server.arg("p").toInt(), 0, 100); uint16_t h = constrain((int)(server.arg("h").toFloat() * 10 + 0.5f), 0, 1200);
      int k = -1; for (int i = 0; i < calN; i++) if (cal[i].p == p) k = i;
      if (k < 0 && calN < 11) k = calN++;
      if (k >= 0) cal[k] = { p, h };
      for (int i = 0; i < calN; i++) for (int m = i + 1; m < calN; m++) if (cal[m].p < cal[i].p) { CalPt t = cal[i]; cal[i] = cal[m]; cal[m] = t; }
    }
    saveCal(); sendJ(configJson());
  });
  server.on("/api/scan", []() {                       // networks the tower can see (2.4 GHz only - that's all it can use)
    int n = WiFi.scanNetworks(); String j = "[";
    for (int i = 0; i < n && i < 20; i++) { if (i) j += ","; j += "{\"ssid\":" + jstr(WiFi.SSID(i).c_str()) + ",\"rssi\":" + String(WiFi.RSSI(i)) + "}"; }
    WiFi.scanDelete(); sendJ(j + "]");
  });
  server.on("/api/wifi", HTTP_POST, []() {
    String ns = server.arg("ssid"), np = server.arg("pass");
    if (!np.length() && ns == prefs.getString("ssid", "")) np = prefs.getString("pass", "");   // blank = keep the saved password
    prefs.putString("ssid", ns); prefs.putString("pass", np);
    if (prefs.getString("ssid", "") != server.arg("ssid")) { sendJ("{\"ok\":0}"); return; }   // flash write didn't stick
    sendJ("{\"ok\":1}"); delay(500); ESP.restart();
  });
  server.on("/api/sched", []() { server.sendHeader("Access-Control-Allow-Origin", "*"); server.send(200, "text/plain", schedText()); });
  server.on("/api/towers", []() { if (server.hasArg("scan")) scanPeers(); sendJ(towersJson()); });
  server.on("/api/link", HTTP_POST, []() {
    String nm = server.arg("name"); nm.trim();
    followW = server.arg("followW"); followL = server.arg("followL");
    if (followW == hostId) followW = ""; if (followL == hostId) followL = "";
    prefs.putString("followW", followW); prefs.putString("followL", followL);
    bool rename = nm.length() && nm != towerName;
    if (rename) { char b[20]; cleanName(b, nm, "Tower"); towerName = b; prefs.putString("name", towerName); }
    syncFollow(); addLog("Tower links updated");
    sendJ(configJson());
    if (rename) { delay(300); MDNS.end(); MDNS.begin(hostId.c_str()); MDNS.addService("orchid", "tcp", 80); MDNS.addServiceTxt("orchid", "tcp", "name", towerName.c_str()); MDNS.addService("http", "tcp", 80); }
  });
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.begin();
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  pinMode(PUMP_PIN, OUTPUT); digitalWrite(PUMP_PIN, LOW);          // outputs OFF first
  pinMode(LIGHT_PIN, OUTPUT); digitalWrite(LIGHT_PIN, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PUMP_PIN, PUMP_FREQ, PUMP_BITS); ledcWrite(PUMP_PIN, 0);
  ledcAttach(LIGHT_PIN, LIGHT_FREQ, LIGHT_BITS);
#else
  ledcSetup(0, LIGHT_FREQ, LIGHT_BITS); ledcAttachPin(LIGHT_PIN, 0);
  ledcSetup(1, PUMP_FREQ, PUMP_BITS); ledcAttachPin(PUMP_PIN, 1); ledcWrite(1, 0);
#endif
  outputLight(0);
  Serial.begin(115200); delay(200);
  setRGB(20, 0, 20);                                                // orchid purple while starting

  prefs.begin("orchid", false);
  loadAll(); loadPumpCfg();
  setenv("TZ", cfg.tz, 1); tzset();

  WiFi.mode(WIFI_AP_STA);
  uint64_t efuse = ESP.getEfuseMac();                       // factory MAC, readable before Wi-Fi starts
  char tagb[5]; snprintf(tagb, sizeof tagb, "%02x%02x", (unsigned)((efuse >> 32) & 0xFF), (unsigned)((efuse >> 40) & 0xFF));
  String tag = tagb;
  hostId = "orchid-" + tag; apSsid = "OrchidTower-" + tag; tag.toUpperCase();
  towerName = prefs.getString("name", "Tower " + tag);
  followW = prefs.getString("followW", ""); followL = prefs.getString("followL", "");
  apPass = prefs.getString("appass", "orchid1234"); if (apPass.length() < 8) apPass = "orchid1234";
  WiFi.softAP(apSsid.c_str(), apPass.c_str());
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  if (ssid.length()) {
    WiFi.setHostname(hostId.c_str()); WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), pass.c_str());
    for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(250);   // up to 15 s
    staOK = WiFi.status() == WL_CONNECTED;
    staMsg = staOK ? "Connected to " + ssid : wifiReason(WiFi.status(), ssid);
  }
  configTzTime(cfg.tz, "pool.ntp.org", "time.nist.gov");
  if (MDNS.begin(hostId.c_str())) {
    MDNS.addService("http", "tcp", 80);
    MDNS.addService("orchid", "tcp", 80); MDNS.addServiceTxt("orchid", "tcp", "name", towerName.c_str());
  }
  setupWeb();
  ArduinoOTA.setHostname(hostId.c_str()); ArduinoOTA.setPassword(apPass.c_str());          // Arduino IDE network upload
  ArduinoOTA.onStart([]() { pumpDuty(0); pumpOn = false; outputLight(0); setRGB(30, 0, 30); });
  ArduinoOTA.begin();
  addLog(staOK ? "Online: " + WiFi.localIP().toString() : String("Started (own network only)"));
  lastEvapMs = lastSaveMs = millis();
}

void loop() {
  server.handleClient();
  ArduinoOTA.handle();
  if (fwPendingUrl.length()) fwRunUpdate();
  if (staOK && (fwLastCheckMs == 0 ? millis() > 60000UL : millis() - fwLastCheckMs >= 24UL * 3600 * 1000)) fwCheck();   // daily check
  uint32_t ms = millis();

  if (pumpOn && softStarting && ms - pumpStartMs >= 1000) { softStarting = false; pumpDuty(pumpRunPct); }
  if (pumpOn && ms - pumpStartMs >= pumpDurMs) pumpStop(false);
  if (timeValid()) everyMinute();

  if (ms - lastEvapMs >= 60000) {                                   // evaporation, once a minute
    tank.ml -= cfg.evapMlDay * ((ms - lastEvapMs) / 1000.0f) / 86400.0f; if (tank.ml < 0) tank.ml = 0;
    lastEvapMs = ms;
  }
  if (ms - lastSaveMs >= 15UL * 60 * 1000) saveTank();

  if (previewLevel >= 0 && (int32_t)(ms - previewUntilMs) >= 0) previewLevel = -1;
  static uint32_t lastLight = 0;
  if (ms - lastLight >= 200) {                                      // smooth glide toward the target
    lastLight = ms;
    bool hand = previewLevel >= 0 || manualMode;
    float target = previewLevel >= 0 ? previewLevel : manualMode ? manualLevel : scheduledLight();
    float step = hand ? 100.0f : 2.0f;                              // by hand: jump; schedule: glide 2 % per 200 ms
    float next = fabsf(target - lightNow) <= step ? target : lightNow + (target > lightNow ? step : -step);
    if (next != lightNow) outputLight(next);
  }

  if (staOK && (ms - lastScanMs >= 120000UL || (peerN == 0 && ms - lastScanMs >= 20000UL))) scanPeers();
  if ((followW.length() || followL.length()) && ms - lastSyncMs >= 300000UL && ms > 30000UL) syncFollow();

  static uint32_t lastRetry = 0;                                    // keep trying the home network (router may boot slower than us)
  if (!staOK && ms - lastRetry >= 30000UL) {
    lastRetry = ms; String ss = prefs.getString("ssid", "");
    if (ss.length() && WiFi.status() != WL_CONNECTED) { WiFi.disconnect(); WiFi.begin(ss.c_str(), prefs.getString("pass", "").c_str()); }
  }
  static bool wasSta = false; staOK = WiFi.status() == WL_CONNECTED;
  if (staOK != wasSta) { wasSta = staOK; addLog(staOK ? "Wi-Fi connected: " + WiFi.localIP().toString() : String("Wi-Fi lost - retrying every 30 s"));
    String ss = prefs.getString("ssid", ""); if (staOK) staMsg = "Connected to " + ss; else if (ss.length()) staMsg = wifiReason(WiFi.status(), ss); }

  if (ms - lastLedMs >= 500) {                                      // status LED
    lastLedMs = ms;
    bool warn = tankPct() < cfg.lowPct;
    if (pumpOn) setRGB(0, 0, 40); else if (warn) setRGB(40, 15, 0); else setRGB(0, 20, 0);
  }
}
