/*
  OrchidTower  -  smart orchid tower controller  (ESP32-S3, Lonely Binary N16R8)
  ---------------------------------------------------------------------------
  * Joins your home Wi-Fi (set it on the Setup tab) -> open  http://orchid-XXXX.local  (shown on Setup)
  * Always keeps its own network too:  OrchidTower-XXXX / orchid1234  -> http://192.168.4.1
  * Watering programs (like a sprinkler controller): days of the week OR every N days,
    up to 4 start times or a repeat (every N minutes / hours, until a set time), run length in seconds, minutes or hours.
  * Light schedule: one master schedule for all light rings - on time, off time or "on for" minutes / hours,
    optional repeat every N minutes / hours, days, brightness, instant or dawn/dusk fade.
    Or "follow the sun": on at sunrise, off at sunset for a ZIP code (looked up online once, then worked out on the tower each day).
  * Lights set by hand go back to the schedule by themselves at its next on or off time (or sunrise / sunset), unless
    "Keep until I change it" is chosen. The end time is kept in flash, so it also counts across a restart or a power cut.
  * Water-remaining estimate: evaporation only (the tower recirculates, so pumping uses no water by itself):
    one rate while the pump is idle (mL/day) and one while it runs (mL/hour).
  * Fertilizer reminders with a periodic flush / fresh-water reminder.
  * One-tap updates: every push to github.com/jace76ut/orchid-tower-firmware is built by GitHub and published
    as a release; Setup -> Firmware -> "Check for updates" / "Update now" downloads and installs it.
  * Manual wireless update: Setup tab -> upload a .bin from Sketch > Export Compiled Binary,
    or Arduino IDE network port "orchid-XXXX" (password orchid1234) when the PC is on the same Wi-Fi.
  * Several towers: they find each other on home Wi-Fi; each tower can keep its own rain / light
    schedule or follow another tower's (copied every 5 min, kept if that tower goes offline).
  Wiring (controller box v3.x):
    GPIO 4  -> pump switch PWM      GPIO 5 -> light switch PWM      GPIO 48 -> on-board RGB LED
  * Journal: every entry is also saved to the board's storage area (/log/YYYY-MM.txt, one "time<TAB>text" line each),
    with no limit, so the history survives restarts, updates and power cuts. Nothing is deleted automatically.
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
#include <LittleFS.h>
#include <esp_partition.h>
#include <esp_system.h>
#include <vector>
#include <algorithm>
#include "page.h"
#include "page_fresh.h"        // the compressed web page, and the check that it matches page.h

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
const uint16_t EVAP_RUN_DEFAULT = 40;                 // mL/hour while running, until set on the Care tab
const uint32_t PUMP_MAX_S = 4000000UL;                 // timer limit only (~46 days); the operator sets the run length
String apSsid;                                         // "OrchidTower-XXXX" (last 4 of this board's MAC)
String apPass = "orchid1234";                          // tower network + Arduino IDE upload password (changeable on Setup)

// ------------------------------------------------------------------ settings
const uint16_t CFG_VER = 5;          // 5: run lengths in seconds / minutes / hours (version 4 settings are carried over)
const uint16_t NO_START = 0xFFFF;
enum { U_SEC = 0, U_MIN = 1, U_HOUR = 2 };
// Pump program: dur in seconds (durUnit = how it is shown). every > 0: repeat every that many minutes from the first
// start time, up to and including "until" (NO_START = until the end of the day); everyUnit = how it is shown.
struct WaterProg { uint8_t en, mode, days, interval; uint16_t starts[4]; uint32_t dur; uint8_t durUnit; int32_t anchor; char name[20];
                   uint16_t every, until; uint8_t everyUnit; };
// Light schedule: useFor 0 = off at "off", 1 = stay on "onFor" minutes. every > 0: the on period repeats every that many
// minutes, through the 24 hours from the on time.
struct LightProg { uint8_t en, days, level, ramp; uint16_t on, off; char name[20];
                   uint8_t useFor, forUnit, everyUnit; uint16_t onFor, every; };
struct Config {
  uint16_t ver;
  WaterProg w[3];
  LightProg l[2];
  uint32_t tankMl, flowMlMin;
  uint16_t evapMlDay;
  uint8_t keptPct, lowPct;        // keptPct no longer used (estimate is evaporation only); kept so saved settings still load
  uint8_t fertEn, fertDays, flushEvery;
  char tz[48];
};
// Version 4 layout, kept only to carry old saved settings over
struct WaterProgV4 { uint8_t en, mode, days, interval; uint16_t starts[4]; uint16_t dur; int32_t anchor; char name[20]; };
struct LightProgV4 { uint8_t en, days, level, ramp; uint16_t on, off; char name[20]; };
struct ConfigV4 {
  uint16_t ver; WaterProgV4 w[3]; LightProgV4 l[2]; uint32_t tankMl, flowMlMin; uint16_t evapMlDay;
  uint8_t keptPct, lowPct; uint8_t fertEn, fertDays, flushEvery; char tz[48];
};
struct TankState { float ml; uint32_t lastFed, lastRefill; uint16_t fedCount; };
uint32_t unitSecs(uint8_t u) { return u == U_HOUR ? 3600UL : u == U_MIN ? 60UL : 1UL; }

Config cfg;
TankState tank;
Preferences prefs;
WebServer server(80);

// ------------------------------------------------------------------ runtime state
bool pumpOn = false; uint32_t pumpStartMs = 0, pumpDurMs = 0; String pumpWhy;
String fmtDur(uint32_t s) {                        // 45 s, 20 min, 1 h 30 min
  if (s < 60) return String(s) + " s";
  if (s < 3600) return s % 60 ? String(s / 60) + " min " + String(s % 60) + " s" : String(s / 60) + " min";
  return s % 3600 / 60 ? String(s / 3600) + " h " + String(s % 3600 / 60) + " min" : String(s / 3600) + " h";
}
// ---- variable pump speed (PWM on GPIO 4). Settings live in their own flash keys so older settings are kept.
const int PUMP_FREQ = 1000, PUMP_BITS = 10;
uint8_t pumpPct = 100;          // power used by schedules and hand watering (Care tab)
uint8_t pumpRunPct = 100;       // power of the current run (test runs can differ)
uint16_t evapRunMlH = EVAP_RUN_DEFAULT;   // evaporation while the pump runs, mL per hour (own flash key "evapRunH")
uint16_t towerH10 = 0;          // height from the pump to the top of the cap, tenths of an inch (0 = not set)
struct CalPt { uint8_t p; uint16_t h10; };          // measured: at p % the water rose h10/10 inches
CalPt cal[11]; uint8_t calN = 0;
bool softStarting = false;
bool manualMode = false; uint8_t manualLevel = 100;      // By hand: lights stay at this level until handEnd, or until switched back (kept through restarts)
// When the by-hand setting ends. until = the schedule's next change (0 = nothing ends it, see kind); keep = "Keep until I change it".
// HE_NOCLOCK: not worked out yet; that happens as soon as the clock is set (also for a tower that was on the older, endless Manual).
enum { HE_NOCLOCK = 0, HE_ON, HE_OFF, HE_SUNRISE, HE_SUNSET, HE_SCHEDOFF, HE_NODAYS };
struct HandEnd { uint32_t until; uint8_t kind, keep; };
HandEnd handEnd = { 0, HE_NOCLOCK, 0 };
uint32_t nextLightChange(uint8_t& kind);
void setManual(bool m, int lvl, int keep = -1, const String& note = "");   // keep: 1 / 0, or -1 = as it was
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

// ---- journal. The last 24 entries stay in memory (shown if the storage area can't be used); every entry is also appended
// to the storage area, one file per month, so nothing is lost on a restart, an update or a power cut. Firmware updates only
// replace the program area, never the storage area. Nothing is ever deleted automatically.
struct LogE { uint32_t t; char m[64]; };
LogE logBuf[24]; int logN = 0, logHead = 0;
bool logFs = false;                 // storage area mounted
String logFsMsg = "";               // shown on the Journal card when something is wrong with the storage area
uint32_t logSeq = 0;                // entries made since start (the page reloads the journal when it changes)
float logUsedPct = 0; uint32_t lastLogInfoMs = 0;
const int LOG_PEND = 48;            // entries made before the clock is set are held here, then saved with their real time
struct PendE { uint32_t ms; String m; };
PendE logPend[LOG_PEND]; int logPendN = 0; uint16_t logPendLost = 0;
bool timeValid();
int localOffMin(uint32_t t);
bool logWrite(uint32_t t, const String& m) {          // append one line to that month's file
  if (!logFs) return false;
  time_t tt = t; tm lt; localtime_r(&tt, &lt);
  char path[24]; snprintf(path, sizeof path, "/log/%04d-%02d.txt", lt.tm_year + 1900, lt.tm_mon + 1);
  File f = LittleFS.open(path, FILE_APPEND);
  if (!f) { logFsMsg = "Couldn't write to the journal storage. New entries are only kept until the next restart."; return false; }
  size_t n = f.printf("%lu\t%s\n", (unsigned long)t, m.c_str()); f.close();
  if (!n) { logFsMsg = "The journal storage is full. New entries are only kept until the next restart; nothing was deleted."; return false; }
  return true;
}
void addLog(const String& m0) {
  String m = m0; m.replace('\t', ' '); m.replace('\n', ' '); m.replace('\r', ' '); if (m.length() > 120) m = m.substring(0, 120);
  logBuf[logHead].t = time(nullptr);
  strncpy(logBuf[logHead].m, m.c_str(), 63); logBuf[logHead].m[63] = 0;
  logHead = (logHead + 1) % 24; if (logN < 24) logN++;
  logSeq++;
  Serial.println(m);
  if (timeValid()) logWrite(time(nullptr), m);
  else if (logPendN < LOG_PEND) { logPend[logPendN].ms = millis(); logPend[logPendN].m = m; logPendN++; }
  else logPendLost++;
}
void flushPendingLog() {                              // the clock is set now: save the held entries with their real times
  uint32_t now = time(nullptr), ms = millis();
  for (int i = 0; i < logPendN; i++) logWrite(now - (ms - logPend[i].ms) / 1000, logPend[i].m);
  if (logPendLost) logWrite(now, String(logPendLost) + " more entries from before the clock was set were not kept");
  logPendN = 0; logPendLost = 0; logSeq++;
}
void logInfo() { lastLogInfoMs = millis(); if (logFs && LittleFS.totalBytes()) logUsedPct = 100.0f * LittleFS.usedBytes() / LittleFS.totalBytes(); }
void mountLog(Preferences& pr) {
  // The storage area is set up (formatted) only the very first time, while it is still blank. If it ever fails to open
  // after that, nothing is erased: the journal keeps entries in memory only and the page says so.
  bool used = pr.getUChar("logfs", 0) == 1;
  const char* labels[2] = { "ffat", "spiffs" };       // 16 MB scheme (3MB APP / 9.9MB FATFS) names it ffat; the default scheme spiffs
  const char* label = nullptr;
  for (auto l : labels) if (esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, l)) { label = l; break; }
  if (!label) { logFsMsg = "This board has no storage area for the journal, so it is only kept until the next restart."; return; }
  logFs = LittleFS.begin(!used, "/journal", 4, label);
  if (!logFs) { logFsMsg = used ? "The saved journal couldn't be opened. Nothing was erased; new entries are only kept until the next restart."
                                : "Couldn't set up the journal storage, so the journal is only kept until the next restart."; return; }
  if (!used) pr.putUChar("logfs", 1);
  if (!LittleFS.exists("/log")) LittleFS.mkdir("/log");
  logInfo();
}
String bootReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "the power was switched on or came back";
    case ESP_RST_SW: return "a restart";
    case ESP_RST_PANIC: return "a crash";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "a freeze (watchdog)";
    case ESP_RST_BROWNOUT: return "a power dip";
    case ESP_RST_EXT: return "the reset button";
    default: return "a reset";
  }
}

// ------------------------------------------------------------------ helpers
bool timeValid() { return time(nullptr) > 1700000000; }
static int32_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2; const int era = (y >= 0 ? y : y - 399) / 400; const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
int32_t dayNum(const tm& t) { return daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday); }
int localOffMin(uint32_t t) {                       // the tower's time zone offset at time t, in minutes (DST included)
  time_t tt = t; tm l; localtime_r(&tt, &l);
  int64_t loc = (int64_t)dayNum(l) * 86400 + l.tm_hour * 3600 + l.tm_min * 60 + l.tm_sec;
  return (int)((loc - (int64_t)t) / 60);
}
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
  for (int i = 0; i < 3; i++) { WaterProg& p = cfg.w[i]; for (int k = 0; k < 4; k++) p.starts[k] = NO_START; p.days = 0x7F; p.interval = 2; p.dur = 20; p.durUnit = U_SEC; p.every = 0; p.until = NO_START; p.everyUnit = U_HOUR; }
  // no schedules out of the box: every program starts switched off with no start times
  strcpy(cfg.w[0].name, "Rain 1"); strcpy(cfg.w[1].name, "Rain 2"); strcpy(cfg.w[2].name, "Rain 3");
  for (int i = 0; i < 2; i++) { LightProg& l = cfg.l[i]; l.en = 0; l.days = 0x7F; l.on = 7 * 60; l.off = 19 * 60; l.level = 80; l.ramp = 30; l.useFor = 0; l.onFor = 12 * 60; l.forUnit = U_HOUR; l.every = 0; l.everyUnit = U_HOUR; }
  strcpy(cfg.l[0].name, "Light 1"); strcpy(cfg.l[1].name, "Light 2");
  cfg.tankMl = 4000; cfg.flowMlMin = 1600; cfg.evapMlDay = 60; cfg.keptPct = 5; cfg.lowPct = 15;
  cfg.fertEn = 1; cfg.fertDays = 7; cfg.flushEvery = 4;
  strcpy(cfg.tz, "MST7MDT,M3.2.0,M11.1.0");
}
void saveCfg() { prefs.putBytes("cfg", &cfg, sizeof(cfg)); }
void saveTank() { prefs.putBytes("tank", &tank, sizeof(tank)); lastSaveMs = millis(); }
bool migrateV4() {                               // carry version 4 settings over unchanged (run lengths stay in seconds)
  ConfigV4* o = (ConfigV4*)malloc(sizeof(ConfigV4)); if (!o) return false;
  prefs.getBytes("cfg", o, sizeof(ConfigV4));
  bool ok = o->ver == 4;
  if (ok) {
    defaults();
    for (int i = 0; i < 3; i++) {
      WaterProg& p = cfg.w[i]; const WaterProgV4& q = o->w[i];
      p.en = q.en; p.mode = q.mode; p.days = q.days; p.interval = q.interval; memcpy(p.starts, q.starts, sizeof(p.starts));
      p.dur = q.dur; p.durUnit = U_SEC; p.anchor = q.anchor; memcpy(p.name, q.name, sizeof(p.name));
    }
    for (int i = 0; i < 2; i++) {
      LightProg& l = cfg.l[i]; const LightProgV4& q = o->l[i];
      l.en = q.en; l.days = q.days; l.level = q.level; l.ramp = q.ramp; l.on = q.on; l.off = q.off; memcpy(l.name, q.name, sizeof(l.name));
    }
    cfg.tankMl = o->tankMl; cfg.flowMlMin = o->flowMlMin; cfg.evapMlDay = o->evapMlDay; cfg.keptPct = o->keptPct; cfg.lowPct = o->lowPct;
    cfg.fertEn = o->fertEn; cfg.fertDays = o->fertDays; cfg.flushEvery = o->flushEvery; memcpy(cfg.tz, o->tz, sizeof(cfg.tz));
    cfg.ver = CFG_VER; saveCfg();
  }
  free(o); return ok;
}
void loadAll() {
  size_t n = prefs.getBytesLength("cfg");
  if (n == sizeof(cfg)) { prefs.getBytes("cfg", &cfg, sizeof(cfg)); if (cfg.ver != CFG_VER) defaults(); }
  else if (n == sizeof(ConfigV4)) { if (!migrateV4()) defaults(); }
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
// evaporation since lastEvapMs at the rate that applies right now (running or idle), mL
float evapRatePerS() { return pumpOn ? evapRunMlH / 3600.0f : cfg.evapMlDay / 86400.0f; }
float pendingEvapMl() { return evapRatePerS() * ((uint32_t)(millis() - lastEvapMs) / 1000.0f); }
void applyEvap() { tank.ml -= pendingEvapMl(); if (tank.ml < 0) tank.ml = 0; lastEvapMs = millis(); }
void pumpStartP(uint32_t sec, const String& why, uint8_t pct, bool sched) {   // pct 0 = the tower's pump power setting
  if (sec == 0) return; if (sec > PUMP_MAX_S) sec = PUMP_MAX_S;
  if (pumpOn) { if (sched) addLog(why + " skipped: " + pumpWhy + " was still running"); return; }
  pumpRunPct = pct ? pct : pumpPct;
  applyEvap();                                           // close out idle evaporation, then count at the running rate
  pumpOn = true; pumpStartMs = millis(); pumpDurMs = sec * 1000UL; pumpWhy = why;
  softStarting = pumpRunPct < 100; pumpDuty(100);        // soft start: 1 s at full power to get the water moving, then settle
  addLog("Water: " + why + (sched ? ", scheduled (" : " (") + fmtDur(sec) + ")");
}
void pumpStop(bool early) {
  if (!pumpOn) return;
  float ran = (millis() - pumpStartMs) / 1000.0f;
  applyEvap();                                           // close out evaporation at the running rate
  pumpDuty(0); pumpOn = false; softStarting = false;
  saveTank();
  addLog(early ? "Water stopped early: " + pumpWhy + ", after " + fmtDur((uint32_t)ran) : "Water off: " + pumpWhy + " finished (" + fmtDur((uint32_t)(ran + 0.5f)) + ")");
}
void handPlan(uint8_t keep) {                        // work out when the by-hand setting ends, and remember it
  HandEnd h = { 0, HE_NOCLOCK, keep };
  if (manualMode && !keep && timeValid()) h.until = nextLightChange(h.kind);
  if (h.until == handEnd.until && h.kind == handEnd.kind && h.keep == handEnd.keep) return;
  handEnd = h; prefs.putBytes("lhand", &handEnd, sizeof(handEnd));
}
String handWhen() {                                  // for the journal: "until sunrise (Sat 07:51)"
  if (handEnd.keep) return "until changed";
  if (!handEnd.until) return handEnd.kind == HE_NOCLOCK ? "until the next light time" : "until changed (no light time is coming up)";
  const char* n[] = { "", "the on time", "the off time", "sunrise", "sunset" };
  time_t u = handEnd.until; tm t; localtime_r(&u, &t); char b[12]; strftime(b, sizeof b, "%a %H:%M", &t);
  return String("until ") + n[handEnd.kind] + " (" + b + ")";
}
void setManual(bool m, int lvl, int keep, const String& note) {
  bool was = manualMode; manualMode = m; if (lvl >= 0) manualLevel = constrain(lvl, 0, 100);
  if (prefs.getUChar("lman", 255) != (uint8_t)manualMode) prefs.putUChar("lman", manualMode);
  if (prefs.getUChar("llvl", 255) != manualLevel) prefs.putUChar("llvl", manualLevel);
  uint8_t kept = was ? handEnd.keep : 0; handPlan(!m ? 0 : keep < 0 ? kept : keep ? 1 : 0);
  if (was != manualMode) addLog(manualMode ? "Lights set by hand, " + handWhen() : note.length() ? note : String("Lights following the schedule"));
  else if (manualMode && kept != handEnd.keep) addLog("Lights stay as set by hand, " + handWhen());
}
void loadPumpCfg() {
  manualMode = prefs.getUChar("lman", 0) == 1; manualLevel = prefs.getUChar("llvl", 100); if (manualLevel > 100) manualLevel = 100;
  if (prefs.getBytesLength("lhand") == sizeof(handEnd)) prefs.getBytes("lhand", &handEnd, sizeof(handEnd));
  if (handEnd.kind > HE_NODAYS) handEnd = { 0, HE_NOCLOCK, 0 };
  pumpPct = 100;   // speed control removed: this brushless pump ignores PWM, so always run full power
  towerH10 = prefs.getUShort("towerH10", 0);
  evapRunMlH = prefs.getUShort("evapRunH", EVAP_RUN_DEFAULT);
  calN = 0; if (prefs.getBytesLength("cal") == sizeof(cal)) { prefs.getBytes("cal", cal, sizeof(cal)); calN = prefs.getUChar("calN", 0); if (calN > 11) calN = 0; }
}
void saveCal() { prefs.putBytes("cal", cal, sizeof(cal)); prefs.putUChar("calN", calN); }
void pumpStart(uint32_t sec, const String& why) { pumpStartP(sec, why, 0, false); }
float tankNowMl() {                               // estimate right now, counting the run in progress
  float ml = tank.ml - pendingEvapMl(); return ml < 0 ? 0 : ml;
}
float tankPct() { return cfg.tankMl ? 100.0f * tankNowMl() / cfg.tankMl : 0; }

// ------------------------------------------------------------------ follow the sun
String jsonStr(const String& b, const String& key, int from = 0);
// Kept in their own flash keys so older saved settings still load. The ZIP is looked up once (api.zippopotam.us);
// sunrise / sunset are then worked out on the tower every day, so the lights keep following the sun without internet.
uint8_t sunMode = 0;                       // 1 = light schedule follows sunrise -> sunset instead of the clock times
String sunZip, sunPlace, sunMsg;           // ZIP as typed, "Sandy, UT", last lookup result
float sunLat = 0, sunLon = 0;              // 0,0 = no location yet
int sunRise = -1, sunSet = -1, sunDay = -1; // today's local minutes after midnight; sunDay = day they were worked out for
bool sunLocOK() { return !(sunLat == 0 && sunLon == 0); }
void loadSun() {
  sunMode = prefs.getUChar("lsun", 0) == 1; sunZip = prefs.getString("szip", ""); sunPlace = prefs.getString("splace", "");
  sunLat = prefs.getFloat("slat", 0); sunLon = prefs.getFloat("slon", 0);
}
void saveSun() {
  prefs.putUChar("lsun", sunMode); prefs.putString("szip", sunZip); prefs.putString("splace", sunPlace);
  prefs.putFloat("slat", sunLat); prefs.putFloat("slon", sunLon); sunDay = -1;
}
// NOAA sunrise equation (official zenith 90.833 deg, the sun's top edge at the horizon). Returns UTC hours, or -1 if the sun
// doesn't rise / set that day (only happens near the poles).
float sunUtcHours(int doy, float lat, float lon, bool rise) {
  const float D = PI / 180.0f; float lngH = lon / 15.0f;
  float t = doy + ((rise ? 6.0f : 18.0f) - lngH) / 24.0f;
  float M = 0.9856f * t - 3.289f;
  float L = fmodf(M + 1.916f * sinf(M * D) + 0.020f * sinf(2 * M * D) + 282.634f + 720.0f, 360.0f);
  float RA = fmodf(atanf(0.91764f * tanf(L * D)) / D + 720.0f, 360.0f);
  RA = (RA + (floorf(L / 90.0f) * 90.0f - floorf(RA / 90.0f) * 90.0f)) / 15.0f;
  float sinDec = 0.39782f * sinf(L * D), cosDec = cosf(asinf(sinDec));
  float cosH = (cosf(90.833f * D) - sinDec * sinf(lat * D)) / (cosDec * cosf(lat * D));
  if (cosH > 1 || cosH < -1) return -1;
  float H = (rise ? 360.0f - acosf(cosH) / D : acosf(cosH) / D) / 15.0f;
  float T = H + RA - 0.06571f * t - 6.622f;
  return fmodf(T - lngH + 48.0f, 24.0f);
}
bool sunTimes(tm d, int& rise, int& set) {       // sunrise / sunset on that day, in local minutes after midnight (-1 = none)
  rise = set = -1; if (!sunLocOK()) return false;
  d.tm_hour = 12; d.tm_min = 0; d.tm_sec = 0; d.tm_isdst = -1;      // noon's offset is right on the days the clocks change, too
  int off = localOffMin(mktime(&d));
  float r = sunUtcHours(d.tm_yday + 1, sunLat, sunLon, true), st = sunUtcHours(d.tm_yday + 1, sunLat, sunLon, false);
  if (r >= 0) rise = ((int)lroundf(r * 60) + off + 2880) % 1440;
  if (st >= 0) set = ((int)lroundf(st * 60) + off + 2880) % 1440;
  return rise >= 0 && set > rise;
}
void updateSun() {                                // works out today's sunrise / sunset once a day
  if (!timeValid() || !sunLocOK()) { sunRise = sunSet = -1; return; }
  tm t = localNow(); if (t.tm_yday == sunDay) return;
  sunDay = t.tm_yday; sunTimes(t, sunRise, sunSet);
}
bool sunActive() { updateSun(); return sunMode && sunRise >= 0 && sunSet > sunRise; }
bool zipLookup(const String& zip) {               // ZIP -> latitude / longitude / place name, once, over home Wi-Fi
  if (!staOK) { sunMsg = "Needs home Wi-Fi to look up the ZIP code"; return false; }
  WiFiClientSecure cl; cl.setInsecure(); HTTPClient h; h.setTimeout(8000);
  if (!h.begin(cl, "https://api.zippopotam.us/us/" + zip)) { sunMsg = "Couldn't start the ZIP lookup"; return false; }
  h.addHeader("User-Agent", "OrchidTower");
  int code = h.GET();
  if (code != 200) { h.end(); sunMsg = code == 404 ? "ZIP code " + zip + " wasn't found" : "Couldn't look up the ZIP code (" + String(code) + ")"; return false; }
  String b = h.getString(); h.end();
  String la = jsonStr(b, "latitude"), lo = jsonStr(b, "longitude"), pl = jsonStr(b, "place name"), stt = jsonStr(b, "state abbreviation");
  if (!la.length() || !lo.length()) { sunMsg = "The ZIP lookup didn't return a location"; return false; }
  sunLat = la.toFloat(); sunLon = lo.toFloat(); sunPlace = stt.length() ? pl + ", " + stt : pl; sunZip = zip;
  sunMsg = "Found " + sunPlace; saveSun(); return true;
}

// ------------------------------------------------------------------ lights
int lightDur(const LightProg& p) {                // minutes the lights stay on each time
  if (p.useFor) return p.onFor ? p.onFor : 1;
  int dur = ((int)p.off - (int)p.on + 1440) % 1440; return dur == 0 ? 1440 : dur;
}
int lightReps(const LightProg& p) { return p.every ? 1439 / p.every + 1 : 1; }   // repeats fit in the 24 hours from the on time
float progFactor(const LightProg& p, float m, const tm& today, const tm& yday) {
  int dur = lightDur(p), reps = lightReps(p);
  float best = 0;
  for (int k = 0; k < 2; k++) {
    const tm& d = k == 0 ? today : yday;
    if (!(p.days & (1 << d.tm_wday))) continue;
    float base = k == 0 ? m - p.on : m + 1440 - p.on;          // minutes since that day's on time
    for (int r = 0; r < reps; r++) {
      float s = base - (float)r * p.every;
      if (s < 0) break;
      if (s >= dur) continue;
      float f = 1;
      if (p.ramp) { f = min(f, s / p.ramp); f = min(f, (dur - s) / p.ramp); }
      best = max(best, f);
    }
  }
  return best * p.level;
}
float scheduledLight() {
  if (!timeValid()) return 0;
  time_t n = time(nullptr); tm t; localtime_r(&n, &t);
  tm y = dayStart(-1);
  float m = t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.0f, lv = 0;
  if (cfg.l[0].en) {                                        // one master schedule drives every light ring
    if (sunActive()) { LightProg p = cfg.l[0]; p.on = sunRise; p.off = sunSet; p.useFor = 0; p.every = 0; lv = progFactor(p, m, t, y); }
    else lv = progFactor(cfg.l[0], m, t, y);                // clock times (also the fallback until a ZIP code is found)
  }
  return lv;
}
// The schedule's next change after now: an on time, or an off time that really switches the lights off (not one that falls
// inside another on period). Counted in clock minutes from today's midnight, the same way scheduledLight() does, so a
// by-hand setting that ends here hands over exactly when the schedule moves. Returns 0 when no change is coming.
uint32_t nextLightChange(uint8_t& kind) {
  if (!cfg.l[0].en) { kind = HE_SCHEDOFF; return 0; }
  time_t n = time(nullptr); tm t; localtime_r(&n, &t);
  const int m0 = t.tm_hour * 60 + t.tm_min;
  auto at = [&](int m) -> uint32_t {
    tm d = t; d.tm_mday += m / 1440; d.tm_hour = m % 1440 / 60; d.tm_min = m % 60; d.tm_sec = 0; d.tm_isdst = -1;
    time_t u = mktime(&d);
    auto minuteOf = [](time_t x) { tm l; localtime_r(&x, &l); return l.tm_hour * 60 + l.tm_min; };
    if (u - 3600 > n && minuteOf(u - 3600) == m % 1440) u -= 3600;      // clocks go back: that time comes twice, take the first
    else if (minuteOf(u) != m % 1440) u += (minuteOf(u) < m % 1440 ? 3600 : 0) - m % 60 * 60;   // clocks go forward: skipped, so the moment they do
    return (uint32_t)u;
  };
  int onUntil = -1; bool onSun = false;                     // end of the on period(s) we are in now
  for (int k = -1; k <= 7; k++) {
    tm d = t; d.tm_mday += k; d.tm_hour = 12; d.tm_isdst = -1; mktime(&d);
    if (!(cfg.l[0].days & (1 << d.tm_wday))) continue;
    LightProg p = cfg.l[0]; int rise, set; bool sun = sunMode && sunTimes(d, rise, set);
    if (sun) { p.on = rise; p.off = set; p.useFor = 0; p.every = 0; }
    int dur = lightDur(p), reps = lightReps(p);
    for (int r = 0; r < reps; r++) {                        // start times come up in order, so the first one ahead decides
      int s = k * 1440 + p.on + r * p.every;
      if (s <= m0) { int e = min(s + dur, (k + 2) * 1440); if (e > onUntil) { onUntil = e; onSun = sun; } continue; }
      if (onUntil > m0 && onUntil < s) { kind = onSun ? HE_SUNSET : HE_OFF; return at(onUntil); }
      kind = sun ? HE_SUNRISE : HE_ON; return at(s);
    }
  }
  if (onUntil > m0) { kind = onSun ? HE_SUNSET : HE_OFF; return at(onUntil); }
  kind = HE_NODAYS; return 0;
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
// pump start times on a watering day, as minutes of the day
int lastRepeat(const WaterProg& p) { return p.until != NO_START && p.until >= p.starts[0] ? p.until : 1439; }
bool startsAt(const WaterProg& p, int m) {
  if (!p.every) { for (int k = 0; k < 4; k++) if (p.starts[k] == m) return true; return false; }
  if (p.starts[0] == NO_START || m < p.starts[0] || m > lastRepeat(p)) return false;
  return (m - p.starts[0]) % p.every == 0;
}
int startsPerDay(const WaterProg& p) {
  if (!p.every) { int n = 0; for (int k = 0; k < 4; k++) if (p.starts[k] != NO_START) n++; return n; }
  return p.starts[0] == NO_START ? 0 : (lastRepeat(p) - p.starts[0]) / p.every + 1;
}
int firstStartFrom(const WaterProg& p, int from) {   // first start at or after minute "from", or -1
  if (!p.every) { int b = -1; for (int k = 0; k < 4; k++) if (p.starts[k] != NO_START && p.starts[k] >= from && (b < 0 || p.starts[k] < b)) b = p.starts[k]; return b; }
  if (p.starts[0] == NO_START) return -1;
  int s0 = p.starts[0]; int v = from <= s0 ? s0 : s0 + ((from - s0 + p.every - 1) / p.every) * p.every;
  return v <= lastRepeat(p) ? v : -1;
}
void everyMinute() {
  tm t = localNow(); int32_t key = dayNum(t) * 1440 + t.tm_hour * 60 + t.tm_min;
  if (key == lastMinuteKey) return; lastMinuteKey = key;
  int m = t.tm_hour * 60 + t.tm_min;
  for (auto& p : cfg.w) {
    if (!p.en || !waterDay(p, t)) continue;
    if (startsAt(p, m)) {
      // The water level is only an estimate, so a low reading never stops a scheduled run; it only warns.
      if (tankPct() < cfg.lowPct) addLog(String(p.name) + ": water estimate low, running anyway");
      pumpStartP(p.dur, p.name, 0, true);
    }
  }
}
time_t nextWater(String& name, uint32_t& dur) {
  if (!timeValid()) return 0;
  time_t now = time(nullptr), best = 0;
  tm t = localNow(); int nowMin = t.tm_hour * 60 + t.tm_min;
  for (int off = 0; off < 15 && !best; off++) {
    tm d = dayStart(off);
    for (auto& p : cfg.w) {
      if (!p.en || !waterDay(p, d)) continue;
      int m = firstStartFrom(p, off == 0 ? nowMin + 1 : 0); if (m < 0) continue;
      time_t e = atMinute(d, m);
      if (e > now && (!best || e < best)) { best = e; name = p.name; dur = p.dur; }
    }
  }
  return best;
}
float dailyUseMl() {                             // average evaporation per day: idle rate for idle hours, running rate for pump hours
  float runH = 0;
  for (auto& p : cfg.w) {
    if (!p.en) continue; int n = startsPerDay(p);
    float perDay = p.mode == 0 ? __builtin_popcount(p.days) / 7.0f : 1.0f / (p.interval ? p.interval : 1);
    runH += n * perDay * p.dur / 3600.0f;
  }
  if (runH > 24) runH = 24;
  return cfg.evapMlDay * (24 - runH) / 24.0f + evapRunMlH * runH;
}

// ------------------------------------------------------------------ JSON
String jstr(const char* s) { String o = "\""; for (const char* c = s; *c; c++) { if (*c == '"' || *c == '\\') o += '\\'; o += *c; } return o + "\""; }
String configJson() {
  String j = "{\"w\":[";
  for (int i = 0; i < 3; i++) {
    const WaterProg& p = cfg.w[i]; if (i) j += ",";
    j += "{\"en\":" + String(p.en) + ",\"mode\":" + p.mode + ",\"days\":" + p.days + ",\"iv\":" + p.interval + ",\"dur\":" + String(p.dur) + ",\"du\":" + p.durUnit + ",\"ev\":" + p.every + ",\"evu\":" + p.everyUnit + ",\"until\":\"" + (p.until == NO_START ? String("") : hm(p.until)) + "\",\"name\":" + jstr(p.name) + ",\"st\":[";
    for (int k = 0; k < 4; k++) { if (k) j += ","; j += p.starts[k] == NO_START ? String("\"\"") : "\"" + hm(p.starts[k]) + "\""; }
    j += "]}";
  }
  j += "],\"l\":[";
  for (int i = 0; i < 2; i++) {
    const LightProg& p = cfg.l[i]; if (i) j += ",";
    j += "{\"en\":" + String(p.en) + ",\"days\":" + p.days + ",\"on\":\"" + hm(p.on) + "\",\"off\":\"" + hm(p.off) + "\",\"lvl\":" + p.level + ",\"ramp\":" + p.ramp + ",\"use\":" + p.useFor + ",\"for\":" + p.onFor + ",\"fu\":" + p.forUnit + ",\"ev\":" + p.every + ",\"evu\":" + p.everyUnit + ",\"name\":" + jstr(p.name) + "}";
  }
  updateSun();
  j += "],\"sun\":" + String(sunMode) + ",\"zip\":" + jstr(sunZip.c_str()) + ",\"place\":" + jstr(sunPlace.c_str()) + ",\"sunMsg\":" + jstr(sunMsg.c_str());
  j += ",\"rise\":\"" + (sunRise >= 0 ? hm(sunRise) : String("")) + "\",\"set\":\"" + (sunSet >= 0 ? hm(sunSet) : String("")) + "\"";
  j += ",\"tank\":" + String(cfg.tankMl) + ",\"flow\":" + cfg.flowMlMin + ",\"evap\":" + cfg.evapMlDay + ",\"evapRun\":" + evapRunMlH + ",\"low\":" + cfg.lowPct;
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
  String j = "{\"name\":" + jstr(towerName.c_str()) + ",\"host\":" + jstr(hostId.c_str()) + ",\"tv\":" + String(tv ? 1 : 0) + ",\"now\":" + String((uint32_t)now) + ",\"fw\":" + jstr(FW_VERSION);
  if (tv) { tm t = localNow(); char b[40]; strftime(b, 40, "%a %b %d  %H:%M", &t); j += ",\"clock\":\"" + String(b) + "\""; }
  uint32_t ranMs = (uint32_t)(millis() - pumpStartMs);
  uint32_t left = pumpOn ? (pumpDurMs - (ranMs < pumpDurMs ? ranMs : pumpDurMs)) / 1000 + 1 : 0;
  j += ",\"pumpPctNow\":" + String(pumpOn ? (softStarting ? 100 : pumpRunPct) : 0) + ",\"pump\":" + String(pumpOn ? 1 : 0) + ",\"left\":" + left + ",\"why\":" + jstr(pumpWhy.c_str());
  j += ",\"light\":" + String(lightNow, 1) + ",\"sched\":" + String(scheduledLight(), 1) + ",\"manual\":" + String(manualMode ? 1 : 0) + ",\"man\":" + manualLevel + ",\"manKeep\":" + handEnd.keep + ",\"manEnd\":" + handEnd.until + ",\"manKind\":" + handEnd.kind + ",\"manOff\":" + localOffMin(handEnd.until) + ",\"prev\":" + previewLevel + ",\"duty\":" + String(lightDutyPct, 1);
  j += ",\"sunOn\":" + String(cfg.l[0].en && sunActive() ? 1 : 0) + ",\"rise\":\"" + (sunRise >= 0 ? hm(sunRise) : String("")) + "\",\"set\":\"" + (sunSet >= 0 ? hm(sunSet) : String("")) + "\"";
  float use = dailyUseMl();
  j += ",\"ml\":" + String((int)tankNowMl()) + ",\"pct\":" + String(tankPct(), 1) + ",\"daysLeft\":" + String(use > 0 ? tankNowMl() / use : 999, 1) + ",\"use\":" + String((int)use);
  String nn; uint32_t nd = 0; time_t nw = nextWater(nn, nd);
  j += ",\"next\":" + String((uint32_t)nw) + ",\"nextName\":" + jstr(nn.c_str()) + ",\"nextDur\":" + nd;
  long fertIn = 0; bool flushNext = cfg.flushEvery && (tank.fedCount % cfg.flushEvery) == (uint16_t)(cfg.flushEvery - 1);
  if (cfg.fertEn) fertIn = tank.lastFed ? ((long)tank.lastFed + (long)cfg.fertDays * 86400L - (long)now) : 0;
  j += ",\"fertIn\":" + String(fertIn) + ",\"flushNext\":" + String(flushNext ? 1 : 0) + ",\"lastFed\":" + tank.lastFed + ",\"lastRefill\":" + tank.lastRefill;
  j += ",\"fwAvail\":" + String(fwLatest.length() && fwLatest != FW_VERSION ? 1 : 0) + ",\"fwLatest\":" + jstr(fwLatest.c_str()) + ",\"fwBusy\":" + String(fwBusy || fwPendingUrl.length() ? 1 : 0) + ",\"fwMsg\":" + jstr(fwMsg.c_str());
  j += ",\"sta\":" + String(staOK ? 1 : 0) + ",\"ip\":\"" + (staOK ? WiFi.localIP().toString() : String("")) + "\"";
  // journal: the page loads it from /api/log when logSeq changes; the short in-memory list is sent only without storage
  j += ",\"jfs\":" + String(logFs ? 1 : 0) + ",\"logSeq\":" + logSeq + ",\"logPct\":" + String(logUsedPct, 1) + ",\"logMsg\":" + jstr(logFsMsg.c_str());
  if (tv) j += ",\"off\":" + String(localOffMin(now));
  j += ",\"log\":[";
  if (!logFs) for (int i = 0; i < logN; i++) {
    int idx = (logHead - 1 - i + 24) % 24; if (i) j += ",";
    j += "[" + String(logBuf[idx].t) + "," + jstr(logBuf[idx].m) + "]";
  }
  return j + "]}";
}
// months that have a journal file, newest first: {"fs":1,"pct":1.2,"msg":"","months":[["2026-12",12345],...]}
void sendLogMonths() {
  String j = "{\"fs\":" + String(logFs ? 1 : 0) + ",\"pct\":" + String(logUsedPct, 1) + ",\"msg\":" + jstr(logFsMsg.c_str()) + ",\"months\":[";
  std::vector<std::pair<String, uint32_t>> mo;
  if (logFs) {
    File d = LittleFS.open("/log");
    if (d && d.isDirectory()) for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      String nm = f.name(); int sl = nm.lastIndexOf('/'); if (sl >= 0) nm = nm.substring(sl + 1);
      if (nm.length() == 11 && nm.endsWith(".txt")) mo.push_back({ nm.substring(0, 7), (uint32_t)f.size() });
      f.close();
    }
  }
  std::sort(mo.begin(), mo.end(), [](const std::pair<String, uint32_t>& x, const std::pair<String, uint32_t>& y) { return x.first > y.first; });
  for (size_t a = 0; a < mo.size(); a++) { if (a) j += ","; j += "[\"" + mo[a].first + "\"," + mo[a].second + "]"; }
  sendJ(j + "]}");
}
// one month of the journal: {"m":"2026-12","e":[[utc seconds, tower time zone offset in minutes, "text"],...],"p":[...]}
// "p" holds entries made since start that are waiting for the clock to be set. Sent in pieces so a long month stays light on memory.
void sendLogMonth() {
  String m = server.arg("m");
  bool ok = m.length() == 7 && m[4] == '-'; for (int i = 0; i < 7 && ok; i++) if (i != 4 && !isdigit((unsigned char)m[i])) ok = false;
  if (!ok) { server.send(400, "text/plain", "bad month"); return; }
  server.sendHeader("Access-Control-Allow-Origin", "*"); server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN); server.send(200, "application/json", "");
  String buf = "{\"m\":\"" + m + "\",\"e\":["; bool first = true;
  String path = "/log/" + m + ".txt";
  if (logFs && LittleFS.exists(path)) {
    File f = LittleFS.open(path, FILE_READ);
    while (f && f.available()) {
      String line = f.readStringUntil('\n'); int tab = line.indexOf('\t'); if (tab < 1) continue;
      uint32_t t = strtoul(line.c_str(), nullptr, 10); if (!t) continue;
      if (!first) buf += ","; first = false;
      buf += "[" + String(t) + "," + String(localOffMin(t)) + "," + jstr(line.c_str() + tab + 1) + "]";
      if (buf.length() > 1400) { server.sendContent(buf); buf = ""; }
    }
    if (f) f.close();
  }
  buf += "],\"p\":[";
  for (int i = 0; i < logPendN; i++) { if (i) buf += ","; buf += jstr(logPend[i].m.c_str()); }
  server.sendContent(buf + "]}"); server.sendContent("");
}

// ------------------------------------------------------------------ web handlers
void sendJ(const String& s) { server.sendHeader("Access-Control-Allow-Origin", "*"); server.sendHeader("Cache-Control", "no-store"); server.send(200, "application/json", s); }
void sendState() { sendJ(stateJson()); }
void handleSave() {
  Config before = cfg; uint16_t evRunBefore = evapRunMlH; uint8_t sunBefore = sunMode; float latBefore = sunLat, lonBefore = sunLon;
  tm today = localNow(); int32_t dn = timeValid() ? dayNum(today) : 0;
  for (int i = 0; i < 3; i++) {
    String p = "w" + String(i); if (!server.hasArg(p + "en") || followW.length()) continue;
    WaterProg& w = cfg.w[i];
    uint8_t oldMode = w.mode, oldIv = w.interval;
    w.en = server.arg(p + "en") == "1"; w.mode = server.arg(p + "mode").toInt() ? 1 : 0;
    w.days = server.arg(p + "days").toInt() & 0x7F; w.interval = constrain(server.arg(p + "iv").toInt(), 1, 30);
    uint8_t du = constrain(server.arg(p + "du").toInt(), 0, 2);      // run length: number + unit (seconds / minutes / hours)
    uint32_t mult = unitSecs(du), v = (uint32_t)max(1L, server.arg(p + "dur").toInt());
    w.durUnit = du; w.dur = v > PUMP_MAX_S / mult ? PUMP_MAX_S / mult * mult : v * mult;
    for (int k = 0; k < 4; k++) w.starts[k] = parseHM(server.arg(p + "s" + k));
    w.everyUnit = server.arg(p + "evu").toInt() == U_MIN ? U_MIN : U_HOUR;          // repeat every N minutes / hours
    w.every = server.arg(p + "rep") == "1" ? constrain(server.arg(p + "ev").toInt() * (long)(unitSecs(w.everyUnit) / 60), 1L, 1440L) : 0;
    w.until = parseHM(server.arg(p + "until"));
    if (w.every && w.starts[0] == NO_START) for (int k = 1; k < 4; k++) if (w.starts[k] != NO_START) { w.starts[0] = w.starts[k]; break; }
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
    l.useFor = server.arg(p + "use") == "1";                                       // off time, or "on for" N minutes / hours
    l.forUnit = server.arg(p + "fu").toInt() == U_MIN ? U_MIN : U_HOUR;
    if (server.hasArg(p + "for")) l.onFor = constrain(server.arg(p + "for").toInt() * (long)(unitSecs(l.forUnit) / 60), 1L, 1440L);
    l.everyUnit = server.arg(p + "evu").toInt() == U_MIN ? U_MIN : U_HOUR;         // repeat every N minutes / hours
    l.every = server.arg(p + "rep") == "1" ? constrain(server.arg(p + "ev").toInt() * (long)(unitSecs(l.everyUnit) / 60), 1L, 1440L) : 0;
    cleanName(l.name, server.arg(p + "name"), "Lights");
    if (i == 0 && server.hasArg("l0sun")) {                                       // follow the sun: on at sunrise, off at sunset
      uint8_t was = sunMode; String oldPlace = sunPlace;
      String zip = server.arg("l0zip"); zip.trim();
      bool zipOk = zip.length() == 5; for (unsigned k = 0; k < zip.length(); k++) if (zip[k] < '0' || zip[k] > '9') zipOk = false;
      sunMode = server.arg("l0sun") == "1";
      if (zip.length() && !zipOk) sunMsg = "A ZIP code is 5 digits";
      else if (zipOk && (zip != sunZip || !sunLocOK())) zipLookup(zip);
      if (sunMode && !sunLocOK() && !zip.length()) sunMsg = "Enter a ZIP code so the tower knows where your sun is";
      saveSun();
      if (was != sunMode) addLog(sunMode ? (sunPlace.length() ? String("Lights follow the sun (") + sunPlace + ")" : String("Lights follow the sun")) : String("Lights back on clock times"));
      else if (sunPlace != oldPlace && sunPlace.length()) addLog("Sun location: " + sunPlace);
    }
  }
  cfg.l[1].en = 0;                                       // single master schedule
  if (server.hasArg("tank")) {
    cfg.tankMl = constrain(server.arg("tank").toInt(), 100, 100000); cfg.flowMlMin = constrain(server.arg("flow").toInt(), 50, 20000);
    cfg.evapMlDay = constrain(server.arg("evap").toInt(), 0, 5000);
    if (server.hasArg("evapRun")) { evapRunMlH = constrain(server.arg("evapRun").toInt(), 0, 5000); prefs.putUShort("evapRunH", evapRunMlH); }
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
  saveCfg(); saveTank(); lastMinuteKey = -1;
  bool lightChanged = memcmp(&before.l[0], &cfg.l[0], sizeof cfg.l[0]) || sunBefore != sunMode || latBefore != sunLat || lonBefore != sunLon;
  bool tzChanged = strcmp(before.tz, cfg.tz); if (tzChanged) sunDay = -1;
  if (lightSaved) previewLevel = -1;                     // saving ends the preview
  // A changed light schedule, or the Light tab's own Save button (l0go), puts the lights back on the schedule. Saving
  // something else (rain, care, time zone) leaves a by-hand setting alone.
  if (manualMode && lightSaved && (lightChanged || server.arg("l0go") == "1")) setManual(false, -1);
  else if (manualMode && tzChanged) handPlan(handEnd.keep);
  String what; auto part = [&](const char* s) { if (what.length()) what += ", "; what += s; };
  if (memcmp(before.w, cfg.w, sizeof cfg.w)) part("rain programs");
  if (memcmp(&before.l[0], &cfg.l[0], sizeof cfg.l[0])) part("light schedule");
  if (before.tankMl != cfg.tankMl || before.flowMlMin != cfg.flowMlMin || before.evapMlDay != cfg.evapMlDay || evRunBefore != evapRunMlH || before.lowPct != cfg.lowPct) part("reservoir");
  if (before.fertEn != cfg.fertEn || before.fertDays != cfg.fertDays || before.flushEvery != cfg.flushEvery) part("feeding");
  if (tzChanged) part("time zone");
  addLog(what.length() ? "Settings saved: " + what : String("Settings saved (no changes)"));
  sendJ(configJson());
}

// ------------------------------------------------------------------ multi-tower
String schedText() {                       // compact schedule export another tower can copy
  String t;
  for (int i = 0; i < 3; i++) { const WaterProg& p = cfg.w[i]; char b[128];
    snprintf(b, sizeof b, "W %d %d %d %d %d %lu %ld %u %u %u %u %d %u %u %d|%s\n", i, p.en, p.mode, p.days, p.interval, (unsigned long)p.dur, (long)p.anchor,
             p.starts[0], p.starts[1], p.starts[2], p.starts[3], p.durUnit, p.every, p.until, p.everyUnit, p.name); t += b; }   // new fields go last so older towers still read the line
  for (int i = 0; i < 2; i++) { const LightProg& p = cfg.l[i]; char b[160];
    snprintf(b, sizeof b, "L %d %d %d %u %u %d %d %d %u %d %u %d %d %.4f %.4f|%s\n", i, p.en, p.days, p.on, p.off, p.level, p.ramp,
             p.useFor, p.onFor, p.forUnit, p.every, p.everyUnit, i == 0 ? sunMode : 0, sunLat, sunLon, p.name); t += b; }   // sun fields last: older towers ignore them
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
  bool changed = false, sunChanged = false; String st; Config before = cfg;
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
        int i, en, mode, days, iv, du = U_SEC, evu = U_HOUR; unsigned long dur; long anchor; unsigned s0, s1, s2, s3, ev = 0, until = NO_START;
        if (sscanf(line.c_str(), "W %d %d %d %d %d %lu %ld %u %u %u %u %d %u %u %d", &i, &en, &mode, &days, &iv, &dur, &anchor, &s0, &s1, &s2, &s3, &du, &ev, &until, &evu) >= 11 && i >= 0 && i < 3) {
          WaterProg& p = cfg.w[i]; p.en = en; p.mode = mode; p.days = days; p.interval = iv; p.dur = dur; p.durUnit = du >= 0 && du <= 2 ? du : U_SEC; p.anchor = anchor;
          p.every = ev <= 1440 ? ev : 0; p.until = until; p.everyUnit = evu == U_MIN ? U_MIN : U_HOUR;
          p.starts[0] = s0; p.starts[1] = s1; p.starts[2] = s2; p.starts[3] = s3; strncpy(p.name, nm.c_str(), 19); p.name[19] = 0; changed = true;
        }
      }
      if (part == 1 && line[0] == 'L') {
        int i, en, days, lvl, ramp, use = 0, fu = U_HOUR, evu = U_HOUR, sun = -1; unsigned on, off, onFor = 720, ev = 0; float sla = 0, slo = 0;
        int got = sscanf(line.c_str(), "L %d %d %d %u %u %d %d %d %u %d %u %d %d %f %f", &i, &en, &days, &on, &off, &lvl, &ramp, &use, &onFor, &fu, &ev, &evu, &sun, &sla, &slo);
        if (got >= 13 && i == 0) {                     // the other tower follows the sun: copy that, and its location if we have none
          bool locNew = got >= 15 && !(sla == 0 && slo == 0) && !sunLocOK();
          if ((uint8_t)(sun == 1) != sunMode || locNew) {
            sunMode = sun == 1; if (locNew) { sunLat = sla; sunLon = slo; sunPlace = "same as " + peerName(h); sunZip = ""; }
            sunChanged = true; saveSun(); addLog(sunMode ? "Lights follow the sun, copied from " + peerName(h) : "Lights back on clock times, copied from " + peerName(h));
          }
        }
        if (got >= 7 && i >= 0 && i < 2) {
          LightProg& p = cfg.l[i]; p.en = en; p.days = days; p.on = on; p.off = off; p.level = lvl; p.ramp = ramp;
          p.useFor = use ? 1 : 0; p.onFor = onFor >= 1 && onFor <= 1440 ? onFor : 720; p.forUnit = fu == U_MIN ? U_MIN : U_HOUR;
          p.every = ev <= 1440 ? ev : 0; p.everyUnit = evu == U_MIN ? U_MIN : U_HOUR;
          strncpy(p.name, nm.c_str(), 19); p.name[19] = 0; changed = true;
        }
      }
    }
    if (st.length()) st += "; ";
    st += String(part == 0 ? "rain" : "light") + " copied from " + peerName(h);
  }
  if (changed && memcmp(&before, &cfg, sizeof cfg)) {           // save and note it only when the copy actually changed something
    saveCfg(); lastMinuteKey = -1;
    String what;
    if (memcmp(before.w, cfg.w, sizeof cfg.w)) what = "rain programs copied from " + peerName(followW);
    if (memcmp(before.l, cfg.l, sizeof cfg.l)) { if (what.length()) what += ", "; what += "light schedule copied from " + peerName(followL); }
    if (what.length()) { what[0] = toupper(what[0]); addLog(what); }
  }
  if (manualMode && (sunChanged || memcmp(before.l, cfg.l, sizeof cfg.l))) handPlan(handEnd.keep);   // the next light time may have moved
  syncStatus = st;
}
String towersJson() {
  String j = "[{\"name\":" + jstr(towerName.c_str()) + ",\"host\":" + jstr(hostId.c_str()) + ",\"ip\":\"" + (staOK ? WiFi.localIP().toString() : String("192.168.4.1")) + "\",\"self\":1}";
  for (int i = 0; i < peerN; i++) j += ",{\"name\":" + jstr(peers[i].name.c_str()) + ",\"host\":" + jstr(peers[i].host.c_str()) + ",\"ip\":\"" + peers[i].ip + "\",\"self\":0}";
  return j + "]";
}

// ------------------------------------------------------------------ one-tap firmware updates (GitHub Releases)
String jsonStr(const String& b, const String& key, int from) {      // tiny JSON string-field reader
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
  server.on("/", []() {                             // never cached, so the phone always shows the page that matches this firmware
    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate"); server.sendHeader("Pragma", "no-cache");
    if PAGE_IF (pageGzFresh()) {
      server.sendHeader("Content-Encoding", "gzip");
      server.send_P(200, "text/html", (PGM_P)PAGE_GZ, sizeof PAGE_GZ);
    } else server.send_P(200, "text/html", PAGE);
  });
  server.on("/api/state", sendState);
  server.on("/api/config", []() { sendJ(configJson()); });
  server.on("/api/logmonths", sendLogMonths);
  server.on("/api/log", sendLogMonth);
  server.on("/api/save", HTTP_POST, handleSave);
  server.on("/api/pump", []() { long s = server.arg("s").toInt(); if (s > 0) pumpStart((uint32_t)s, "Hand watering"); sendState(); });
  server.on("/api/stop", []() { pumpStop(true); sendState(); });
  server.on("/api/light", []() {                     // ?mode=schedule | ?mode=manual[&v=0..100][&keep=0|1] | ?v=0..100 (by hand)
    if (server.arg("mode") == "schedule") setManual(false, -1);
    else setManual(true, server.hasArg("v") ? server.arg("v").toInt() : -1, server.hasArg("keep") ? server.arg("keep") == "1" : -1);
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
    if (!fwCheck() && !fwUrl.length()) { sendJ("{\"ok\":0}"); return; }      // always look up the newest build first
    fwPendingUrl = fwUrl; fwMsg = "Downloading " + fwLatest + "..."; sendJ("{\"ok\":1}");
  });
  server.on("/api/appass", HTTP_POST, []() {
    String p = server.arg("p");
    if (p.length() < 8 || p.length() > 63) { sendJ("{\"ok\":0}"); return; }
    prefs.putString("appass", p); addLog("Tower password changed, restarting"); sendJ("{\"ok\":1}"); delay(500); ESP.restart();
  });
  server.on("/api/test", []() {                       // troubleshooting: plain on/off, no schedules, no fades
    String dev = server.arg("dev"); bool on = server.arg("on") == "1";
    if (dev == "pump") {
      uint8_t p = server.hasArg("p") ? constrain(server.arg("p").toInt(), 10, 100) : 100;
      if (on) { if (!pumpOn) pumpStartP(60, "Test", p, false); else { pumpRunPct = p; if (!softStarting) pumpDuty(p); } }
      else pumpStop(true);
    }
    if (dev == "light") {
      setManual(true, server.hasArg("v") ? server.arg("v").toInt() : (on ? 100 : 0));        // same as setting them by hand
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
    saveCal(); addLog(server.arg("clear") == "1" ? "Pump height readings cleared" : "Pump height reading saved"); sendJ(configJson());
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
    addLog("Home Wi-Fi set to " + ns + ", restarting"); sendJ("{\"ok\":1}"); delay(500); ESP.restart();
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
  loadAll(); loadPumpCfg(); loadSun();
  setenv("TZ", cfg.tz, 1); tzset();
  mountLog(prefs);
  { String prevFw = prefs.getString("lastFw", "");
    if (prevFw != FW_VERSION) { prefs.putString("lastFw", FW_VERSION); if (prevFw.length()) addLog("Firmware updated from " + prevFw + " to " + FW_VERSION); }
    addLog("Started after " + bootReason() + " (firmware " + FW_VERSION + ")"); }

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
  ArduinoOTA.onStart([]() { addLog("Arduino IDE update started"); pumpDuty(0); pumpOn = false; outputLight(0); setRGB(30, 0, 30); });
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

  if (logPendN && timeValid()) flushPendingLog();
  if (logFs && ms - lastLogInfoMs >= 3600000UL) logInfo();          // how full the journal storage is, once an hour
  if (ms - lastEvapMs >= 60000) applyEvap();                        // evaporation, once a minute (idle or running rate)
  if (ms - lastSaveMs >= 15UL * 60 * 1000) saveTank();

  if (previewLevel >= 0 && (int32_t)(ms - previewUntilMs) >= 0) previewLevel = -1;
  static uint32_t lastLight = 0;
  if (ms - lastLight >= 200) {                                      // smooth glide toward the target
    lastLight = ms;
    if (manualMode && !handEnd.keep && timeValid()) {               // by hand: hand back to the schedule when its next change comes
      uint32_t now = time(nullptr);
      if (handEnd.kind == HE_NOCLOCK) { handPlan(0); addLog("Lights stay as set by hand, " + handWhen()); }
      else if (handEnd.until && now >= handEnd.until)
        setManual(false, -1, -1, now - handEnd.until > 120 ? "Lights on schedule: by-hand time ended while the power was off"
                                                           : "Lights back on the schedule by themselves");
    }
    bool hand = previewLevel >= 0 || manualMode;
    float target = previewLevel >= 0 ? previewLevel : manualMode ? manualLevel : scheduledLight();
    float step = hand ? 100.0f : 2.0f;                              // by hand: jump; schedule: glide 2 % per 200 ms
    float next = fabsf(target - lightNow) <= step ? target : lightNow + (target > lightNow ? step : -step);
    if (next != lightNow) outputLight(next);
    // journal: lights on / off and brightness changes. Schedule changes are noted right away; by-hand changes once the
    // slider has been still for 3 s, so dragging it doesn't fill the journal. Previews while editing aren't noted.
    static int16_t loggedLv = -1, seenLv = -1; static uint32_t seenMs = 0;
    if (previewLevel < 0 && (manualMode || timeValid())) {
      int16_t lv = target <= 0.5f ? 0 : manualMode ? manualLevel : cfg.l[0].level;
      if (lv != seenLv) { seenLv = lv; seenMs = ms; }
      if (lv != loggedLv && (!manualMode || ms - seenMs >= 3000)) {
        String src = manualMode ? "by hand" : "schedule";
        if (loggedLv < 0) addLog(lv ? "Lights on at start (" + src + ", " + lv + "%)" : "Lights off at start (" + src + ")");
        else if (!lv) addLog("Lights off (" + src + ")");
        else if (!loggedLv) addLog("Lights on (" + src + ", " + lv + "%)");
        else addLog("Lights at " + String(lv) + "% (" + src + ")");
        loggedLv = lv;
      }
    }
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
