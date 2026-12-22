/* =====================================================================
   advance7_lvgl.ino  -  Weather Station V2.20, LVGL edition
   CrowPanel Advance 7.0" (DIS02170A) V1.4/V1.5  -  ESP32-S3, 800x480, GT911
   ---------------------------------------------------------------------
   A parallel rebuild of the Rev 1.50 firmware on LVGL 8.4. The drawing
   layer is new; everything else is carried over VERBATIM from Rev 1.50:
   Open-Meteo fetch + parsing, WMO code mapping, the 25-band temperature
   colour scale, Govee H5074 BLE, Wi-Fi + reconnect, NTP, the PCF8563
   battery-backed RTC, zip/location persistence, brightness + auto-dim.

   All six screens are here: main, Settings, Info, Wi-Fi setup, Location
   and Day detail. The Wi-Fi page uses LVGL's own keyboard widget in place
   of the hand-built one in Rev 1.50.

   REVISIONS
     2.0  First complete LVGL build. All six screens, continuous 0-100%
          brightness, network work moved off the UI thread.
     2.1  Today's sunrise / sunset on the main card, sharing the bottom
          line with the condition. Low moved left of the icon and high to
          the right. INTERNET / OUTDOOR renamed REGIONAL FORECAST and
          OUTDOOR SENSOR, humidity on its own line. Gear moved to the top
          right. Labels that change text are pinned to fixed boxes so the
          panel does not tear under them, and a Wi-Fi scan now waits for
          the page to finish painting before it seizes the radio.
     2.2  Fixed the condition label clipping its status messages: the box
          was sized for weather conditions (13 characters at most) but the
          same label also shows "No Wi-Fi Set Up - See Settings". It now
          widens for those and narrows again once weather arrives.
     2.3  Full-screen LVGL draw buffer in PSRAM, so a large update is
          composed off-screen instead of crawling down the panel. Sunrise /
          Sunset captions hidden until there are times to caption, and
          moved down closer to them.
     2.4  full_refresh on, so a multi-label update reaches the panel as one
          finished frame rather than several partial ones. High and low
          moved back in toward the icon - lining them up with the sun times
          had pushed them against the big readings.
     2.5  Boot timing marks. Something intermittently costs ~72 s between
          the Wi-Fi connect and the end of setup, and the code between
          those two points does not explain it - so each step now prints
          its own millis(). (It turned out to be the serial monitor, not
          the board: 70 s of wall clock, 54 ms of millis().)
     2.6  Faster, steadier time to first data. setup() no longer blocks on
          the Wi-Fi association (0.8-5 s of pure variance that BLE, the
          first scan and the first fetch were all queued behind), and the
          first weather fetch now runs ahead of the first Govee scan.
     2.7  Bigger day and date, sized to the room beside the clock: day 48
          and date 32 on most days (were 40 / 28). A long name steps down
          at 10:00 and back up at 1:00 - Wednesday 44 then 32, Thursday
          and Saturday 48 then 40/44. Also fixes "Wednesday" running into
          the clock between 10:00 and 12:59. New file: font_day_44.c.
     2.8  The first Govee scan now waits for the first weather fetch. In
          2.6/2.7 BLE was ready (~1.8 s) before Wi-Fi joined, so the scan
          always started first and held the fetch for 1-6 s depending on
          when the sensor broadcast - the "no pattern" slow start. Scans
          anyway after 12 s with no network. "WiFi connected" now reported
          from the UI thread (it was printed late), and the weather and
          sensor arrivals carry millis() stamps.
     2.9  Idle return: any page other than the main screen goes back to it
          after IDLE_HOME_MIN (5) minutes without a touch.
     2.10 (two-point-ten) Forecast cards ignore taps until there is weather
          to show. A touch in the first seconds after power-on used to open
          an empty day page that never filled in.
     2.11 Outdoor sensor misses fixed. The BLE library passed on only the
          first packet a device sent per scan, and the H5074 sends three
          kinds - only one with data. Every packet now reaches the callback,
          and the scan ends the moment the data packet arrives.
     2.12 (two-point-twelve) Second (indoor) sensor: set GOVEE_MAC_IN and
          the main card shows OUTDOOR then INDOOR, 10 s each. Reads H5074,
          H5072/H5075 and the H5100-H5108/H5174/H5177 family. Until the
          indoor sensor is set up and heard, the first few scans list every
          Govee nearby (Serial + Settings), ending with a line to paste in.
          A sensor silent for 15 min shows "--" and leaves the rotation. The
          sensor reading no longer waits for the internet weather to show.
     2.13 Snow on the day page. When a day has snow in its forecast, the
          Rain Chance tile takes turns with Snow Chance and the snowfall
          total, DAY_SWAP_MS (5 s) each, the likelier one first. Open-Meteo's
          chance of precipitation covers any kind, so on those days it is
          split hour by hour into a rain chance and a snow chance, using the
          model's own rain and snow amounts for each hour (or the temperature
          when it has nothing falling). The main screen's day card shows the
          likelier of the two, so a snow day reads "Snow 80%" in ice blue.
     2.14 Diagnostics page (Settings > Diagnostics). Status at a glance -
          uptime, why it last restarted, crashes since power-on, Wi-Fi drops,
          weather errors, how often each sensor is heard, memory - beside a
          log of the last 40 events with times. The log is kept in memory
          that survives a crash or watchdog restart, so after one it shows
          what the board was doing when it happened. The Diagnostics button
          turns amber when a warning is logged that you haven't seen yet.
          Also a screen watchdog: if the screen stops responding for
          SCREEN_WDT_S (20 s) - the old freezes - the board restarts itself
          and logs it, instead of sitting frozen.
     2.15 Web page. On your home Wi-Fi, http://weather-xxxx.local (the name
          is on the Diagnostics page; the IP in Settings works too) shows
          the status, the event log, the last few hundred lines of serial
          output, and pictures of every screen. Capture All Screens draws
          each page off to the side and sends it - the board's own display
          doesn't change. Copy Report puts the lot on the clipboard.
          Read-only: nothing on the board can be changed from the page.
     2.16 Fixes from the first look at the screens and the report.
          Cold temperatures readable: the 30s-and-below colours (and 100+)
          were too dark to read on the cards - a low of 21 was dark indigo
          on navy. Each keeps its hue but is lifted to at least 3:1 against
          the card, colder going lighter so neighbours stay apart. Wind
          gusts only show when they're above the wind; a 0.00 total reads
          "Little Or None". Info: "Updated 1:15:29 PM, December 19" and the
          scale reads -1 To -5 ... -16 & Below (it said <-16, which missed
          -16 itself). Settings: the sensor reading lines are there from
          the first frame (they used to appear a second later, and were
          missing from pictures), sensor addresses in capitals like the
          Wi-Fi one, ZIP Code. Diagnostics: Screen Memory's peak is now
          measured here - LVGL's own counter drifted low ("6%, Peak 1%");
          Heard % isn't judged until 10 scans (67% after 3 was a false
          alarm); Crashes is now Bad Restarts (a low-voltage restart isn't
          a crash); a restart's details sit under it without times; and a
          restart during startup now says which step it was in.
          Web page: pictures wait for animations to finish (the Auto Dim
          switch was caught grey, mid-fade), a snow day is captured in its
          rain view and its snow view, click a picture to see it full size,
          and Download All saves every picture plus the report in one zip.
     2.17 Spacing, from the first full-size pictures. The page background is
          one flat colour: the old top-to-bottom shading can't be smooth in
          16-bit colour, and showed as bands with a hard edge across the
          middle of the screen (y 240, where red steps from 8 to 16).
          Settings: "Tap To Change" moved up beside "Location" - a long
          ZIP-and-town line had run to within 11 px of it; the Wi-Fi
          card's lines now sit level with the Device card's (they were 4 px
          lower, leaving the MAC 7 px off the bottom edge); the sensor
          lines show a degree sign ("41F" had none - the fonts do carry
          it). Diagnostics: the gaps between status groups are 2 px
          smaller, so the last row isn't crowding the bottom of its card
          (15 px clear now, as at the top). Day page: the six
          tiles line up with the right edge of the card above (they stopped
          2 px short) and the gaps between them are even, 11 px all round.
     2.18 Web page: Download All always takes new pictures. It used to zip
          whatever was already on the page, so a tab left open across a
          reflash sent pictures of the old firmware with a new report. The
          page also reloads itself when the board's firmware changes, is
          never served from the browser's cache, and says when its
          pictures were captured.
     2.19 The keyboard tray (Wi-Fi password) and the keypad panel (Set
          Location) in a darker shade of the page colour. They used the old
          PAL_BG, which comes out teal in 16-bit colour (8, 20, 24) - it was
          lost in the old gradient but showed against the flat page.
     2.20 A sensor scan listens up to 12 s, not 6. It still ends the moment
          every sensor is heard (1-2 s usually), so this only lengthens the
          misses. Over a night, one board missed 23% of its scans and the
          other 10%, almost all of them single misses between good ones -
          a short window that just didn't catch a packet - and the misses
          were spread evenly through the 5 minutes between weather fetches,
          so the fetch wasn't the cause.
     2.21 Why a weather fetch failed. "Can't Connect" (HTTP -1) covered three
          different failures - DNS lookup, TCP connect and TLS handshake - and
          the log couldn't say which. The server is now looked up before the
          request, so a failed lookup is caught and logged as "Weather Failed:
          DNS Lookup". (Core 3.0.2 doesn't catch one inside the request: it
          goes on to connect to 0.0.0.0, which reads as a TCP failure.) The
          first failure of a run files two lines under its warning: the stage
          that failed and how long it took - a TCP connect with no answer
          gives up at 5.0 s, a TLS handshake with no answer at 120 s - and the
          Wi-Fi signal, channel and last three bytes of the access point. Every
          failure prints one full line to Serial too: the error codes, the
          whole access point address, the DNS server, free memory and its
          largest block just before the attempt, and how long after the last
          sensor scan it began.
     2.22 Where a failed fetch broke, and which access point the board is on.
          When the weather server doesn't answer, or the DNS lookup fails,
          the board checks the path at once: the router, the cable modem's
          own page (192.168.100.1), a public server (1.1.1.1) and the
          weather server again - a plain connect to each, nothing sent. A
          third line under "Weather Failed" says where it broke: "No Answer
          Even From Router" is the board's own Wi-Fi link, "Modem OK,
          Internet Silent" is past the modem, and "All Answering A Moment
          Later" means it had already cleared. Serial gets each one's time.
          Wi-Fi now scans every channel and joins the strongest access point
          with the network's name (the core's default took the first one it
          heard), a line under each connect names the access point whenever
          it changes, and Diagnostics shows it beside the signal. Disconnect
          codes 6, 7 and 9 read "AP Forgot It" and 10 and 11 "AP Refused It"
          - both boards logged codes 6, 9 and 10 when the Wi-Fi dropped
          together at 3:54 PM on Dec 21.

   THREADING: loop() on core 1 owns LVGL, touch and the I2C bus. netTask()
   on core 0 owns everything that blocks - weather fetch, Govee BLE scan,
   zip lookup - and signals the UI with flags. The screen never waits for
   the network.

   Brightness is now one continuous 0-100% control, saved in flash, with
   separate day and night targets for the auto-dim schedule.

   FILES IN THIS SKETCH FOLDER
     advance7_lvgl.ino   this file
     lgfx_conf.h         the panel and touch config for this board (LovyanGFX)
     font_clock_180.c    custom Montserrat, ~130 px digits, for the clock
     font_temp_100.c     custom Montserrat, ~72 px digits + deg/F/C, for temps
     font_day_44.c       Montserrat 44, the day name when 48 is too wide (2.7)
   plus lv_conf.h in your Arduino libraries folder (see README.md).

   BUILD: core 3.0.2, LovyanGFX 1.1.16, lvgl 8.4.0 (with lv_conf.h from this repository),
   ESP32S3 Dev Module, 16MB, OPI PSRAM, Huge APP, USB CDC On Boot = Disabled.
   ===================================================================== */

#include <Wire.h>
#include <lvgl.h>
#include "lgfx_conf.h"

#include <WiFi.h>
#include <esp_wifi.h>                  // esp_wifi_scan_stop()
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <sys/time.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <Preferences.h>
#include <esp_system.h>                // esp_reset_reason()
#include <esp_timer.h>
#include <esp_task_wdt.h>              // the screen watchdog (2.14)
#include <esp_mac.h>                   // esp_read_mac(), for the web page's name
#include <WebServer.h>                 // the web page (2.15)
#include <ESPmDNS.h>                   // ...and its name.local address
#include <lwip/sockets.h>              // the path check's plain connects (2.22)
#include <errno.h>

/* custom fonts (font_clock_180.c / font_temp_100.c in this folder) */
LV_FONT_DECLARE(font_clock_180);
LV_FONT_DECLARE(font_temp_100);
LV_FONT_DECLARE(font_day_44);      // day name when 48 is too wide (font_day_44.c)

/* ========================= USER CONFIG ============================== */
const char* WIFI_SSID = "YOUR_WIFI_NAME";       // used only if nothing is saved in flash
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

/* The location used until you set one on the board (Settings > Location),
   which looks the ZIP code up and keeps it in flash. */
const char*  DEF_ZIP = "10001";           // New York, NY
const double DEF_LAT = 40.7484;
const double DEF_LON = -73.9967;
double g_lat = DEF_LAT;
double g_lon = DEF_LON;
char   g_zip[8]   = "10001";
char   g_place[48]= "New York, NY";
const bool   IMPERIAL = true;             // true = F / mph, false = C / km/h

/* Label over the web-sourced temperature. Empty = use the city from your
   saved location (NEW YORK). Anything else is used as-is. */
#define SRC_LABEL "REGIONAL FORECAST"

/* A page left open (day detail, Settings, Info, Wi-Fi, Location) goes back
   to the main screen after this many minutes without a touch. 0 = never. */
const uint32_t IDLE_HOME_MIN = 5;

/* Day page: on a day with snow in its forecast, the Rain Chance tile takes
   turns with Snow Chance, this long each. */
const uint32_t DAY_SWAP_MS = 5000;

/* Screen watchdog: if the screen stops responding for this long, the board
   restarts itself (and logs it) rather than sitting frozen. */
const uint32_t SCREEN_WDT_S = 20;

/* Web page: http://<name>.local on your home Wi-Fi - status, the event log,
   the serial output and pictures of every screen. Leave WEB_NAME "" for
   "weather-" plus the end of this board's MAC address, so two boards never
   clash; or give it your own (letters, digits and dashes). */
const bool   WEB_PAGE = true;
const char*  WEB_NAME = "";

/* When the weather server doesn't answer, the board checks the path to it at
   once (2.22): your router, then the cable modem's own page, then a public
   server, then the weather server again. "" skips that step. */
const char*  CHECK_MODEM_IP = "192.168.100.1";   // most cable modems answer here
const char*  CHECK_NET_IP   = "1.1.1.1";          // Cloudflare's public DNS, tried on port 443

const char*  BOARD_REV  = "DIS02170A  V1.4";
const char*  FW_VERSION = "Weather Station V2.22";

/* Outdoor sensor: its Bluetooth address, aa:bb:cc:dd:ee:ff (a phone Bluetooth
   scanner app shows it). Left "" the board takes the first Govee it hears -
   fine with just one nearby. Set it before adding an indoor sensor: while
   it's "", every Govee counts as the outdoor one. */
const char*  GOVEE_MAC    = "";

/* Indoor sensor. Leave it "" until you have its address: for its first few
   minutes after power-on the board lists every Govee it hears on Serial,
   then prints this line ready to paste in, and Settings shows the strongest
   one. Hold the new sensor next to the screen and the strongest is yours.
   Any of these models work: H5074, H5072, H5075, H5100-H5108, H5174, H5177. */
const char*  GOVEE_MAC_IN = "";

const uint32_t SENSOR_SWAP_MS  = 10000;           // main screen: outdoor, then indoor, every 10 s
const uint32_t SENSOR_STALE_MS = 15UL * 60000UL;  // not heard for 15 min -> "--", out of the rotation

const uint32_t GOVEE_SCAN_EVERY_MS = 60000;
volatile bool  bleReady = false;      // BLE stack is up (brought up by the network task)
const uint32_t GOVEE_SCAN_SECONDS  = 12;    // the longest a scan listens; it ends once every sensor is heard (6 until 2.20)

/* auto-dim: falls to the saved night brightness at NIGHT_HOUR, back at DAY_HOUR.
   Both percentages are editable on the Settings page and kept in flash.     */
const int NIGHT_HOUR = 20;    // 8 PM
const int DAY_HOUR   = 6;     // 6 AM
const int DEF_NIGHT_PCT = 0;  // first-run defaults only
const int DEF_DAY_PCT   = 100;
/* =================================================================== */

LGFX gfx;

// declared above the first function so auto-generated prototypes see it
enum WxType { WX_SUN, WX_PARTLY, WX_CLOUD, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM };

/* Types used in function signatures must also live up here (same reason):
   an LVGL icon slot, and a "big number + small unit" temperature readout. */
struct WxIconSlot  { lv_obj_t* cont; int size; lv_point_t pts[96]; int np; };
struct TempReadout { lv_obj_t *cont, *num, *unit; };
enum Page  { PG_MAIN, PG_SETTINGS, PG_INFO, PG_WIFI, PG_LOC, PG_DAY, PG_DIAG };

/* event log (2.14) - one line per event, kept in RTC memory */
const int LOG_N = 40, LOG_LEN = 41;
struct LogEntry { uint32_t utc; uint32_t up; uint16_t boot; uint8_t lvl; char msg[LOG_LEN]; };
struct LogStore {
  uint32_t magic;
  uint32_t head, count, seq, warnSeq, seenSeq;  // ring, events ever, newest warning, newest seen
  uint32_t boots, crashes, fwHash, lastUp;      // boot number, unexpected restarts since power-on
  uint8_t  crumbUi, crumbNet, page, crumbStart; // what each core was doing, for after a crash
  LogEntry e[LOG_N];
};

/* Everything the sketch prints goes through Out (2.15): on to the USB serial
   port exactly as before, and into a ring buffer the web page shows - the
   last 16 KB, a few hundred lines. Safe from any task. */
class TeeOut : public Print {
 public:
  void begin() {
    cap = 16384;
    ring = (char*)heap_caps_malloc(cap, MALLOC_CAP_SPIRAM);
    if (!ring) { cap = 4096; ring = (char*)malloc(cap); }
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* b, size_t len) override {
    Serial.write(b, len);
    size_t n = len;
    if (ring && n) {
      if (n > cap) { b += n - cap; n = cap; }       // only the tail fits
      portENTER_CRITICAL(&mux);
      size_t first = (n < cap - head) ? n : cap - head;
      memcpy(ring + head, b, first);
      memcpy(ring, b + first, n - first);
      head = (head + n) % cap;
      used = (used + n > cap) ? cap : used + n;
      portEXIT_CRITICAL(&mux);
    }
    return len;
  }
  /* the buffer, oldest first, copied into dst; returns the length */
  size_t snapshot(char* dst, size_t max) {
    if (!ring) return 0;
    portENTER_CRITICAL(&mux);
    size_t n = (used < max) ? used : max;
    size_t start = (head + cap - n) % cap;
    size_t first = (n < cap - start) ? n : cap - start;
    memcpy(dst, ring + start, first);
    memcpy(dst + first, ring, n - first);
    portEXIT_CRITICAL(&mux);
    return n;
  }
 private:
  char*  ring = nullptr;
  size_t cap = 0, head = 0, used = 0;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
};
TeeOut Out;
enum WMode { WM_SCAN, WM_LIST, WM_KEY, WM_CONN, WM_RESULT };
struct Net { char ssid[33]; int rssi; bool open; };

/* active Wi-Fi credentials: the network saved in flash overrides the defaults */
char g_ssid[33] = "";
char g_pass[65] = "";

/* ---- weather state (filled by fetchWeather, unchanged from Rev 1.50) ---- */
float curTemp = 0, curWind = 0;
int   curHum = 0, curCode = -1;
int   curIsDay = 1;
int   fcCode[3]; float fcHi[3], fcLo[3]; int fcWday[3];
int   fcPrec[3] = {-1, -1, -1};
float fcApHi[3], fcApLo[3];
float fcUv[3], fcPrecSum[3];
float fcWind[3], fcGust[3];
int   fcWindDir[3];
int   fcHum[3] = {-1,-1,-1};
long  fcDaylight[3];
/* rain vs snow (2.13). The chances are split out of the plain chance of
   precipitation by splitRainSnow(); -1 = not known. */
float fcRainSum[3], fcSnowSum[3];               // rain + showers (in / mm), snowfall (in / cm)
int   fcPrecRain[3] = {-1,-1,-1};
int   fcPrecSnow[3] = {-1,-1,-1};
bool  fcSnowy[3];                                // snow in this day's forecast
const float SNOW_TRACE = IMPERIAL ? 0.05f : 0.1f;   // less than this = "Little Or None"
char  fcRise[3][12], fcSet[3][12];
int   daySel = 0;
float todayHi = 0, todayLo = 0;
char  todayRise[12] = "", todaySet[12] = "";
bool  haveWeather = false;

/* ---- Govee sensors: [0] outdoor, [1] indoor. Written by the BLE callback (core 0) ---- */
const int SENS_OUT = 0, SENS_IN = 1;
float             sTemp[2]   = { NAN, NAN };       // display units
int               sHum[2]    = { -1, -1 };
int               sBatt[2]   = { -1, -1 };
volatile uint32_t sLastMs[2] = { 0, 0 };           // millis() of the last good reading
volatile bool     sHit[2]    = { false, false };   // heard during the current scan
volatile bool     g_discover = false;              // list unknown Govees during this scan
const uint32_t    DISCOVER_SCANS = 5;              // the first 5 scans after boot, ~5 min
uint32_t          g_scanCount = 0;
char              g_nearMac[18] = "";              // strongest unconfigured Govee heard
int               g_nearRssi = -999;
float             g_nearTemp = NAN;
BLEScan* pScan = nullptr;
uint32_t lastGoveeScanMs = 0;

/* an address the board can use: aa:bb:cc:dd:ee:ff, either case */
static bool macValid(const char* m) {
  if (strlen(m) != 17) return false;
  for (int i = 0; i < 17; i++)
    if (i % 3 == 2 ? m[i] != ':' : !isxdigit((unsigned char)m[i])) return false;
  return true;
}
/* an address in capitals, for showing next to the Wi-Fi MAC (2.16). Either
   case works in the code - BLEAddress reads both. Two buffers, so two
   calls can share one printf. */
static const char* macUp(const char* m) {
  static char b[2][18]; static int k = 0;
  k ^= 1;
  size_t i = 0;
  for (; m[i] && i < sizeof(b[k]) - 1; i++) b[k][i] = (char)toupper((unsigned char)m[i]);
  b[k][i] = 0;
  return b[k];
}

/* ---- timing / time ---- */
uint32_t lastClockMs = 0, lastWeatherMs = 0, lastWifiTry = 0;
uint32_t weatherInterval = 300000UL;
uint32_t lastWeatherOkMs = 0;
const uint32_t WEATHER_STALE_MS = 30UL * 60UL * 1000UL;
volatile bool firstWeather = true;   // written by the UI, read by the network task
bool syncedRedraw = false;

/* ---- UI thread <-> network task ----
   Everything under here is how the two threads talk. The network task
   never touches an LVGL object; it fetches, fills the globals, and raises
   a flag. The UI thread sees the flag and redraws. */
SemaphoreHandle_t g_dataMutex = nullptr;   // held while the weather globals are being written
volatile bool g_uiDirty     = false;       // network task: "weather/Govee globals changed"
volatile bool g_rtcSyncReq  = false;       // network task: "please write the RTC" (I2C is UI-only)
volatile bool g_netBusy     = false;       // network task is inside a scan or fetch right now
volatile bool g_locReq      = false;       // UI: "look up this zip"
volatile int  g_locResult   = 0;           // network task: 1 = found, -1 = not found
char   g_locReqZip[6] = "";
double g_locLat = 0, g_locLon = 0;
char   g_locPlace[48] = "";
int32_t g_tzoff = 0;
int32_t g_tzSaved = 0x7FFFFFFF;
bool    g_haveOffset = false;

/* ---- brightness: one continuous 0-100% control ----------------------
   The 0x30 micro takes a "dimness" byte: 0 = brightest, 244 = the dimmest
   it will go while still lit. Below that, an LVGL overlay darkens the
   pixels themselves. These two tables are Rev 1.50's seven hand-tuned
   levels; a percentage interpolates between them, so the feel of the
   range is unchanged - there are just no longer any steps.            */
uint8_t  blValues[] = {0, 16, 60, 120, 200, 244, 244};
uint8_t  blDimOpa[] = {0, 0,  0,   0,   0,   0,   165};
const int blCount = 7;
int      g_blPct    = DEF_DAY_PCT;   // brightness in use right now
int      g_dayPct   = DEF_DAY_PCT;   // auto-dim targets, saved in flash
int      g_nightPct = DEF_NIGHT_PCT;
bool     g_autoDim  = true;
int      dimPeriod  = -1;            // 0 = day, 1 = night

/* ---- page state ---- */
volatile Page curPage = PG_MAIN;      // read by the network task to stay off the radio
lv_obj_t* scrMain = nullptr;         // built once, kept alive
lv_obj_t* scrSub  = nullptr;         // Settings or Info, built on entry

const char* WDAY[]  = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
const char* WDS[]   = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
const char* MON[]   = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
const char* MONF[]  = {"January","February","March","April","May","June",
                       "July","August","September","October","November","December"};
char g_lastUpdate[40] = "";

int rssiToPct(int rssi) {
  if (rssi <= -100) return 0;
  if (rssi >= -50)  return 100;
  return 2 * (rssi + 100);
}

/* ===================================================================
   =================== DIAGNOSTICS: EVENT LOG (2.14) ==================
   ===================================================================
   The log lives in RTC memory, which a crash, a watchdog restart or the
   reset button leave alone. A power cut wipes it; the magic number tells
   the two apart. Everything else here counts from this boot.          */
RTC_NOINIT_ATTR LogStore g_log;
static portMUX_TYPE g_logMux = portMUX_INITIALIZER_UNLOCKED;
const uint32_t LOG_MAGIC = 0x57584C01;            // "WXL" + layout 1
volatile bool  g_logNoTime = false;               // an entry is waiting for the clock

/* breadcrumbs: what each core is doing right now */
enum CrumbUi  { CU_IDLE, CU_DRAW, CU_PAGE, CU_WEATHER };
enum CrumbNet { CN_IDLE, CN_FETCH, CN_SCAN, CN_ZIP, CN_BT };
const char* CRUMB_UI[]  = { "Idle", "Drawing", "Switching", "Updating" };
const char* CRUMB_NET[] = { "Idle", "Weather Fetch", "Sensor Scan", "ZIP Lookup", "Bluetooth Start" };
/* which step of setup() is running (2.16) - CS_RUN once it's done */
enum CrumbStart { CS_RUN, CS_WAKE, CS_CLOCK, CS_DISPLAY, CS_LVGL, CS_SCREEN, CS_WIFI, CS_NET };
const char* CRUMB_START[] = { "Running", "Panel Wake", "Clock Chip", "Display Start", "Graphics Start",
                              "First Screen", "Wi-Fi Start", "Network Start" };
const char* PAGE_NAME[] = { "Main", "Settings", "Info", "Wi-Fi", "Location", "Day", "Diagnostics" };

const char*       g_bootTxt = "Power On";           // why this boot happened
bool              g_bootBad = false;                // ...and whether that was a problem
volatile uint32_t g_wifiDrops = 0, g_wifiDropUtc = 0, g_wifiDownMs = 0;
volatile int      g_wifiReason = 0;                 // last reason the driver gave for a disconnect
volatile bool     g_wifiUp = false, g_wifiEverUp = false;
volatile uint32_t g_wxOkUtc = 0, g_wxFails = 0, g_wxErrUtc = 0;
char              g_wxErr[24] = "";                 // why the last weather fetch failed
char              g_wxD[3][LOG_LEN] = {"", "", ""}; // how it failed, for the event log (2.21, 2.22)
IPAddress         g_wxIpLast;                       // the weather server, from the last lookup that worked (2.22)
volatile uint32_t g_lastScanEndMs = 0;              // millis() when the last sensor scan ended (2.21)
volatile uint32_t g_scanTot[2] = {0, 0}, g_scanHeard[2] = {0, 0};
int               g_lvPeak = 0;                     // LVGL pool, highest % used

/* screen pictures for the web page (2.15) */
volatile bool g_shotWant = false;      // the next full frame goes to g_shotBuf, not the panel
bool          g_shotMode = false;      // a page is being built only to be photographed
bool          g_shotWifiKey = false;   // ...and for the Wi-Fi page, its password view
uint16_t*     g_shotBuf = nullptr;     // 800 x 480 RGB565, PSRAM
uint8_t*      g_rleBuf  = nullptr;     // the same, packed, after an 8-byte header
char          g_webName[32] = "weather";
bool          g_webUp = false;         // the name is being announced on the network

static uint32_t utcNow() { time_t t = time(nullptr); return t > 1700000000 ? (uint32_t)t : 0; }
static uint32_t upSecs() { return (uint32_t)(esp_timer_get_time() / 1000000LL); }

/* Add a line to the log. Safe from either core and from Wi-Fi's own task:
   the text is formatted first, then copied in under a spinlock. lvl 1 is a
   warning - amber on the page, and it lights up the Settings button. lvl 2
   is a detail of the line before it (2.16): shown under it, without a time. */
static void logEvent(uint8_t lvl, const char* fmt, ...) {
  char m[LOG_LEN];
  va_list ap; va_start(ap, fmt); vsnprintf(m, sizeof(m), fmt, ap); va_end(ap);
  uint32_t utc = utcNow(), up = upSecs();
  portENTER_CRITICAL(&g_logMux);
  LogEntry& e = g_log.e[g_log.head];
  e.utc = utc; e.up = up; e.boot = (uint16_t)g_log.boots; e.lvl = lvl;
  memcpy(e.msg, m, LOG_LEN);
  g_log.head = (g_log.head + 1) % LOG_N;
  if (g_log.count < (uint32_t)LOG_N) g_log.count++;
  g_log.seq++;
  if (lvl & 1) g_log.warnSeq = g_log.seq;
  if (!utc) g_logNoTime = true;
  portEXIT_CRITICAL(&g_logMux);
  Out.printf("[%6lu ms] LOG %s%s\n", (unsigned long)millis(), (lvl & 2) ? "  - " : (lvl & 1) ? "! " : "", m);
}
#define evInfo(...)   logEvent(0, __VA_ARGS__)
#define evWarn(...)   logEvent(1, __VA_ARGS__)
#define evDetail(...) logEvent(2, __VA_ARGS__)

/* The log as it's shown: newest first, but each line's details (lvl 2)
   straight after it, in the order they were logged. Fills g_logView and
   returns how many. For the UI thread only (the page and the web page). */
static LogEntry g_logView[LOG_N];
static int logOrdered() {
  static LogEntry c[LOG_N];                        // oldest first
  LogEntry* out = g_logView;
  portENTER_CRITICAL(&g_logMux);
  int n = (int)g_log.count;
  for (int k = 0; k < n; k++) c[k] = g_log.e[((int)g_log.head - n + k + 2 * LOG_N) % LOG_N];
  portEXIT_CRITICAL(&g_logMux);
  int o = 0;
  for (int k = n - 1; k >= 0; ) {
    int j = k;
    while (j > 0 && (c[j].lvl & 2)) j--;           // back to the line these belong to
    for (int m = j; m <= k; m++) out[o++] = c[m];
    k = j - 1;
  }
  return o;
}

/* LVGL's pool use now, and the highest seen (2.16). lv_mem_monitor's own
   max_used drifts low - frees subtract the block size, allocs add only what
   was asked for - so the peak is sampled here instead: every page build and
   every 10 s. */
static int lvMemSample() {
  lv_mem_monitor_t m; lv_mem_monitor(&m);
  if ((int)m.used_pct > g_lvPeak) g_lvPeak = (int)m.used_pct;
  return (int)m.used_pct;
}

/* a duration, short: "45s", "12m 30s", "3h 12m", "2d 4h" */
static void durTxt(uint32_t s, char* b, size_t n) {
  unsigned long v = s;
  if (v >= 86400UL)     snprintf(b, n, "%lud %luh", v / 86400UL, (v % 86400UL) / 3600UL);
  else if (v >= 3600UL) snprintf(b, n, "%luh %lum", v / 3600UL, (v % 3600UL) / 60UL);
  else if (v >= 60UL)   snprintf(b, n, "%lum %lus", v / 60UL, v % 60UL);
  else                  snprintf(b, n, "%lus", v);
}

/* local time of a UTC stamp: "10:42 AM" today, "Sat 10:42 AM" this week,
   "Dec 3" before that */
static void whenTxt(uint32_t utc, char* b, size_t n) {
  time_t lt = (time_t)utc + g_tzoff;    struct tm t;  gmtime_r(&lt, &t);
  time_t nl = time(nullptr) + g_tzoff;  struct tm tn; gmtime_r(&nl, &tn);
  int h = t.tm_hour % 12; if (h == 0) h = 12;
  const char* ap = (t.tm_hour < 12) ? "AM" : "PM";
  if (t.tm_year == tn.tm_year && t.tm_yday == tn.tm_yday)
    snprintf(b, n, "%d:%02d %s", h, t.tm_min, ap);
  else if ((long)(nl - lt) < 6L * 86400L)
    snprintf(b, n, "%s %d:%02d %s", WDS[t.tm_wday], h, t.tm_min, ap);
  else
    snprintf(b, n, "%s %d", MON[t.tm_mon], t.tm_mday);
}

/* the Wi-Fi driver's disconnect reason, in words */
static void wifiWhy(int r, char* b, size_t n) {
  const char* t = nullptr;
  switch (r) {
    case 200:           t = "No Signal";          break;   // the router's beacons stopped
    case 201:           t = "Network Not Found";  break;
    case 202:           t = "Password Rejected";  break;
    case 15: case 204:  t = "Handshake Failed";   break;   // wrong password, or a weak signal
    case 2:  case 4:    t = "Timed Out";          break;
    case 3:  case 8:    t = "Router Dropped It";  break;
    case 203: case 205: t = "Couldn't Join";      break;
    case 6: case 7: case 9: t = "AP Forgot It";   break;   // it no longer knew the board: restarted,
                                                            // or its settings re-applied (2.22)
    case 10: case 11:   t = "AP Refused It";      break;
  }
  if (t) snprintf(b, n, "%s", t); else snprintf(b, n, "Code %d", r);
}

/* The access point each connect landed on (2.22): taken from the connect
   event, logged under the "Connected" or "Back" line only when it isn't the
   one last named. Both events arrive on the same task. */
static uint8_t g_apNow[6], g_apChNow = 0, g_apShown[6];
static bool    g_apShownSet = false;

/* Wi-Fi events arrive on the driver's own task. Only a drop and the return
   are logged - never the reconnect attempts in between, which come every
   15 s for as long as the network is down. */
static void onWifiEvent(arduino_event_id_t ev, arduino_event_info_t info) {
  char w[24], d[16];
  if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    g_wifiReason = info.wifi_sta_disconnected.reason;
    if (g_wifiUp) {
      g_wifiUp = false;
      g_wifiDownMs = millis();
      if (curPage != PG_WIFI) {                 // the Wi-Fi page drops it on purpose
        g_wifiDrops = g_wifiDrops + 1;
        g_wifiDropUtc = utcNow();
        wifiWhy(g_wifiReason, w, sizeof(w));
        evWarn("Wi-Fi Lost: %s", w);
      }
    }
  } else if (ev == ARDUINO_EVENT_WIFI_STA_CONNECTED) {
    memcpy(g_apNow, info.wifi_sta_connected.bssid, 6);      // which access point (2.22)
    g_apChNow = info.wifi_sta_connected.channel;
  } else if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    int pct = rssiToPct(WiFi.RSSI());
    bool said = false;
    if (!g_wifiEverUp) {
      evInfo("Wi-Fi Connected In %lus, %d%%", (unsigned long)(millis() / 1000), pct);
      said = true;
    } else if (!g_wifiUp && curPage != PG_WIFI) {
      durTxt((millis() - g_wifiDownMs) / 1000, d, sizeof(d));
      evInfo("Wi-Fi Back After %s, %d%%", d, pct);
      said = true;
    }
    /* the access point, under that line, when it isn't the one last named */
    if (said && (!g_apShownSet || memcmp(g_apShown, g_apNow, 6) != 0)) {
      evDetail("On AP %02X:%02X:%02X, Ch %d", g_apNow[3], g_apNow[4], g_apNow[5], g_apChNow);
      memcpy(g_apShown, g_apNow, 6);
      g_apShownSet = true;
    }
    g_wifiUp = true;
    g_wifiEverUp = true;
  }
}

/* ===================================================================
   Everything from here to the "LVGL" banner is carried over verbatim
   from Rev 1.50 (hardware helpers, RTC, Govee, WMO, weather fetch,
   flash persistence).
   =================================================================== */
void backlight(uint8_t v) {
  Wire.beginTransmission(0x30);
  Wire.write(v);
  Wire.endTransmission();
}
bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}
const uint8_t RTC_ADDR = 0x51;
bool g_rtcOk = false;                  // RTC held a valid time at boot

static uint8_t bcd2dec(uint8_t v) { return (uint8_t)((v >> 4) * 10 + (v & 0x0F)); }
static uint8_t dec2bcd(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

// struct tm (UTC) -> unix seconds, without relying on timegm()/TZ state
long tmToUtc(const struct tm* t) {
  int  y = t->tm_year + 1900, m = t->tm_mon + 1, d = t->tm_mday;
  y -= (m <= 2);
  long era  = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153u * (m + (m > 2 ? -3 : 9)) + 2u) / 5u + d - 1;
  unsigned doe = yoe * 365u + yoe/4u - yoe/100u + doy;
  long days = era * 146097L + (long)doe - 719468L;
  return days * 86400L + t->tm_hour * 3600L + t->tm_min * 60L + t->tm_sec;
}

bool rtcRead(struct tm* t) {
  if (!i2cPresent(RTC_ADDR)) return false;
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x02);                                  // VL_seconds register
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)RTC_ADDR, 7) != 7) return false;
  uint8_t s = Wire.read(), mi = Wire.read(), h  = Wire.read();
  uint8_t d = Wire.read(), wd = Wire.read(), mo = Wire.read(), y = Wire.read();
  if (s & 0x80) return false;            // VL flag: backup lost, time not trustworthy
  t->tm_sec  = bcd2dec(s  & 0x7F);
  t->tm_min  = bcd2dec(mi & 0x7F);
  t->tm_hour = bcd2dec(h  & 0x3F);
  t->tm_mday = bcd2dec(d  & 0x3F);
  t->tm_wday = wd & 0x07;
  t->tm_mon  = bcd2dec(mo & 0x1F) - 1;
  t->tm_year = bcd2dec(y) + 100;         // we always store 20xx
  t->tm_isdst = 0;
  // sanity-check: reject garbage rather than showing a wrong time
  if (t->tm_mon  < 0 || t->tm_mon  > 11) return false;
  if (t->tm_mday < 1 || t->tm_mday > 31) return false;
  if (t->tm_hour > 23 || t->tm_min > 59 || t->tm_sec > 59) return false;
  if (t->tm_year < 125 || t->tm_year > 199) return false;   // 2025..2099
  return true;
}

bool rtcWrite(const struct tm* t) {
  if (!i2cPresent(RTC_ADDR)) return false;
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x02);
  Wire.write(dec2bcd(t->tm_sec)  & 0x7F);            // writing seconds clears VL
  Wire.write(dec2bcd(t->tm_min)  & 0x7F);
  Wire.write(dec2bcd(t->tm_hour) & 0x3F);
  Wire.write(dec2bcd(t->tm_mday) & 0x3F);
  Wire.write((uint8_t)(t->tm_wday & 0x07));
  Wire.write(dec2bcd(t->tm_mon + 1) & 0x1F);         // century bit left 0 = 20xx
  Wire.write(dec2bcd((uint8_t)((t->tm_year + 1900) % 100)));
  return (Wire.endTransmission() == 0);
}
void fmtClock12(long utcSec, char* out, size_t n) {
  if (utcSec <= 0) { snprintf(out, n, "--"); return; }
  time_t loc = (time_t)utcSec + g_tzoff;
  struct tm tt; gmtime_r(&loc, &tt);
  int h12 = tt.tm_hour % 12; if (h12 == 0) h12 = 12;
  snprintf(out, n, "%d:%02d %s", h12, tt.tm_min, tt.tm_hour < 12 ? "AM" : "PM");
}
const char* dirName(int deg) {
  static const char* d[8] = {"N","NE","E","SE","S","SW","W","NW"};
  if (deg < 0) return "";
  return d[(int)((deg + 22.5f) / 45.0f) % 8];
}
const char* uvLabel(float uv) {
  if (uv < 3)  return "Low";
  if (uv < 6)  return "Moderate";
  if (uv < 8)  return "High";
  if (uv < 11) return "Very High";
  return "Extreme";
}
bool weatherStale() {
  return haveWeather && (millis() - lastWeatherOkMs > WEATHER_STALE_MS);
}
void wmo(int code, const char** txt, WxType* ic) {
  switch (code) {
    case 0:  *txt="Clear";          *ic=WX_SUN;    break;
    case 1:  *txt="Mostly Clear";   *ic=WX_SUN;    break;
    case 2:  *txt="Partly Cloudy";  *ic=WX_PARTLY; break;
    case 3:  *txt="Overcast";       *ic=WX_CLOUD;  break;
    case 45: case 48: *txt="Fog";   *ic=WX_FOG;    break;
    case 51: case 53: case 55: case 56: case 57: *txt="Drizzle"; *ic=WX_RAIN; break;
    case 61: *txt="Light Rain";     *ic=WX_RAIN;   break;
    case 63: *txt="Rain";           *ic=WX_RAIN;   break;
    case 65: *txt="Heavy Rain";     *ic=WX_RAIN;   break;
    case 66: case 67: *txt="Freezing Rain"; *ic=WX_RAIN; break;
    case 71: *txt="Light Snow";     *ic=WX_SNOW;   break;
    case 73: *txt="Snow";           *ic=WX_SNOW;   break;
    case 75: *txt="Heavy Snow";     *ic=WX_SNOW;   break;
    case 77: *txt="Snow Grains";    *ic=WX_SNOW;   break;
    case 80: case 81: case 82: *txt="Rain Showers"; *ic=WX_RAIN; break;
    case 85: case 86: *txt="Snow Showers"; *ic=WX_SNOW; break;
    case 95: *txt="Thunderstorm";   *ic=WX_STORM;  break;
    case 96: case 99: *txt="Storm + Hail"; *ic=WX_STORM; break;
    default: *txt="--";             *ic=WX_CLOUD;  break;
  }
}
/* Decode a Govee temperature/humidity packet. md = manufacturer data with its
   2-byte company id first (little-endian). Formats per Home Assistant's
   govee-ble parser:
     H5074              0xEC88 + 7 bytes: int16 temp/100, uint16 RH/100, battery
     H5072, H5075       0xEC88 + 6 bytes: temp and RH packed in 3 bytes, battery
     H5100-H5108,       0x0001 + 6 or 8 bytes: the same packing, one byte later
     H5174, H5177
   False for anything else - including the H5074's iBeacon and heartbeat
   packets - and for readings the sensor itself flags as errors.           */
bool goveeDecode(const String& md, float* tc, int* rh, int* batt) {
  int n = md.length();
  if (n < 2) return false;
  const uint8_t* m = (const uint8_t*)md.c_str();
  uint16_t cid = m[0] | (m[1] << 8);
  const uint8_t* p = m + 2;                          // payload after the company id
  int len = n - 2;
  bool ec88 = (cid == 0xEC88 || cid == 0x88EC);      // either byte order, as before
  if (ec88 && len >= 7) {                            // H5074 (>= : tolerate trailing bytes)
    int16_t  t = (int16_t)(p[1] | (p[2] << 8));
    uint16_t h = (uint16_t)(p[3] | (p[4] << 8));
    *tc = t / 100.0f; *rh = (int)lroundf(h / 100.0f); *batt = p[5];
  } else {
    int off;
    if      (ec88 && len == 6)            off = 1;   // H5072 / H5075
    else if (cid == 0x0001 && len >= 6)   off = 2;   // H5100-H5108, H5174, H5177
    else return false;
    uint32_t raw = ((uint32_t)p[off] << 16) | ((uint32_t)p[off + 1] << 8) | p[off + 2];
    bool neg = raw & 0x800000;
    raw &= 0x7FFFFF;
    float t = (float)(raw / 1000) / 10.0f;           // whole tenths, as govee-ble does
    *tc = neg ? -t : t;
    *rh = (int)lroundf((raw % 1000) / 10.0f);
    uint8_t b = p[off + 3];
    if (b & 0x80) return false;                      // the sensor's own error flag
    *batt = b & 0x7F;
  }
  return *tc >= -40.0f && *tc <= 100.0f;
}

/* The H5074 sends three kinds of packet - sensor data, an Apple iBeacon and
   a short heartbeat - and every packet from every nearby device reaches this
   callback (see netTask), so the address test comes first: it's the cheapest
   way to say no.                                                           */
class GoveeCB : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) {
    static BLEAddress wantOut{String(GOVEE_MAC)};
    static BLEAddress wantIn{String(GOVEE_MAC_IN)};
    static const bool outAny = GOVEE_MAC[0] == 0;         // empty outdoor = take any Govee
    static const bool outSet = macValid(GOVEE_MAC);
    static const bool inSet  = macValid(GOVEE_MAC_IN);

    BLEAddress a = d.getAddress();
    int which = -1;
    if (inSet && a == wantIn)                    which = SENS_IN;
    else if (outAny || (outSet && a == wantOut)) which = SENS_OUT;
    if (which < 0 && !g_discover) return;                 // not ours, not listing new ones
    if (!d.haveManufacturerData()) return;                // e.g. the heartbeat
    float tc; int rh, bat;
    if (!goveeDecode(d.getManufacturerData(), &tc, &rh, &bat)) return;   // e.g. the iBeacon
    float tv = IMPERIAL ? (tc * 9.0f / 5.0f + 32.0f) : tc;

    if (which >= 0) {
      sTemp[which] = tv; sHum[which] = rh; sBatt[which] = bat;
      sLastMs[which] = millis();
      sHit[which] = true;
      if (!g_discover && sHit[SENS_OUT] && (!inSet || sHit[SENS_IN]))
        d.getScan()->stop();          // every reading in hand: end the scan, free the radio
      return;
    }

    /* Not one of ours, during a listing scan: print each one once, and keep
       the strongest - the one beside the screen. Judged on every packet, so a
       sensor carried over after it was first heard still comes out on top. */
    static String seen[8];
    static int nSeen = 0;
    String mac = a.toString();
    int rssi = d.getRSSI();
    int k = 0;
    while (k < nSeen && seen[k] != mac) k++;
    if (k == nSeen && nSeen < 8) {
      seen[nSeen++] = mac;
      Out.printf("  Govee sensor nearby: %s   %.1f%s  RH %d%%  signal %d dBm\n",
                    mac.c_str(), tv, IMPERIAL ? "F" : "C", rh, rssi);
    }
    bool same = strcmp(g_nearMac, mac.c_str()) == 0;
    if (same || rssi > g_nearRssi) {
      if (rssi > g_nearRssi) g_nearRssi = rssi;
      g_nearTemp = tv;
      if (!same) { strncpy(g_nearMac, mac.c_str(), sizeof(g_nearMac) - 1); g_nearMac[17] = 0; }
    }
  }
};

/* One scan of up to GOVEE_SCAN_SECONDS. GoveeCB ends it as soon as every
   configured sensor has been read - typically 1-2 s, since they broadcast
   every couple of seconds. The exception is a listing scan, which runs the
   full time to hear every Govee nearby: the first few after power-on, while
   there's still a sensor to set up - no indoor address yet, or (from the
   second scan) one that hasn't been heard. A mistyped address looks exactly
   like that, and the list then shows the right one.
   (2.6-2.10 scanned in 1-second slices with the library's duplicate filter
   on, which delivers only a device's FIRST packet per scan - if that was the
   heartbeat or the iBeacon, the data packet behind it was dropped.)        */
void goveeScan() {
  if (!pScan || !bleReady) return;
  sHit[SENS_OUT] = false;
  sHit[SENS_IN]  = false;
  bool noIndoor = !macValid(GOVEE_MAC_IN);
  bool unheard  = !sLastMs[SENS_IN] || (GOVEE_MAC[0] && !sLastMs[SENS_OUT]);
  g_discover = g_scanCount < DISCOVER_SCANS && (noIndoor || (g_scanCount > 0 && unheard));
  g_scanCount++;
  pScan->start(GOVEE_SCAN_SECONDS, false);
  pScan->clearResults();
}

/* ---------- temperature -> colour (25-band Fahrenheit chart) ----------
   Returned as 0xRRGGBB so it works both for widget colours and for LVGL's
   inline "#rrggbb text#" recolouring inside a single label.
   2.16: the Rev 1.50 values from 30-34 down to -6..-10, and 100+ / 95-99,
   were too dark to read on the cards (PAL_PANEL) - 20-24 was 0x2314A0, 1.2:1.
   Each keeps its hue (OKLCH) and is lifted to at least 3:1, colder bands a
   little lighter than warmer so neighbours stay distinct. Rev 1.50 values:
   100+ 820000, 95-99 DC0000, 30-34 1950D2, 25-29 192DBE, 20-24 2314A0,
   15-19 370A8C, 10-14 5F1496, 5-9 8C14AF, 0-4 BE14B4, -1..-5 E623AF,
   -6..-10 F05AB9. */
uint32_t hexForF(int t) {
  if (t >= 100) return 0xBF483A;
  if (t >=  95) return 0xE00F09;
  if (t >=  90) return 0xF03700;
  if (t >=  85) return 0xFF6400;
  if (t >=  80) return 0xFF8C00;
  if (t >=  75) return 0xFFAF00;
  if (t >=  70) return 0xFFE600;
  if (t >=  65) return 0xB4DC00;
  if (t >=  60) return 0x5AC81E;
  if (t >=  55) return 0x1EB446;
  if (t >=  50) return 0x00AA78;
  if (t >=  45) return 0x00BEC8;
  if (t >=  40) return 0x00A5E6;
  if (t >=  35) return 0x0078E1;
  if (t >=  30) return 0x3A76FA;
  if (t >=  25) return 0x5A84FE;
  if (t >=  20) return 0x788FFE;
  if (t >=  15) return 0x9A8FFF;
  if (t >=  10) return 0xBE81FF;
  if (t >=   5) return 0xD973FF;
  if (t >=   0) return 0xFA5DED;
  if (t >=  -5) return 0xFF65CA;
  if (t >= -10) return 0xFF7DCC;
  if (t >= -15) return 0xF596CD;
  return              0xFACDE1;
}
uint32_t hexFor(float v) {            // v in display units; thresholds are Fahrenheit
  return hexForF((int)lroundf(IMPERIAL ? v : (v * 9.0f / 5.0f + 32.0f)));
}
lv_color_t tempColor(float v) { return lv_color_hex(hexFor(v)); }
bool haveWifiCfg() { return g_ssid[0] && strcmp(g_ssid, "YOUR_WIFI_NAME") != 0; }

void loadCreds() {
  Preferences p; p.begin("wifi", true);
  String ss = p.getString("ssid", "");
  String pw = p.getString("pass", "");
  p.end();
  if (ss.length()) { ss.toCharArray(g_ssid, sizeof(g_ssid)); pw.toCharArray(g_pass, sizeof(g_pass)); }
  else { strncpy(g_ssid, WIFI_SSID, sizeof(g_ssid)); strncpy(g_pass, WIFI_PASS, sizeof(g_pass)); }
  g_ssid[sizeof(g_ssid)-1] = 0; g_pass[sizeof(g_pass)-1] = 0;
}
void saveCreds(const char* ss, const char* pw) {
  Preferences p; p.begin("wifi", false);
  p.putString("ssid", ss);
  p.putString("pass", pw);
  p.end();
}
void saveLoc() {
  Preferences p; p.begin("loc", false);
  p.putString("zip",   g_zip);
  p.putString("place", g_place);
  p.putDouble("lat",   g_lat);
  p.putDouble("lon",   g_lon);
  p.end();
}
void loadLoc() {
  Preferences p; p.begin("loc", true);
  String z = p.getString("zip", "");
  if (z.length() == 5) {
    z.toCharArray(g_zip, sizeof(g_zip));
    String pl = p.getString("place", "");
    pl.toCharArray(g_place, sizeof(g_place));
    g_lat = p.getDouble("lat", DEF_LAT);
    g_lon = p.getDouble("lon", DEF_LON);
  }
  // last known UTC offset: lets the clock show LOCAL time at boot with no internet
  int32_t tz = p.getInt("tz", 0x7FFFFFFF);
  if (tz != 0x7FFFFFFF) { g_tzoff = tz; g_tzSaved = tz; g_haveOffset = true; }
  p.end();
}
bool geocodeZip(const char* zip, double* lat, double* lon, char* place, size_t plen) {
  if (WiFi.status() != WL_CONNECTED) return false;
  String url = String("https://api.zippopotam.us/us/") + zip;
  WiFiClientSecure client; client.setInsecure();
  HTTPClient http; http.begin(client, url); http.setTimeout(8000);
  int code = http.GET();
  if (code != 200) { Out.printf("zip lookup HTTP %d\n", code); http.end(); return false; }
  String payload = http.getString(); http.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload)) { Out.println("zip json parse fail"); return false; }
  const char* la = doc["places"][0]["latitude"];      // returned as strings
  const char* lo = doc["places"][0]["longitude"];
  if (!la || !lo) return false;
  *lat = atof(la); *lon = atof(lo);
  const char* nm = doc["places"][0]["place name"]         | "";
  const char* st = doc["places"][0]["state abbreviation"] | "";
  snprintf(place, plen, "%s, %s", nm, st);
  return true;
}
/* Rain vs snow for one forecast day (day = index into Open-Meteo's days,
   0 = today). Its chance of precipitation is for any kind, so split it hour
   by hour: an hour's share of snow comes from the model's own rain and snow
   amounts for that hour (snow turned back into water at Open-Meteo's 7:1),
   or, when the model has nothing falling that hour, from the temperature -
   all snow at 32 F, half at 34 F, all rain from 36 F. The day's rain chance
   and snow chance are the highest of their hourly shares. */
static void splitRainSnow(JsonDocument& doc, int day, int* pRain, int* pSnow) {
  JsonArrayConst P = doc["hourly"]["precipitation_probability"];
  JsonArrayConst R = doc["hourly"]["rain"];
  JsonArrayConst W = doc["hourly"]["showers"];
  JsonArrayConst N = doc["hourly"]["snowfall"];
  JsonArrayConst T = doc["hourly"]["temperature_2m"];
  float bestR = -1, bestS = -1;
  for (int h = day * 24; h < day * 24 + 24; h++) {
    int p = P[h] | -1;
    if (p < 0) continue;
    float liquid = (R[h] | 0.0f) + (W[h] | 0.0f);
    float snowWater = (N[h] | 0.0f) / (IMPERIAL ? 7.0f : 0.7f);   // in -> in, cm -> mm
    float f;                                                      // snow's share of this hour
    if (liquid + snowWater > 0) f = snowWater / (liquid + snowWater);
    else {
      float t  = T[h] | (IMPERIAL ? 50.0f : 10.0f);
      float tc = IMPERIAL ? (t - 32.0f) * 5.0f / 9.0f : t;
      f = constrain((2.2f - tc) / 2.2f, 0.0f, 1.0f);
    }
    bestS = fmaxf(bestS, p * f);
    bestR = fmaxf(bestR, p * (1.0f - f));
  }
  *pRain = bestR < 0 ? -1 : (int)lroundf(bestR);
  *pSnow = bestS < 0 ? -1 : (int)lroundf(bestS);
}

/* One step of the path check (2.22): a plain TCP connect, nothing sent, then
   closed. A refusal counts as an answer - something at that address replied
   (lwIP reports a refused connect as a reset). The same calls core 3.0.2's
   NetworkClient::connect makes. *ms gets how long it took, *err the socket
   error when it couldn't even try. */
enum { PROBE_OPEN, PROBE_REFUSED, PROBE_SILENT, PROBE_ERROR };
static int probeTcp(IPAddress ip, uint16_t port, uint32_t timeoutMs, uint32_t* ms, int* err) {
  uint32_t t0 = millis();
  int r = PROBE_ERROR;
  *err = 0;
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) *err = errno;
  else {
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons(port);
    sa.sin_addr.s_addr = (uint32_t)ip;
    if (lwip_connect(fd, (struct sockaddr*)&sa, sizeof(sa)) == 0) r = PROBE_OPEN;
    else if (errno != EINPROGRESS) *err = errno;
    else {
      fd_set wfds;
      FD_ZERO(&wfds);
      FD_SET(fd, &wfds);
      struct timeval tv;
      tv.tv_sec  = timeoutMs / 1000;
      tv.tv_usec = (timeoutMs % 1000) * 1000;
      int n = select(fd + 1, nullptr, &wfds, nullptr, &tv);
      if (n == 0) r = PROBE_SILENT;
      else if (n < 0) *err = errno;
      else {
        int se = 0;
        socklen_t len = sizeof(se);
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &se, &len) < 0) *err = errno;
        else if (se == 0) r = PROBE_OPEN;
        else if (se == ECONNRESET || se == ECONNREFUSED) r = PROBE_REFUSED;
        else *err = se;
      }
    }
    close(fd);
  }
  *ms = millis() - t0;
  return r;
}

/* The path check (2.22), run when the weather server didn't answer or the DNS
   lookup failed: router, cable modem, public server, then the weather server
   again (skipped when its address isn't known). Every step is tried. An
   answer from one proves the path up to it works, even past a step that
   didn't answer itself (a closed-off port), so the event line puts the break
   just past the furthest answer. Worst case, all silent, about 12 s. One full
   line to Serial; the event-log line goes to out. */
static void pathCheck(bool dnsFailed, IPAddress server, char* out, size_t outLen) {
  IPAddress modem, net;
  bool haveModem = CHECK_MODEM_IP[0] && modem.fromString(CHECK_MODEM_IP);
  bool haveNet   = CHECK_NET_IP[0]   && net.fromString(CHECK_NET_IP);
  struct Step { const char* name; const char* word; IPAddress ip; uint16_t port; uint32_t ms; bool use; };
  Step st[4] = {
    { "router",     "Router",     WiFi.gatewayIP(), 80,  2000, true },
    { "modem",      "Modem",      modem,            80,  2000, haveModem },
    { "internet",   "Internet",   net,              443, 3000, haveNet },
    { "open-meteo", "Open-Meteo", server,           443, 5000, (uint32_t)server != 0 },
  };
  bool ok[4] = { false, false, false, false };
  char res[4][64];
  for (int i = 0; i < 4; i++) {
    if (!st[i].use) { snprintf(res[i], sizeof(res[i]), "%s skipped", st[i].name); continue; }
    uint32_t ms;
    int err;
    int r = probeTcp(st[i].ip, st[i].port, st[i].ms, &ms, &err);
    ok[i] = (r == PROBE_OPEN || r == PROBE_REFUSED);
    const char* how = r == PROBE_OPEN ? "answered" : r == PROBE_REFUSED ? "refused" : "silent";
    if (r == PROBE_ERROR) snprintf(res[i], sizeof(res[i]), "%s %s error %d", st[i].name, st[i].ip.toString().c_str(), err);
    else snprintf(res[i], sizeof(res[i]), "%s %s %s %lu ms", st[i].name, st[i].ip.toString().c_str(), how, (unsigned long)ms);
  }
  Out.printf("weather check: %s | %s | %s | %s\n", res[0], res[1], res[2], res[3]);

  int last = 0, reach = -1;                         // the last step tried, the furthest that answered
  for (int i = 0; i < 4; i++) if (st[i].use) { last = i; if (ok[i]) reach = i; }
  int brk = -1;                                     // the first step tried after that one
  for (int i = reach + 1; i < 4 && brk < 0; i++) if (st[i].use) brk = i;
  if (reach == last)   snprintf(out, outLen, "%s", dnsFailed ? "Internet OK, Only DNS Failing" : "All Answering A Moment Later");
  else if (reach < 0)  snprintf(out, outLen, "No Answer Even From Router");
  else if (brk == 3)   snprintf(out, outLen, "Only Open-Meteo Silent");
  else                 snprintf(out, outLen, "%s OK, %s Silent", st[reach].word, st[brk].word);
}

/* How a fetch failed (2.21). Called from fetchWeather, on the network task,
   for every failure that isn't an HTTP status. The stages, as the core 3.0.2
   source has them:
     DNS lookup     fetchWeather looks the server up itself first (see there)
     TCP connect    the TLS client's lastError() is -1. HTTPClient gives up
                    after 5 s without an answer, sooner if it's refused.
     TLS handshake  lastError() is an mbedTLS code, below -1 - or -1 again
                    if the server never answers, after 120 s (hence the 60 s
                    split below)
     after that     HTTPClient's own code: it connected, then failed
   Every failure prints one full line to Serial. g_wxD gets short lines for
   the event log - the stage, the Wi-Fi link and (2.22) the path check - which
   netTask files under the first failure of a run, each short enough for the
   Diagnostics page's 228 px message column. server: the address the attempt
   used (none for a failed lookup). */
static void wxFailDiag(bool dnsFailed, int code, int err, const char* errTxt, uint32_t tookMs,
                       uint32_t tStart, uint32_t freeBefore, uint32_t blkBefore, IPAddress server) {
  char t[12];                                      // how long the attempt took
  if (tookMs < 100000) snprintf(t, sizeof(t), "%.1f s", tookMs / 1000.0f);
  else                 snprintf(t, sizeof(t), "%lu s", (unsigned long)(tookMs / 1000));

  const char* st;                                  // the stage, in words, for Serial
  if (dnsFailed) {
    st = "DNS lookup";              snprintf(g_wxD[0], LOG_LEN, "DNS Lookup Failed After %s", t);
  } else if (code != HTTPC_ERROR_CONNECTION_REFUSED) {
    st = "connected, then failed";  snprintf(g_wxD[0], LOG_LEN, "Connected, Failed After %s", t);
  } else if (err == -1 && tookMs < 60000) {
    st = "TCP connect";             snprintf(g_wxD[0], LOG_LEN, "TCP Connect Failed After %s", t);
  } else if (err == -1) {
    st = "TLS handshake, no reply"; snprintf(g_wxD[0], LOG_LEN, "No TLS Reply In %s", t);
  } else if (err == -0x7F00 || err == -0x0010) {  // MBEDTLS_ERR_SSL_ALLOC_FAILED, _MPI_ALLOC_FAILED
    st = "TLS, out of memory";      snprintf(g_wxD[0], LOG_LEN, "TLS Out Of Memory After %s", t);
  } else if (err < -1) {
    st = "TLS";                     snprintf(g_wxD[0], LOG_LEN, "TLS Error -0x%04X After %s", (unsigned)-err, t);
  } else {
    st = "unknown stage";           snprintf(g_wxD[0], LOG_LEN, "Error %d After %s", err, t);
  }

  /* The access point it was on. BSSID() is NULL when it isn't associated,
     and RSSI() is 0 then - which rssiToPct() would show as 100%. */
  uint8_t* bs = WiFi.BSSID();
  int rssi = WiFi.RSSI(), ch = WiFi.channel();
  bool on = bs && rssi < 0;
  char ap[18] = "--", rf[64];
  if (bs) snprintf(ap, sizeof(ap), "%02X:%02X:%02X:%02X:%02X:%02X", bs[0], bs[1], bs[2], bs[3], bs[4], bs[5]);
  if (on) {
    snprintf(g_wxD[1], LOG_LEN, "%d%%, Ch %d, AP %s", rssiToPct(rssi), ch, ap + 9);   // its last 3 bytes
    snprintf(rf, sizeof(rf), "%d dBm (%d%%) ch %d AP %s", rssi, rssiToPct(rssi), ch, ap);
  } else {
    snprintf(g_wxD[1], LOG_LEN, "Wi-Fi Was Not Connected");
    snprintf(rf, sizeof(rf), "Wi-Fi not connected");
  }

  /* The sensor scan runs on this task too, so one has always finished
     before an attempt starts. How long before, in case that matters. */
  char sc[40];
  if (g_lastScanEndMs) snprintf(sc, sizeof(sc), "%.1f s after a sensor scan", (tStart - g_lastScanEndMs) / 1000.0f);
  else                 snprintf(sc, sizeof(sc), "before any sensor scan");

  char codes[144];
  if (dnsFailed) snprintf(codes, sizeof(codes), "lookup error %d", err);
  else           snprintf(codes, sizeof(codes), "HTTP %d, client error %d%s%s, server %s", code, err,
                          errTxt[0] ? ": " : "", errTxt, server.toString().c_str());

  Out.printf("weather fail: %s - %lu ms (%s) | %s, DNS server %s | before it: free %lu, largest block %lu, "
             "lowest since boot %lu | began %s\n",
             st, (unsigned long)tookMs, codes, rf, WiFi.dnsIP().toString().c_str(),
             (unsigned long)freeBefore, (unsigned long)blkBefore, (unsigned long)ESP.getMinFreeHeap(), sc);

  /* Nothing answered at all, with the board still on Wi-Fi: find where the
     path broke (2.22). The lookup may have come from the board's own cache,
     so it proves nothing about the link. */
  g_wxD[2][0] = 0;
  if (on && (dnsFailed || (code == HTTPC_ERROR_CONNECTION_REFUSED && err == -1)))
    pathCheck(dnsFailed, dnsFailed ? g_wxIpLast : server, g_wxD[2], LOG_LEN);
}

bool fetchWeather() {
  g_wxD[0][0] = g_wxD[1][0] = g_wxD[2][0] = 0;     // no detail left from an earlier failure (2.21)
  if (WiFi.status()!=WL_CONNECTED) { snprintf(g_wxErr, sizeof(g_wxErr), "No Wi-Fi"); return false; }
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(g_lat,4) +
               "&longitude=" + String(g_lon,4) +
               "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,is_day" +
               "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max," +
               "apparent_temperature_max,apparent_temperature_min,sunrise,sunset,uv_index_max," +
               "precipitation_sum,wind_speed_10m_max,wind_gusts_10m_max,wind_direction_10m_dominant," +
               "daylight_duration,snowfall_sum,rain_sum,showers_sum" +
               "&hourly=relative_humidity_2m" +          // averaged per day for the detail page
               ",precipitation_probability,rain,showers,snowfall,temperature_2m" +   // rain vs snow
               "&timeformat=unixtime" +                  // sunrise/sunset as UTC seconds
               "&forecast_days=4&timezone=auto&temperature_unit=" +
               (IMPERIAL?"fahrenheit":"celsius") + "&wind_speed_unit=" +
               (IMPERIAL?"mph":"kmh") + "&precipitation_unit=" +
               (IMPERIAL?"inch":"mm");

  /* Look the server up first (2.21) - the same host as in the url above.
     Inside the request, core 3.0.2 doesn't catch a failed lookup:
     hostByName() returns an error code that the client's !-test takes for
     success, so it goes on to connect to 0.0.0.0, and the failure reads as
     a TCP connect that got no answer. HTTPClient's own lookup, straight
     after this one, is answered from lwIP's cache. */
  uint32_t freeBefore = ESP.getFreeHeap();          // what TLS will have to work with
  uint32_t blkBefore  = ESP.getMaxAllocHeap();
  uint32_t tStart = millis();
  IPAddress wxIp;
  int dnsRes = WiFi.hostByName("api.open-meteo.com", wxIp);
  if (dnsRes != 1) {
    uint32_t ms = millis() - tStart;
    Out.printf("weather DNS lookup failed (%d)\n", dnsRes);
    snprintf(g_wxErr, sizeof(g_wxErr), "DNS Lookup");
    wxFailDiag(true, 0, dnsRes, "", ms, tStart, freeBefore, blkBefore, IPAddress());
    return false;
  }
  g_wxIpLast = wxIp;                                // for the path check after a failed lookup (2.22)

  WiFiClientSecure client; client.setInsecure();
  HTTPClient http; http.begin(client, url); http.setTimeout(10000);
  int code = http.GET();
  uint32_t tookMs = millis() - tStart;
  int  tlsErr = 0;                                  // the TLS client's own error code (2.21)...
  char tlsTxt[64] = "";                             // ...and mbedTLS's words for it
  if (code <= 0) { tlsErr = client.lastError(tlsTxt, sizeof(tlsTxt)); if (tlsErr >= -1) tlsTxt[0] = 0; }
  if (code != 200) {
    Out.printf("weather HTTP %d\n", code); http.end();
    if (code > 0)                                  snprintf(g_wxErr, sizeof(g_wxErr), "HTTP %d", code);
    else if (code == HTTPC_ERROR_READ_TIMEOUT)     snprintf(g_wxErr, sizeof(g_wxErr), "Timed Out");
    else if (code == HTTPC_ERROR_CONNECTION_REFUSED) snprintf(g_wxErr, sizeof(g_wxErr), "Can't Connect");
    else if (code == HTTPC_ERROR_CONNECTION_LOST)  snprintf(g_wxErr, sizeof(g_wxErr), "Link Lost");
    else                                           snprintf(g_wxErr, sizeof(g_wxErr), "Error %d", code);
    if (code <= 0) wxFailDiag(false, code, tlsErr, tlsTxt, tookMs, tStart, freeBefore, blkBefore, wxIp);
    return false;
  }
  String payload = http.getString(); http.end();
  Out.printf("weather payload %u bytes, free heap %u\n", payload.length(), ESP.getFreeHeap());

  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Out.println("json parse fail");
    snprintf(g_wxErr, sizeof(g_wxErr), "Bad Data");
    return false;
  }

  /* rain vs snow chance for each forecast day - worked out before the lock */
  int pRain[3], pSnow[3];
  for (int i = 0; i < 3; i++) splitRainSnow(doc, i + 1, &pRain[i], &pSnow[i]);

  /* From here down is just assignment - a few ms. The lock covers only this
     part, never the network wait above, so the UI is never held up. */
  xSemaphoreTake(g_dataMutex, portMAX_DELAY);

  curTemp = doc["current"]["temperature_2m"]      | 0.0f;
  curHum  = doc["current"]["relative_humidity_2m"]| 0;
  curWind = doc["current"]["wind_speed_10m"]      | 0.0f;
  curCode = doc["current"]["weather_code"]        | -1;
  curIsDay= doc["current"]["is_day"]              | 1;

  // Set the clock to the weather location's local time (auto, incl. DST).
  // Open-Meteo returns the current UTC offset in seconds for these coords.
  g_tzoff = doc["utc_offset_seconds"] | 0;
  g_haveOffset = true;

  // remember the offset so the clock can show local time after an offline reboot
  // (also catches DST changes, which alter the offset for the same location)
  if (g_tzoff != g_tzSaved) {
    g_tzSaved = g_tzoff;
    Preferences p; p.begin("loc", false); p.putInt("tz", g_tzoff); p.end();
  }

  // push the (NTP-accurate) time into the battery-backed RTC, at most twice an
  // hour. The write itself is done by loop(): the RTC shares the I2C bus with
  // the touch controller, and only the UI thread is allowed on that bus.
  {
    static uint32_t lastRtcSync = 0;
    if (time(nullptr) > 1700000000 && (lastRtcSync == 0 || millis() - lastRtcSync > 1800000UL)) {
      lastRtcSync = millis();
      g_rtcSyncReq = true;
    }
  }

  time_t local = time(nullptr) + g_tzoff;
  struct tm t; gmtime_r(&local, &t);

  // remember when this update happened (once real NTP time is known)
  if (time(nullptr) > 1700000000) {
    int uh = t.tm_hour % 12; if (uh == 0) uh = 12;
    snprintf(g_lastUpdate, sizeof(g_lastUpdate), "Updated %d:%02d:%02d %s, %s %d",
             uh, t.tm_min, t.tm_sec, (t.tm_hour < 12) ? "AM" : "PM",
             MONF[t.tm_mon], t.tm_mday);
  }

  int todayW = t.tm_wday;
  todayHi = doc["daily"]["temperature_2m_max"][0] | 0.0f;   // index 0 = today
  todayLo = doc["daily"]["temperature_2m_min"][0] | 0.0f;
  fmtClock12((long)(doc["daily"]["sunrise"][0] | 0.0), todayRise, sizeof(todayRise));
  fmtClock12((long)(doc["daily"]["sunset"][0]  | 0.0), todaySet,  sizeof(todaySet));
  for (int i=0;i<3;i++) {
    int idx=i+1;
    fcCode[i] = doc["daily"]["weather_code"][idx]      | -1;
    fcHi[i]   = doc["daily"]["temperature_2m_max"][idx]| 0.0f;
    fcLo[i]   = doc["daily"]["temperature_2m_min"][idx]| 0.0f;
    fcPrec[i] = doc["daily"]["precipitation_probability_max"][idx] | -1;
    fcWday[i] = (todayW + idx) % 7;

    // ---- detail-page fields ----
    fcApHi[i]    = doc["daily"]["apparent_temperature_max"][idx]  | 0.0f;
    fcApLo[i]    = doc["daily"]["apparent_temperature_min"][idx]  | 0.0f;
    fcUv[i]      = doc["daily"]["uv_index_max"][idx]              | 0.0f;
    fcPrecSum[i] = doc["daily"]["precipitation_sum"][idx]         | 0.0f;
    fcWind[i]    = doc["daily"]["wind_speed_10m_max"][idx]        | 0.0f;
    fcGust[i]    = doc["daily"]["wind_gusts_10m_max"][idx]        | 0.0f;
    // NOTE: ArduinoJson's "| default" only accepts a value whose JSON type matches
    // the default's type. These fields arrive as floats, so parse them as floats
    // and cast - an integer default here would silently read as 0 / -1.
    fcWindDir[i] = (int)(doc["daily"]["wind_direction_10m_dominant"][idx] | -1.0f);
    fcDaylight[i]= (long)(doc["daily"]["daylight_duration"][idx]         | 0.0f);
    fmtClock12((long)(doc["daily"]["sunrise"][idx] | 0.0), fcRise[i], sizeof(fcRise[i]));
    fmtClock12((long)(doc["daily"]["sunset"][idx]  | 0.0), fcSet[i],  sizeof(fcSet[i]));

    // daily average humidity from the 24 hourly samples for this day
    int h0 = idx*24, sum = 0, n = 0;
    for (int h = h0; h < h0+24; h++) {
      int v = doc["hourly"]["relative_humidity_2m"][h] | -1;
      if (v >= 0) { sum += v; n++; }
    }
    fcHum[i] = n ? (sum + n/2)/n : -1;

    // ---- rain vs snow (2.13) ----
    fcRainSum[i]  = (doc["daily"]["rain_sum"][idx] | 0.0f) + (doc["daily"]["showers_sum"][idx] | 0.0f);
    fcSnowSum[i]  = doc["daily"]["snowfall_sum"][idx] | 0.0f;
    fcPrecRain[i] = pRain[i];
    fcPrecSnow[i] = pSnow[i];
    const char* tx; WxType ic; wmo(fcCode[i], &tx, &ic);
    fcSnowy[i] = (ic == WX_SNOW) || fcSnowSum[i] >= SNOW_TRACE || fcPrecSnow[i] >= 20;
  }
  lastWeatherOkMs = millis();      // stale-data timer starts from here
  haveWeather = true;
  xSemaphoreGive(g_dataMutex);
  Out.printf("[%6lu ms] weather updated\n", (unsigned long)millis());
  for (int i = 0; i < 3; i++)      // the days with snow in them, and how it was split
    if (fcSnowy[i])
      Out.printf("  %s: rain %d%% %.2f %s, snow %d%% %.1f %s\n", WDS[fcWday[i]],
                    fcPrecRain[i], fcRainSum[i], IMPERIAL ? "in" : "mm",
                    fcPrecSnow[i], fcSnowSum[i], IMPERIAL ? "in" : "cm");
  return true;
}

/* ===================================================================
   ========================= LVGL LAYER ==============================
   =================================================================== */

/* palette - the Rev 1.50 slate-blue scheme, slightly deepened for LVGL */
#define PAL_BG      0x081420      // trays and wells: the page's hue, darker; exact in RGB565 (2.19, was 0x0e141d)
#define PAL_BG2     0x18232f      // unused since 2.17 (the old gradient's bottom)
/* The page background (2.17). One flat colour, exact in RGB565 (16, 24, 32 ->
   r2 g6 b4), so nothing is lost in the conversion. The old PAL_BG -> PAL_BG2
   shading quantised to six bands, the boldest a hard step at y 240. */
#define PAL_PAGE    0x101820
#define PAL_PANEL   0x1c2733
#define PAL_LINE    0x2e3d4f
#define PAL_TEXT    0xf2f6fb
#define PAL_DIM     0x8ea0b3
#define PAL_ACCENT  0x5aaafa
#define PAL_RED     0xeb5b5b
#define PAL_AMBER   0xffb000
#define PAL_INDOOR  0xb8a4ff      // INDOOR SENSOR heading + RH (outdoor uses PAL_ACCENT)
#define PAL_SNOW    0xc4e4ff      // snow chance, main card + day page (rain uses PAL_ACCENT)

/* ---------- LVGL <-> LovyanGFX glue ---------- */
static const uint16_t SCRN_W = 800, SCRN_H = 480;
/* Full-screen draw buffer. With a 40-line buffer LVGL renders a stripe,
   flushes it, renders the next, and so on - and since this panel has no
   controller of its own, each flush lands straight in the memory the LCD
   is scanning out. A big update (the whole card filling in when weather
   first arrives) therefore crawls visibly down the screen over ~230 ms.
   A full-height buffer lets LVGL finish an area off-screen and hand the
   panel one completed copy. 800 x 480 x 2 = 768 KB each, in PSRAM. */
static uint32_t BUF_LINES = SCRN_H;

/* 1 = hand the panel one finished frame per update (no visible sweep).
   0 = flush only what changed (lighter, but large updates crawl). */
#define FULL_REFRESH 1
static lv_disp_draw_buf_t draw_buf;
static lv_color_t *buf1 = nullptr, *buf2 = nullptr;

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = area->x2 - area->x1 + 1, h = area->y2 - area->y1 + 1;
  /* a frame drawn for the web page: keep it, and don't show it (2.15) */
  if (g_shotWant && g_shotBuf && w == SCRN_W && h == SCRN_H) {
    memcpy(g_shotBuf, color_p, (size_t)SCRN_W * SCRN_H * 2);
    g_shotWant = false;
    lv_disp_flush_ready(disp);
    return;
  }
  gfx.startWrite();
  gfx.setAddrWindow(area->x1, area->y1, w, h);
  gfx.writePixels((lgfx::rgb565_t *)&color_p->full, w * h);
  gfx.endWrite();
  lv_disp_flush_ready(disp);
}
static uint32_t lastInputMs = 0;      // millis() of the last touch or page change (idle timer)

void my_touch_read(lv_indev_drv_t *indev, lv_indev_data_t *data) {
  uint16_t x, y;
  if (gfx.getTouch(&x, &y)) {
    data->state = LV_INDEV_STATE_PRESSED; data->point.x = x; data->point.y = y;
    lastInputMs = millis();           // any touch anywhere counts, not just buttons
  }
  else                      { data->state = LV_INDEV_STATE_RELEASED; }
}

/* ---------- small widget helpers ---------- */
static lv_obj_t* mkLabel(lv_obj_t* p, const char* txt, const lv_font_t* f, uint32_t col) {
  lv_obj_t* l = lv_label_create(p);
  lv_label_set_text(l, txt);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
  return l;
}
/* Pin a label to a fixed box so changing its text never moves or resizes
   it. A label that re-centres itself when the text changes leaves the
   background under its old edge unrepainted on this panel; a fixed box
   repaints the same rectangle every time. CLIP stops long text wrapping. */
static void fixW(lv_obj_t* l, int w, lv_text_align_t a) {
  lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
  lv_obj_set_width(l, w);
  lv_obj_set_style_text_align(l, a, 0);
}

static lv_obj_t* mkCard(lv_obj_t* p, int x, int y, int w, int h) {
  lv_obj_t* c = lv_obj_create(p);
  lv_obj_remove_style_all(c);
  lv_obj_set_pos(c, x, y); lv_obj_set_size(c, w, h);
  lv_obj_set_style_bg_color(c, lv_color_hex(PAL_PANEL), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(c, 14, 0);
  lv_obj_set_style_border_width(c, 1, 0);
  lv_obj_set_style_border_color(c, lv_color_hex(PAL_LINE), 0);
  lv_obj_set_style_shadow_width(c, 16, 0);
  lv_obj_set_style_shadow_color(c, lv_color_black(), 0);
  lv_obj_set_style_shadow_opa(c, LV_OPA_30, 0);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

/* ---------- weather icons built from anti-aliased LVGL primitives ----------
   Each icon lives in its own container. lv_line does NOT copy its points,
   so every slot owns a small persistent point pool. */

static lv_obj_t* mkCircle(lv_obj_t* p, int cx, int cy, int r, lv_color_t col) {
  lv_obj_t* o = lv_obj_create(p);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, 2*r, 2*r); lv_obj_set_pos(o, cx - r, cy - r);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(o, col, 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  return o;
}
static lv_obj_t* mkRRect(lv_obj_t* p, int x, int y, int w, int h, int r, lv_color_t col) {
  lv_obj_t* o = lv_obj_create(p);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, w, h); lv_obj_set_pos(o, x, y);
  lv_obj_set_style_radius(o, r, 0);
  lv_obj_set_style_bg_color(o, col, 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  return o;
}
static void mkLine(WxIconSlot* s, int x1, int y1, int x2, int y2, int w, lv_color_t col) {
  if (s->np + 2 > 96) return;
  lv_point_t* pt = &s->pts[s->np]; s->np += 2;
  pt[0].x = x1; pt[0].y = y1; pt[1].x = x2; pt[1].y = y2;
  lv_obj_t* l = lv_line_create(s->cont);
  lv_obj_remove_style_all(l);
  lv_obj_set_size(l, s->size, s->size);
  lv_obj_set_pos(l, 0, 0);
  lv_line_set_points(l, pt, 2);
  lv_obj_set_style_line_width(l, w, 0);
  lv_obj_set_style_line_color(l, col, 0);
  lv_obj_set_style_line_opa(l, LV_OPA_COVER, 0);
  lv_obj_set_style_line_rounded(l, true, 0);
  lv_obj_clear_flag(l, LV_OBJ_FLAG_CLICKABLE);
}
static void initIconSlot(WxIconSlot* s, lv_obj_t* parent, int S) {
  s->cont = lv_obj_create(parent);
  lv_obj_remove_style_all(s->cont);
  lv_obj_set_size(s->cont, S, S);
  lv_obj_clear_flag(s->cont, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  s->size = S; s->np = 0;
}

/* the layered cloud from Rev 1.50: a shade copy offset down, then the body */
static void icoCloud(lv_obj_t* p, int cx, int cy, int w, lv_color_t body, lv_color_t shade) {
  int off = w / 14; if (off < 2) off = 2;
  for (int k = 0; k < 2; k++) {
    int dy = (k == 0) ? off : 0;
    lv_color_t col = (k == 0) ? shade : body;
    mkCircle(p, cx - (int)(w*0.28f), cy + (int)(w*0.03f) + dy, (int)(w*0.21f), col);
    mkCircle(p, cx + (int)(w*0.02f), cy - (int)(w*0.14f) + dy, (int)(w*0.28f), col);
    mkCircle(p, cx + (int)(w*0.28f), cy + (int)(w*0.03f) + dy, (int)(w*0.20f), col);
    mkRRect (p, cx - (int)(w*0.34f), cy - (int)(w*0.02f) + dy, (int)(w*0.68f), (int)(w*0.24f), (int)(w*0.12f), col);
  }
}
static void icoSunDisc(lv_obj_t* p, int cx, int cy, int r) {
  mkCircle(p, cx, cy, r,               lv_color_make(255,150, 30));
  mkCircle(p, cx, cy, (int)(r*0.78f),  lv_color_make(255,190, 40));
  mkCircle(p, cx, cy, (int)(r*0.55f),  lv_color_make(255,225, 80));
  mkCircle(p, cx, cy, (int)(r*0.30f),  lv_color_make(255,250,170));
}
static void icoSunRays(WxIconSlot* s, int cx, int cy, float rIn, float rLong, float rShort, int w) {
  for (int i = 0; i < 12; i++) {
    float a = i * 30.0f * DEG_TO_RAD - HALF_PI;
    float r2 = (i & 1) ? rShort : rLong;
    mkLine(s, cx + cosf(a)*rIn, cy + sinf(a)*rIn, cx + cosf(a)*r2, cy + sinf(a)*r2, w, lv_color_make(255,190,40));
  }
}
static void icoMoon(lv_obj_t* p, int cx, int cy, int r, lv_color_t cut) {
  mkCircle(p, cx, cy, r, lv_color_make(219,228,240));
  mkCircle(p, cx + (int)(r*0.48f), cy - (int)(r*0.32f), (int)(r*0.86f), cut);   // the bite
}

static void buildIcon(WxIconSlot* s, WxType t, bool night, int S) {
  lv_obj_clean(s->cont); s->np = 0; s->size = S;
  lv_obj_set_size(s->cont, S, S);
  int cx = S/2, cy = S/2;
  lv_color_t WHT = lv_color_make(246,250,255), SHD = lv_color_make(176,188,206);
  lv_color_t CYN = lv_color_make(108,197,255), GRY = lv_color_make(184,194,204);
  lv_color_t YEL = lv_color_make(255,190,40),  CUT = lv_color_hex(PAL_PANEL);
  int lw = S / 16; if (lw < 3) lw = 3;
  switch (t) {
    case WX_SUN:
      if (night) icoMoon(s->cont, cx, cy, (int)(S*0.30f), CUT);
      else { icoSunRays(s, cx, cy, S*0.30f, S*0.45f, S*0.39f, lw); icoSunDisc(s->cont, cx, cy, (int)(S*0.24f)); }
      break;
    case WX_PARTLY: {
      int sx = cx - (int)(S*0.18f), sy = cy - (int)(S*0.17f);
      if (night) icoMoon(s->cont, sx, sy, (int)(S*0.17f), CUT);
      else { icoSunRays(s, sx, sy, S*0.19f, S*0.29f, S*0.25f, lw*2/3 + 1); icoSunDisc(s->cont, sx, sy, (int)(S*0.15f)); }
      icoCloud(s->cont, cx + (int)(S*0.06f), cy + (int)(S*0.12f), (int)(S*0.74f), WHT, SHD);
      break; }
    case WX_CLOUD:
      icoCloud(s->cont, cx, cy, (int)(S*0.80f), WHT, SHD);
      break;
    case WX_FOG:
      icoCloud(s->cont, cx, cy - (int)(S*0.10f), (int)(S*0.72f), WHT, SHD);
      mkLine(s, cx-(int)(S*0.30f), cy+(int)(S*0.26f), cx+(int)(S*0.30f), cy+(int)(S*0.26f), lw, GRY);
      mkLine(s, cx-(int)(S*0.24f), cy+(int)(S*0.36f), cx+(int)(S*0.24f), cy+(int)(S*0.36f), lw, GRY);
      break;
    case WX_RAIN:
      icoCloud(s->cont, cx, cy - (int)(S*0.12f), (int)(S*0.76f), WHT, SHD);
      for (int k = -1; k <= 1; k++) {
        int x = cx + k*(int)(S*0.17f);
        mkLine(s, x, cy+(int)(S*0.20f), x-(int)(S*0.06f), cy+(int)(S*0.38f), lw, CYN);
      }
      break;
    case WX_SNOW:
      icoCloud(s->cont, cx, cy - (int)(S*0.12f), (int)(S*0.76f), WHT, SHD);
      for (int k = -1; k <= 1; k++)
        mkCircle(s->cont, cx + k*(int)(S*0.17f), cy + (int)(S*0.30f) + (k == 0 ? (int)(S*0.06f) : 0),
                 (int)(S*0.045f) + 1, lv_color_white());
      break;
    case WX_STORM:
      icoCloud(s->cont, cx, cy - (int)(S*0.14f), (int)(S*0.78f), WHT, SHD);
      for (int k = -1; k <= 1; k += 2) {
        int x = cx + k*(int)(S*0.21f);
        mkLine(s, x, cy+(int)(S*0.16f), x-(int)(S*0.05f), cy+(int)(S*0.32f), lw, CYN);
      }
      mkLine(s, cx+(int)(S*0.06f), cy+(int)(S*0.10f), cx-(int)(S*0.06f), cy+(int)(S*0.28f), lw, YEL);
      mkLine(s, cx-(int)(S*0.06f), cy+(int)(S*0.28f), cx+(int)(S*0.07f), cy+(int)(S*0.28f), lw, YEL);
      mkLine(s, cx+(int)(S*0.07f), cy+(int)(S*0.28f), cx-(int)(S*0.05f), cy+(int)(S*0.47f), lw, YEL);
      break;
  }
}

/* ---------- a big temperature readout: number + small unit ---------- */
static void mkTemp(TempReadout* t, lv_obj_t* p) {
  t->cont = lv_obj_create(p);
  lv_obj_remove_style_all(t->cont);
  lv_obj_set_size(t->cont, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(t->cont, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(t->cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_clear_flag(t->cont, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  t->num  = mkLabel(t->cont, "--", &font_temp_100, PAL_TEXT);
  t->unit = mkLabel(t->cont, IMPERIAL ? "°F" : "°C", &lv_font_montserrat_28, PAL_TEXT);
  lv_obj_set_style_pad_top(t->unit, 6, 0);
  lv_obj_set_style_pad_left(t->unit, 4, 0);
}
static void setTemp(TempReadout* t, float v, bool valid) {
  lv_color_t c = valid ? tempColor(v) : lv_color_hex(PAL_TEXT);
  char b[8];
  if (valid) snprintf(b, sizeof(b), "%d", (int)lroundf(v)); else strcpy(b, "--");
  lv_label_set_text(t->num, b);
  lv_obj_set_style_text_color(t->num, c, 0);
  lv_obj_set_style_text_color(t->unit, c, 0);
}

/* ---------- main screen objects ---------- */
static lv_obj_t *lblWeekday, *lblDate, *lblTime, *lblAmPm;
static lv_obj_t *lblSrc, *lblWind, *lblCond, *lblHi, *lblLo, *lblOut, *lblHint;
static lv_obj_t *lblRise, *lblSet, *lblRH, *capRise, *capSet;
static TempReadout tCur, tOut;
static WxIconSlot icoCur, icoFc[3];
static lv_obj_t *fcCard[3], *fcDay[3], *fcHiLo[3], *fcRain[3];
static lv_obj_t *staleBadge, *dimOverlay;

/* ---------- day / date sizing ----------
   The day name and date sit beside the clock, and the room they get depends
   on the clock: a two-digit hour (10-12) pushes its left edge ~65 px further
   in. Each line takes the largest size that fits the room left by the
   WIDEST time in the current hour range, so sizes only change at 10:00 and
   at 1:00 - never mid-hour. The date always sits at least one step below
   the day name. "Wednesday" is the longest name, and the one that moves.   */
static const int CLOCK_OFS_R = 96;                 // clock box right edge = SCRN_W - 96
static const int CLOCK_Y     = 4;
static const int CLOCK_MID   = 69;                 // the clock digits' ink runs y 5..133
static const int DD_X = 20, DD_GAP = 14, DD_VGAP = 4;
static const lv_font_t* DAY_FONTS[]  = { &lv_font_montserrat_48, &font_day_44,
                                         &lv_font_montserrat_40, &lv_font_montserrat_32 };
static const int        DAY_SIZES[]  = { 48, 44, 40, 32 };
static const lv_font_t* DATE_FONTS[] = { &lv_font_montserrat_32, &lv_font_montserrat_28,
                                         &lv_font_montserrat_24 };
static const int        DATE_SIZES[] = { 32, 28, 24 };
static int ddRoom[3]  = { 0, 0, 0 };               // [1] 1:00-9:59   [2] 10:00-12:59
static int ddClass    = 0;                         // hour range the lines were last sized for

static int txtW(const char* s, const lv_font_t* f) {
  return lv_txt_get_width(s, strlen(s), f, 0, LV_TEXT_FLAG_NONE);
}

/* the widest the clock gets for any time in hours h0..h1 (kerning included) */
static int widestClock(int h0, int h1) {
  int w = 0; char b[8];
  for (int h = h0; h <= h1; h++)
    for (int m = 0; m < 60; m++) {
      snprintf(b, sizeof(b), "%d:%02d", h, m);
      int x = txtW(b, &font_clock_180);
      if (x > w) w = x;
    }
  return w;
}

/* size and place the day + date for hour range cls (1 or 2 digits) */
static void layoutDayDate(int cls) {
  if (!ddRoom[1]) {                                // once: 267 and 202 px on this build
    int right = SCRN_W - CLOCK_OFS_R - DD_GAP - DD_X;
    ddRoom[1] = right - widestClock(1, 9);
    ddRoom[2] = right - widestClock(10, 12);
    Out.printf("day/date room: %d px (1-9), %d px (10-12)\n", ddRoom[1], ddRoom[2]);
  }
  const char* day  = lv_label_get_text(lblWeekday);
  const char* date = lv_label_get_text(lblDate);
  int room = ddRoom[cls];

  int di = 3;                                      // smallest, if nothing fits
  for (int i = 0; i < 4; i++)
    if (txtW(day, DAY_FONTS[i]) <= room) { di = i; break; }
  int ti = 2;
  for (int i = 0; i < 3; i++)
    if (DATE_SIZES[i] <= DAY_SIZES[di] - 8 && txtW(date, DATE_FONTS[i]) <= room) { ti = i; break; }

  lv_obj_set_style_text_font(lblWeekday, DAY_FONTS[di], 0);
  lv_obj_set_style_text_font(lblDate,    DATE_FONTS[ti], 0);
  int hw = lv_font_get_line_height(DAY_FONTS[di]);
  int hd = lv_font_get_line_height(DATE_FONTS[ti]);
  int y  = CLOCK_MID - (hw + DD_VGAP + hd) / 2;    // the pair centred on the clock digits
  lv_obj_set_pos(lblWeekday, DD_X, y);
  lv_obj_set_pos(lblDate,    DD_X, y + hw + DD_VGAP);
  ddClass = cls;
  Out.printf("day/date: '%s' %d, date %d  (%s)\n", day, DAY_SIZES[di], DATE_SIZES[ti],
                cls == 2 ? "10:00-12:59" : "1:00-9:59");
}

static void gotoPage(Page p);             // defined below, with the pages

static void fc_click_cb(lv_event_t* e) {
  /* An empty card has nothing to open. Without this, a touch in the first
     couple of seconds after power-on (a thumb on the glass while plugging
     in is enough) opened a "No Forecast Data Yet" page that never filled in
     once the weather arrived. */
  if (!haveWeather) return;
  daySel = (int)(intptr_t)lv_event_get_user_data(e);
  gotoPage(PG_DAY);
}

static void navSettings(lv_event_t* e);   // defined below, with the pages

static void buildMain() {
  scrMain = lv_obj_create(NULL);
  lv_obj_t* scr = scrMain;
  lv_obj_remove_style_all(scr);
  lv_obj_set_size(scr, SCRN_W, SCRN_H);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(scr, lv_color_hex(PAL_PAGE), 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  /* ---- clock strip (y 0..150): weekday + date left, big time right ---- */
  /* size and position are set by layoutDayDate() on the first uiClock() */
  lblWeekday = mkLabel(scr, "Connecting...", &lv_font_montserrat_40, PAL_TEXT);
  fixW(lblWeekday, 300, LV_TEXT_ALIGN_LEFT);
  lblDate = mkLabel(scr, "", &lv_font_montserrat_28, PAL_DIM);
  fixW(lblDate, 300, LV_TEXT_ALIGN_LEFT);
  lblTime = mkLabel(scr, "--:--", &font_clock_180, PAL_TEXT);
  fixW(lblTime, 500, LV_TEXT_ALIGN_RIGHT);   // "10:00" is ~470 px in this font
  lv_obj_align(lblTime, LV_ALIGN_TOP_RIGHT, -CLOCK_OFS_R, CLOCK_Y);   // right-anchored: stays put as digits change
  lblAmPm = mkLabel(scr, "", &lv_font_montserrat_28, PAL_ACCENT);
  lv_obj_align(lblAmPm, LV_ALIGN_TOP_RIGHT, -22, 56);

  /* ---- current conditions card (y 154..312) ---- */
  lv_obj_t* cur = mkCard(scr, 20, 150, 760, 164);
  lblSrc = mkLabel(cur, SRC_LABEL, &lv_font_montserrat_16, PAL_RED);
  fixW(lblSrc, 300, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(lblSrc, 22, 10);
  mkTemp(&tCur, cur);
  lv_obj_align(tCur.cont, LV_ALIGN_LEFT_MID, 20, 14);

  lblWind = mkLabel(cur, "", &lv_font_montserrat_20, PAL_DIM);
  fixW(lblWind, 240, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(lblWind, LV_ALIGN_TOP_MID, 0, 8);
  initIconSlot(&icoCur, cur, 76);
  lv_obj_align(icoCur.cont, LV_ALIGN_CENTER, 0, -2);
  /* low on the left, high on the right - coldest to warmest, reading across */
  lblLo = mkLabel(cur, "", &lv_font_montserrat_32, PAL_TEXT);
  lv_label_set_recolor(lblLo, true);
  fixW(lblLo, 110, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(lblLo, LV_ALIGN_CENTER, -95, -14);    // box 230..340, icon starts 342
  lblHi = mkLabel(cur, "", &lv_font_montserrat_32, PAL_TEXT);
  lv_label_set_recolor(lblHi, true);
  fixW(lblHi, 110, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(lblHi, LV_ALIGN_CENTER, 95, -14);     // box 420..530, icon ends 418

  /* Sunrise / condition / Sunset share the bottom line. The longest
     condition string is 13 characters, so 180 px covers every one and
     leaves the sun blocks clear either side. The status messages that
     share this label are much longer, so it widens for those - see
     uiWeather(); the sun blocks are empty whenever one is showing. */
  capRise = mkLabel(cur, "Sunrise", &lv_font_montserrat_16, PAL_DIM);
  fixW(capRise, 125, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(capRise, LV_ALIGN_CENTER, -155, 32);
  lv_obj_add_flag(capRise, LV_OBJ_FLAG_HIDDEN);   // nothing to caption yet
  lblRise = mkLabel(cur, "", &lv_font_montserrat_24, PAL_TEXT);
  fixW(lblRise, 125, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(lblRise, LV_ALIGN_BOTTOM_MID, -155, -10);

  capSet = mkLabel(cur, "Sunset", &lv_font_montserrat_16, PAL_DIM);
  fixW(capSet, 125, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(capSet, LV_ALIGN_CENTER, 155, 32);
  lv_obj_add_flag(capSet, LV_OBJ_FLAG_HIDDEN);
  lblSet = mkLabel(cur, "", &lv_font_montserrat_24, PAL_TEXT);
  fixW(lblSet, 125, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(lblSet, LV_ALIGN_BOTTOM_MID, 155, -10);

  lblCond = mkLabel(cur, "Loading Weather...", &lv_font_montserrat_24, PAL_TEXT);
  fixW(lblCond, 180, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(lblCond, LV_ALIGN_BOTTOM_MID, 0, -10);

  /* heading over the reading, humidity on its own line beneath it - mirrors
     REGIONAL FORECAST on the left */
  lblOut = mkLabel(cur, "OUTDOOR SENSOR", &lv_font_montserrat_20, PAL_ACCENT);
  fixW(lblOut, 220, LV_TEXT_ALIGN_RIGHT);
  lv_obj_align(lblOut, LV_ALIGN_TOP_RIGHT, -22, 8);
  mkTemp(&tOut, cur);
  lv_obj_align(tOut.cont, LV_ALIGN_RIGHT_MID, -20, 8);
  lblRH = mkLabel(cur, "", &lv_font_montserrat_20, PAL_ACCENT);
  fixW(lblRH, 140, LV_TEXT_ALIGN_RIGHT);
  lv_obj_align(lblRH, LV_ALIGN_BOTTOM_RIGHT, -22, -8);

  /* ---- 3-day forecast cards (y 332..454), tappable ---- */
  for (int i = 0; i < 3; i++) {
    int x = 20 + i * 257;
    fcCard[i] = mkCard(scr, x, 338, 246, 116);
    lv_obj_add_flag(fcCard[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(fcCard[i], fc_click_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    fcDay[i] = mkLabel(fcCard[i], "--", &lv_font_montserrat_24, PAL_TEXT);
    lv_obj_set_pos(fcDay[i], 16, 10);
    initIconSlot(&icoFc[i], fcCard[i], 64);
    lv_obj_align(icoFc[i].cont, LV_ALIGN_BOTTOM_LEFT, 12, -8);
    fcHiLo[i] = mkLabel(fcCard[i], "", &lv_font_montserrat_32, PAL_TEXT);
    lv_label_set_recolor(fcHiLo[i], true);
    lv_obj_align(fcHiLo[i], LV_ALIGN_RIGHT_MID, -16, -8);
    fcRain[i] = mkLabel(fcCard[i], "", &lv_font_montserrat_20, PAL_ACCENT);
    fixW(fcRain[i], 140, LV_TEXT_ALIGN_RIGHT);          // "Rain" and "Snow" take turns in it
    lv_obj_align(fcRain[i], LV_ALIGN_BOTTOM_RIGHT, -16, -10);
  }
  lblHint = mkLabel(scr, "Tap A Day For Details", &lv_font_montserrat_16, PAL_DIM);
  lv_obj_align(lblHint, LV_ALIGN_BOTTOM_MID, 0, -4);

  /* ---- gear in the top-right corner, above the AM/PM (generous touch area) ---- */
  lv_obj_t* gear = mkLabel(scr, LV_SYMBOL_SETTINGS, &lv_font_montserrat_28, PAL_DIM);
  lv_obj_align(gear, LV_ALIGN_TOP_RIGHT, -26, 12);
  lv_obj_add_flag(gear, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(gear, 30);
  lv_obj_add_event_cb(gear, navSettings, LV_EVENT_CLICKED, nullptr);

  /* ---- stale-data badge in the gap between the panels (hidden until needed) ---- */
  staleBadge = lv_obj_create(scr);
  lv_obj_remove_style_all(staleBadge);
  lv_obj_set_size(staleBadge, 20, 20);
  lv_obj_set_style_radius(staleBadge, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(staleBadge, lv_color_hex(PAL_AMBER), 0);
  lv_obj_set_style_bg_opa(staleBadge, LV_OPA_COVER, 0);
  lv_obj_align(staleBadge, LV_ALIGN_TOP_MID, 0, 316);
  lv_obj_t* ex = mkLabel(staleBadge, "!", &lv_font_montserrat_16, 0x3a2800);
  lv_obj_center(ex);
  lv_obj_clear_flag(staleBadge, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(staleBadge, LV_OBJ_FLAG_HIDDEN);

  lv_scr_load(scrMain);
}

/* ---------- update the clock strip (called once a second) ---------- */
static void uiClock() {
  static char lastTime[12] = "", lastDate[24] = "";
  time_t utc = time(nullptr);
  bool ok = (utc > 1700000000) && g_haveOffset;
  if (!ok) {
    if (strcmp(lastTime, "--:--")) {
      lv_label_set_text(lblTime, "--:--"); lv_label_set_text(lblAmPm, "");
      lv_label_set_text(lblWeekday, "Connecting..."); lv_label_set_text(lblDate, "");
      strcpy(lastTime, "--:--"); lastDate[0] = 0;
      layoutDayDate(1);                              // the clock shows only a colon here
    }
    return;
  }
  time_t local = utc + g_tzoff; struct tm t; gmtime_r(&local, &t);
  int h12 = t.tm_hour % 12; if (!h12) h12 = 12;
  char b[24];
  snprintf(b, sizeof(b), "%d:%02d", h12, t.tm_min);
  if (strcmp(b, lastTime)) {                        // only touch the big label when it changes
    lv_label_set_text(lblTime, b); strcpy(lastTime, b);
    lv_label_set_text(lblAmPm, t.tm_hour < 12 ? "AM" : "PM");
  }
  snprintf(b, sizeof(b), "%s %d, %d", MON[t.tm_mon], t.tm_mday, t.tm_year + 1900);
  bool newDate = strcmp(b, lastDate) != 0;
  if (newDate) {
    lv_label_set_text(lblDate, b); strcpy(lastDate, b);
    lv_label_set_text(lblWeekday, WDAY[t.tm_wday]);
  }
  int cls = (h12 >= 10) ? 2 : 1;                     // a two-digit hour widens the clock
  if (newDate || cls != ddClass) layoutDayDate(cls);
}

/* ---------- the right-hand reading: outdoor, then indoor, every SENSOR_SWAP_MS ----------
   Only sensors with a recent reading take part; with one, it just stays.  */
static int      sensShow = 0;                      // SENS_OUT or SENS_IN
static uint32_t sensSwapMs = 0;
static bool     sensWasValid[2] = { false, false };
static uint32_t sStaleAt[2] = { 0, 0 };            // the sLastMs value already judged stale

/* Latched: once a reading is stale it stays stale until a new packet changes
   sLastMs. A plain age check would wrap after 24.8 days and call a long-gone
   sensor's last reading fresh again. (Called every loop pass, so the latch
   always lands long before that.) */
static bool sensValid(int i) {
  uint32_t t = sLastMs[i];
  if (!t || t == sStaleAt[i]) return false;
  if ((int32_t)(millis() - t) >= (int32_t)SENSOR_STALE_MS) { sStaleAt[i] = t; return false; }
  return true;
}

static void uiSensor() {
  bool vo = sensValid(SENS_OUT), vi = sensValid(SENS_IN);
  if (!vi)      sensShow = SENS_OUT;
  else if (!vo) sensShow = SENS_IN;
  int  i = sensShow;
  bool v = (i == SENS_OUT) ? vo : vi;
  uint32_t col = (i == SENS_OUT) ? PAL_ACCENT : PAL_INDOOR;
  lv_label_set_text(lblOut, i == SENS_OUT ? "OUTDOOR SENSOR" : "INDOOR SENSOR");
  lv_obj_set_style_text_color(lblOut, lv_color_hex(col), 0);
  lv_obj_set_style_text_color(lblRH,  lv_color_hex(col), 0);
  char b[16];
  if (v && sHum[i] >= 0) { snprintf(b, sizeof(b), "RH %d%%", sHum[i]); lv_label_set_text(lblRH, b); }
  else                     lv_label_set_text(lblRH, "");
  setTemp(&tOut, sTemp[i], v && !isnan(sTemp[i]));
  sensWasValid[SENS_OUT] = vo; sensWasValid[SENS_IN] = vi;
}

/* every loop pass: swap while both have readings, and redraw the moment a
   reading goes stale or first arrives */
static void uiSensorTick() {
  bool vo = sensValid(SENS_OUT), vi = sensValid(SENS_IN);
  if (vo != sensWasValid[SENS_OUT] || vi != sensWasValid[SENS_IN]) {
    sensSwapMs = millis(); uiSensor(); return;
  }
  if (vo && vi && (int32_t)(millis() - sensSwapMs) >= (int32_t)SENSOR_SWAP_MS) {
    sensSwapMs = millis();
    sensShow ^= 1;
    uiSensor();
  }
}

/* The chance a forecast day shows. On a day with snow in its forecast it is
   the likelier of rain and snow (true = snow); any other day, the plain
   chance of precipitation as rain, exactly as before 2.13. */
static bool dayPrecip(int i, int* pct) {
  if (fcSnowy[i] && fcPrecSnow[i] >= 0 && fcPrecRain[i] >= 0) {
    bool snow = fcPrecSnow[i] >= fcPrecRain[i];
    *pct = snow ? fcPrecSnow[i] : fcPrecRain[i];
    return snow;
  }
  *pct = fcPrec[i];
  return false;
}

/* ---------- push the weather + forecast data into the widgets ---------- */
static void uiWeather() {
  const char* txt; WxType ic;
  char b[64];
  uiSensor();          // first: the sensors don't depend on the internet weather
  /* name the web reading after the town, so it contrasts with the sensor */
  {
    char t[24];
    if (SRC_LABEL[0]) strncpy(t, SRC_LABEL, sizeof(t));
    else {
      size_t i = 0;
      while (i < sizeof(t) - 1 && g_place[i] && g_place[i] != ',') {
        char c = g_place[i];
        t[i] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
        i++;
      }
      t[i] = 0;
      if (!i) strcpy(t, "REGIONAL");
    }
    t[sizeof(t)-1] = 0;
    lv_label_set_text(lblSrc, t);
  }

  if (!haveWeather) {
    lv_obj_set_width(lblCond, 460);
    lv_label_set_text(lblCond, haveWifiCfg() ? "Loading Weather..." : "No Wi-Fi Set Up - See Settings");
    return;
  }

  wmo(curCode, &txt, &ic);
  setTemp(&tCur, curTemp, true);
  lv_label_set_text(lblCond, txt);
  snprintf(b, sizeof(b), "Wind %d %s", (int)lroundf(curWind), IMPERIAL ? "mph" : "km/h");
  lv_label_set_text(lblWind, b);
  /* narrow between the sun blocks for a condition, wide for a status line */
  lv_obj_set_width(lblCond, haveWeather ? 180 : 460);

  if (todayRise[0]) { lv_label_set_text(lblRise, todayRise); lv_obj_clear_flag(capRise, LV_OBJ_FLAG_HIDDEN); }
  if (todaySet[0])  { lv_label_set_text(lblSet,  todaySet);  lv_obj_clear_flag(capSet,  LV_OBJ_FLAG_HIDDEN); }

  snprintf(b, sizeof(b), "H  #%06x %d#", (unsigned)hexFor(todayHi), (int)lroundf(todayHi));
  lv_label_set_text(lblHi, b);
  snprintf(b, sizeof(b), "L  #%06x %d#", (unsigned)hexFor(todayLo), (int)lroundf(todayLo));
  lv_label_set_text(lblLo, b);
  buildIcon(&icoCur, ic, curIsDay == 0, 88);              // crescent moon on clear/partly nights


  time_t nu = time(nullptr); bool tw = (nu > 1700000000); int todayW = 0;
  if (tw) { time_t lo = nu + g_tzoff; struct tm tt; gmtime_r(&lo, &tt); todayW = tt.tm_wday; }
  for (int i = 0; i < 3; i++) {
    wmo(fcCode[i], &txt, &ic);
    if (tw) {
      time_t fd = nu + g_tzoff + (time_t)(i + 1) * 86400; struct tm ft; gmtime_r(&fd, &ft);
      int dom = ft.tm_mday;
      const char* suf = (dom >= 11 && dom <= 13) ? "th" : (dom % 10 == 1) ? "st"
                      : (dom % 10 == 2) ? "nd" : (dom % 10 == 3) ? "rd" : "th";
      snprintf(b, sizeof(b), "%s %d%s", WDS[(todayW + i + 1) % 7], dom, suf);
    } else strcpy(b, "--");
    lv_label_set_text(fcDay[i], b);
    buildIcon(&icoFc[i], ic, false, 64);
    snprintf(b, sizeof(b), "#%06x %d# / #%06x %d#",
             (unsigned)hexFor(fcHi[i]), (int)lroundf(fcHi[i]), (unsigned)PAL_DIM, (int)lroundf(fcLo[i]));
    lv_label_set_text(fcHiLo[i], b);
    int pc; bool sn = dayPrecip(i, &pc);
    if (pc >= 0) { snprintf(b, sizeof(b), "%s %d%%", sn ? "Snow" : "Rain", pc); lv_label_set_text(fcRain[i], b); }
    else lv_label_set_text(fcRain[i], "");
    lv_obj_set_style_text_color(fcRain[i], lv_color_hex(sn ? PAL_SNOW : PAL_ACCENT), 0);
  }
}

static void uiStale() {
  if (weatherStale()) lv_obj_clear_flag(staleBadge, LV_OBJ_FLAG_HIDDEN);
  else                lv_obj_add_flag(staleBadge, LV_OBJ_FLAG_HIDDEN);
}

/* ===================================================================
   ======================= BRIGHTNESS (0-100%) =======================
   =================================================================== */

/* Interpolate through the seven proven levels. 100% = blValues[0] (full),
   0% = the hardware floor plus the pixel overlay. Everything between is a
   straight blend of the two neighbouring anchors, so the slider tracks the
   same curve the old stepped control did. */
void setBrightnessPct(int pct) {
  if (pct < 0)   pct = 0;
  if (pct > 100) pct = 100;
  g_blPct = pct;

  float f = (100 - pct) / 100.0f * (blCount - 1);     // 0 at 100%, 6 at 0%
  int   i = (int)f;
  if (i > blCount - 2) i = blCount - 2;
  float t = f - i;

  uint8_t  bv = (uint8_t)lroundf(blValues[i] + (blValues[i+1] - blValues[i]) * t);
  lv_opa_t op = (lv_opa_t)lroundf(blDimOpa[i] + (blDimOpa[i+1] - blDimOpa[i]) * t);

  backlight(bv);
  if (dimOverlay) lv_obj_set_style_bg_opa(dimOverlay, op, 0);
}

void saveDisp() {
  Preferences p; p.begin("disp", false);
  p.putInt("pct", g_blPct);
  p.putInt("day", g_dayPct);
  p.putInt("night", g_nightPct);
  p.putBool("auto", g_autoDim);
  p.end();
}
void loadDisp() {
  Preferences p; p.begin("disp", true);
  g_blPct    = p.getInt("pct",   DEF_DAY_PCT);
  g_dayPct   = p.getInt("day",   DEF_DAY_PCT);
  g_nightPct = p.getInt("night", DEF_NIGHT_PCT);
  g_autoDim  = p.getBool("auto", true);
  p.end();
}

/* ===================================================================
   ===================== SETTINGS + INFO PAGES =======================
   =================================================================== */

/* live widgets on the Settings page (null whenever it isn't open) */
static lv_obj_t *stNet, *stStat, *stSig, *stIp, *stMac;
static lv_obj_t *stGovee, *stGoveeIn, *stHeap, *stBriVal, *stBriCap, *stBriSld, *stLoc;
static lv_obj_t *stDiag;                 // the Diagnostics button's label

/* one sensor's latest reading, for the Settings device card */
static void sensLine(char* b, size_t n, int i) {
  if (!sensValid(i)) { snprintf(b, n, "%s", sLastMs[i] ? "No Recent Reading" : "No Reading Yet"); return; }
  snprintf(b, n, "%d%s   RH %d%%   Batt %d%%   %lus Ago", (int)lroundf(sTemp[i]),
           IMPERIAL ? "°F" : "°C", sHum[i], sBatt[i], (unsigned long)((millis() - sLastMs[i]) / 1000));
}
/* live widgets on the Info page */
static lv_obj_t *inUpd, *inRtc;

static void gotoPage(Page p);

static void navMain(lv_event_t* e)     { gotoPage(PG_MAIN); }
static void navSettings(lv_event_t* e) { gotoPage(PG_SETTINGS); }
static void navInfo(lv_event_t* e)     { gotoPage(PG_INFO); }
static void navWifi(lv_event_t* e)     { gotoPage(PG_WIFI); }
static void navLoc(lv_event_t* e)      { gotoPage(PG_LOC); }
static void navDiag(lv_event_t* e)     { gotoPage(PG_DIAG); }

/* the Diagnostics button: amber, with a warning sign, while there's a
   warning in the log you haven't looked at */
static void diagBtnSync() {
  if (!stDiag) return;
  bool news = g_log.warnSeq != g_log.seenSeq;
  lv_label_set_text(stDiag, news ? LV_SYMBOL_WARNING "  Diagnostics" : "Diagnostics");
  lv_obj_set_style_text_color(stDiag, lv_color_hex(news ? PAL_AMBER : PAL_TEXT), 0);
}

/* which slot the slider is currently writing to */
static void briCaption() {
  if (!stBriCap) return;
  if (!g_autoDim)          lv_label_set_text(stBriCap, "Auto Dim Off - This Setting Stays Put");
  else if (dimPeriod == 1) lv_label_set_text(stBriCap, "Saving As Your Night Brightness (8 PM To 6 AM)");
  else                     lv_label_set_text(stBriCap, "Saving As Your Day Brightness (6 AM To 8 PM)");
}

/* push g_blPct back into the slider + readout (after auto-dim moves it) */
static void briSync() {
  if (stBriSld) lv_slider_set_value(stBriSld, g_blPct, LV_ANIM_OFF);
  if (stBriVal) { char b[8]; snprintf(b, sizeof(b), "%d%%", g_blPct); lv_label_set_text(stBriVal, b); }
  briCaption();
}

static void bri_cb(lv_event_t* e) {
  int v = lv_slider_get_value(lv_event_get_target(e));
  setBrightnessPct(v);
  if (stBriVal) { char b[8]; snprintf(b, sizeof(b), "%d%%", v); lv_label_set_text(stBriVal, b); }
  if (dimPeriod == 1) g_nightPct = v; else g_dayPct = v;
}
static void bri_done_cb(lv_event_t* e) {     // write flash once, on release
  saveDisp();
  Out.printf("brightness %d%% (day %d, night %d)\n", g_blPct, g_dayPct, g_nightPct);
}
/* work out which period we're in and apply its brightness right now */
void applyDimNow() {
  if (!g_autoDim || time(nullptr) <= 1700000000) return;
  time_t lo = time(nullptr) + g_tzoff; struct tm tt; gmtime_r(&lo, &tt);
  dimPeriod = (tt.tm_hour >= NIGHT_HOUR || tt.tm_hour < DAY_HOUR) ? 1 : 0;
  setBrightnessPct(dimPeriod ? g_nightPct : g_dayPct);
}
static void auto_cb(lv_event_t* e) {
  g_autoDim = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
  applyDimNow();          // switching it back on takes effect immediately
  briSync();
  saveDisp();
  Out.printf("auto-dim %s\n", g_autoDim ? "on" : "off");
}

/* a blank page with the standard background, a back button and a title */
static lv_obj_t* mkPage(const char* title, lv_event_cb_t backCb, bool showVer) {
  lv_obj_t* s = lv_obj_create(NULL);
  lv_obj_remove_style_all(s);
  lv_obj_set_size(s, SCRN_W, SCRN_H);
  lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s, lv_color_hex(PAL_PAGE), 0);
  lv_obj_clear_flag(s, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* b = mkCard(s, 20, 14, 130, 44);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, backCb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* bl = mkLabel(b, LV_SYMBOL_LEFT "  Back", &lv_font_montserrat_20, PAL_TEXT);
  lv_obj_center(bl);

  lv_obj_t* t = mkLabel(s, title, &lv_font_montserrat_40, PAL_TEXT);
  lv_obj_set_pos(t, 172, 12);
  if (showVer) {          // long titles would run into it, so Info only
    lv_obj_t* v = mkLabel(s, FW_VERSION, &lv_font_montserrat_14, PAL_DIM);
    lv_obj_align(v, LV_ALIGN_TOP_RIGHT, -24, 32);
  }
  return s;
}

/* ---------- Settings ---------- */
static void uiSettingsTick();
static lv_obj_t* buildSettings() {
  char b[80];
  bool conn = (WiFi.status() == WL_CONNECTED);
  lv_obj_t* s = mkPage("Settings", navMain, false);

  /* Info button, top right */
  lv_obj_t* ib = mkCard(s, 640, 14, 140, 44);
  lv_obj_add_flag(ib, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(ib, navInfo, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* il = mkLabel(ib, "Info  " LV_SYMBOL_RIGHT, &lv_font_montserrat_20, PAL_TEXT);
  lv_obj_center(il);

  /* Diagnostics button, left of Info */
  lv_obj_t* dgb = mkCard(s, 444, 14, 182, 44);
  lv_obj_add_flag(dgb, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(dgb, navDiag, LV_EVENT_CLICKED, nullptr);
  stDiag = mkLabel(dgb, "", &lv_font_montserrat_20, PAL_TEXT);
  fixW(stDiag, 172, LV_TEXT_ALIGN_CENTER);
  lv_obj_center(stDiag);
  diagBtnSync();

  /* ---- Wi-Fi card ---- */
  lv_obj_t* w = mkCard(s, 20, 72, 370, 198);
  lv_obj_t* wh = mkLabel(w, "Wi-Fi", &lv_font_montserrat_24, PAL_ACCENT);
  lv_obj_set_pos(wh, 20, 10);
  lv_obj_t* g = mkLabel(w, LV_SYMBOL_SETTINGS, &lv_font_montserrat_28, PAL_ACCENT);
  lv_obj_align(g, LV_ALIGN_TOP_RIGHT, -18, 10);
  lv_obj_add_flag(g, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(g, 28);
  lv_obj_add_event_cb(g, navWifi, LV_EVENT_CLICKED, nullptr);

  snprintf(b, sizeof(b), "Network: %s", conn ? WiFi.SSID().c_str() : g_ssid);
  stNet = mkLabel(w, b, &lv_font_montserrat_20, PAL_TEXT);
  fixW(stNet, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stNet, 20, 44);            // level with "Board:" (2.17)

  stStat = mkLabel(w, conn ? "Status: Connected" : "Status: Not Connected",
                   &lv_font_montserrat_20, conn ? PAL_ACCENT : PAL_DIM);
  fixW(stStat, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stStat, 20, 74);

  snprintf(b, sizeof(b), "Signal: %d%%", conn ? rssiToPct(WiFi.RSSI()) : 0);
  stSig = mkLabel(w, conn ? b : "Signal: --", &lv_font_montserrat_20, PAL_TEXT);
  fixW(stSig, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stSig, 20, 104);

  snprintf(b, sizeof(b), "IP: %s", conn ? WiFi.localIP().toString().c_str() : "--");
  stIp = mkLabel(w, b, &lv_font_montserrat_20, PAL_TEXT);
  fixW(stIp, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stIp, 20, 134);

  snprintf(b, sizeof(b), "MAC: %s", WiFi.macAddress().c_str());
  stMac = mkLabel(w, b, &lv_font_montserrat_14, PAL_DIM);
  lv_obj_set_pos(stMac, 20, 166);           // level with "Free Memory:"

  /* ---- Device card ---- */
  lv_obj_t* d = mkCard(s, 410, 72, 370, 198);
  lv_obj_t* dh = mkLabel(d, "Device", &lv_font_montserrat_24, PAL_ACCENT);
  lv_obj_set_pos(dh, 20, 10);

  snprintf(b, sizeof(b), "Board: %s", BOARD_REV);
  lv_obj_t* db = mkLabel(d, b, &lv_font_montserrat_20, PAL_TEXT);
  lv_obj_set_pos(db, 20, 44);

  /* two lines per sensor: name and address, then its latest reading */
  lv_obj_t* so1 = mkLabel(d, "Outdoor", &lv_font_montserrat_14, PAL_ACCENT);
  lv_obj_set_pos(so1, 20, 76);
  lv_obj_t* so2 = mkLabel(d, strlen(GOVEE_MAC) ? macUp(GOVEE_MAC) : "Any Govee", &lv_font_montserrat_14, PAL_TEXT);
  lv_obj_set_pos(so2, 92, 76);
  stGovee = mkLabel(d, "", &lv_font_montserrat_14, PAL_DIM);
  fixW(stGovee, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stGovee, 20, 94);

  lv_obj_t* si1 = mkLabel(d, "Indoor", &lv_font_montserrat_14, PAL_INDOOR);
  lv_obj_set_pos(si1, 20, 118);
  lv_obj_t* si2 = mkLabel(d, strlen(GOVEE_MAC_IN) ? macUp(GOVEE_MAC_IN) : "Not Set",
                          &lv_font_montserrat_14, strlen(GOVEE_MAC_IN) ? PAL_TEXT : PAL_DIM);
  lv_obj_set_pos(si2, 92, 118);
  stGoveeIn = mkLabel(d, "", &lv_font_montserrat_14, PAL_DIM);
  fixW(stGoveeIn, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stGoveeIn, 20, 136);

  stHeap = mkLabel(d, "", &lv_font_montserrat_14, PAL_DIM);
  fixW(stHeap, 330, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stHeap, 20, 166);

  /* ---- Brightness card ---- */
  lv_obj_t* br = mkCard(s, 20, 282, 760, 102);
  lv_obj_t* bh = mkLabel(br, "Brightness", &lv_font_montserrat_24, PAL_ACCENT);
  lv_obj_set_pos(bh, 20, 8);

  snprintf(b, sizeof(b), "%d%%", g_blPct);
  stBriVal = mkLabel(br, b, &lv_font_montserrat_28, PAL_TEXT);
  fixW(stBriVal, 120, LV_TEXT_ALIGN_RIGHT);
  lv_obj_align(stBriVal, LV_ALIGN_TOP_RIGHT, -20, 6);

  stBriSld = lv_slider_create(br);
  lv_obj_set_pos(stBriSld, 22, 48);
  lv_obj_set_size(stBriSld, 712, 16);
  lv_slider_set_range(stBriSld, 0, 100);
  lv_slider_set_value(stBriSld, g_blPct, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(stBriSld, lv_color_hex(PAL_LINE), LV_PART_MAIN);
  lv_obj_set_style_bg_color(stBriSld, lv_color_hex(PAL_ACCENT), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(stBriSld, lv_color_hex(PAL_TEXT), LV_PART_KNOB);
  lv_obj_set_style_pad_all(stBriSld, 9, LV_PART_KNOB);
  lv_obj_set_ext_click_area(stBriSld, 22);
  lv_obj_add_event_cb(stBriSld, bri_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(stBriSld, bri_done_cb, LV_EVENT_RELEASED, nullptr);

  stBriCap = mkLabel(br, "", &lv_font_montserrat_14, PAL_DIM);
  fixW(stBriCap, 600, LV_TEXT_ALIGN_LEFT);
  lv_obj_set_pos(stBriCap, 22, 76);
  briCaption();

  /* ---- Auto-dim card ---- */
  lv_obj_t* a = mkCard(s, 20, 396, 370, 68);
  lv_obj_t* al = mkLabel(a, "Auto Dim At Night", &lv_font_montserrat_20, PAL_TEXT);
  lv_obj_set_pos(al, 20, 10);
  lv_obj_t* as = mkLabel(a, "8 PM To 6 AM", &lv_font_montserrat_14, PAL_DIM);
  lv_obj_set_pos(as, 20, 38);
  lv_obj_t* sw = lv_switch_create(a);
  lv_obj_set_size(sw, 70, 36);
  lv_obj_align(sw, LV_ALIGN_RIGHT_MID, -18, 0);
  lv_obj_set_style_bg_color(sw, lv_color_hex(PAL_LINE), LV_PART_MAIN);
  lv_obj_set_style_bg_color(sw, lv_color_hex(PAL_ACCENT), LV_PART_INDICATOR | LV_STATE_CHECKED);
  if (g_autoDim) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw, auto_cb, LV_EVENT_VALUE_CHANGED, nullptr);

  /* ---- Location card ---- */
  lv_obj_t* lc = mkCard(s, 410, 396, 370, 68);
  lv_obj_add_flag(lc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(lc, navLoc, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* lh = mkLabel(lc, "Location", &lv_font_montserrat_14, PAL_ACCENT);
  lv_obj_set_pos(lh, 20, 8);
  snprintf(b, sizeof(b), "%s  -  %s", g_zip, g_place);      // as Info and Location write it (2.16)
  stLoc = mkLabel(lc, b, &lv_font_montserrat_20, PAL_TEXT);
  lv_label_set_long_mode(stLoc, LV_LABEL_LONG_DOT);           // a very long town ends in "..."
  lv_obj_set_size(stLoc, 330, lv_font_get_line_height(&lv_font_montserrat_20));
  lv_obj_set_pos(stLoc, 20, 30);
  lv_obj_t* lt = mkLabel(lc, "Tap To Change", &lv_font_montserrat_14, PAL_DIM);
  lv_obj_align(lt, LV_ALIGN_TOP_RIGHT, -16, 8);               // beside "Location", clear of the place (2.17)

  uiSettingsTick();                // the live lines filled in now, not a second from now (2.16)
  return s;
}

/* refresh the values that move while Settings is open */
static void uiSettingsTick() {
  char b[80];
  bool conn = (WiFi.status() == WL_CONNECTED);
  if (stNet)  { snprintf(b, sizeof(b), "Network: %s", conn ? WiFi.SSID().c_str() : g_ssid);
                lv_label_set_text(stNet, b); }
  if (stStat) { lv_label_set_text(stStat, conn ? "Status: Connected" : "Status: Not Connected");
                lv_obj_set_style_text_color(stStat, lv_color_hex(conn ? PAL_ACCENT : PAL_DIM), 0); }
  if (stSig)  { if (conn) { snprintf(b, sizeof(b), "Signal: %d%%", rssiToPct(WiFi.RSSI()));
                            lv_label_set_text(stSig, b); }
                else lv_label_set_text(stSig, "Signal: --"); }
  if (stIp)   { snprintf(b, sizeof(b), "IP: %s", conn ? WiFi.localIP().toString().c_str() : "--");
                lv_label_set_text(stIp, b); }
  if (stGovee) {
    if (GOVEE_MAC[0] && !macValid(GOVEE_MAC)) strcpy(b, "Check Address: AA:BB:CC:DD:EE:FF");
    else                                      sensLine(b, sizeof(b), SENS_OUT);
    lv_label_set_text(stGovee, b);
  }
  if (stGoveeIn) {
    if (macValid(GOVEE_MAC_IN))      sensLine(b, sizeof(b), SENS_IN);
    else if (GOVEE_MAC_IN[0])        strcpy(b, "Check Address: AA:BB:CC:DD:EE:FF");
    else if (g_nearMac[0])           snprintf(b, sizeof(b), "Nearby: %s   %d%s", macUp(g_nearMac),
                                              (int)lroundf(g_nearTemp), IMPERIAL ? "°F" : "°C");
    else if (g_scanCount <= DISCOVER_SCANS) strcpy(b, "Listening For Sensors...");
    else                             strcpy(b, "No Other Govee Heard");
    lv_label_set_text(stGoveeIn, b);
  }
  if (stHeap) { snprintf(b, sizeof(b), "Free Memory: %u KB", ESP.getFreeHeap() / 1024);
                lv_label_set_text(stHeap, b); }
  diagBtnSync();
}

/* ---------- Info ---------- */
static lv_obj_t* buildInfo() {
  char b[80];
  lv_obj_t* s = mkPage("Info", navSettings, true);

  /* ---- sources ---- */
  lv_obj_t* src = mkCard(s, 20, 72, 370, 344);
  lv_obj_t* l;
  l = mkLabel(src, "Time Server (NTP)", &lv_font_montserrat_20, PAL_ACCENT); lv_obj_set_pos(l, 20, 14);
  l = mkLabel(src, "pool.ntp.org",  &lv_font_montserrat_20, PAL_TEXT); lv_obj_set_pos(l, 20, 46);
  l = mkLabel(src, "time.nist.gov", &lv_font_montserrat_20, PAL_TEXT); lv_obj_set_pos(l, 20, 74);
  inRtc = mkLabel(src, g_rtcOk ? "Backup RTC: Keeping Time" : "Backup RTC: Not Set",
                  &lv_font_montserrat_14, g_rtcOk ? PAL_TEXT : PAL_DIM);
  lv_obj_set_pos(inRtc, 20, 104);

  l = mkLabel(src, "Weather / Temp Data", &lv_font_montserrat_20, PAL_ACCENT); lv_obj_set_pos(l, 20, 140);
  l = mkLabel(src, "api.open-meteo.com", &lv_font_montserrat_20, PAL_TEXT);    lv_obj_set_pos(l, 20, 172);
  l = mkLabel(src, "Open-Meteo (No API Key)", &lv_font_montserrat_14, PAL_DIM); lv_obj_set_pos(l, 20, 200);

  l = mkLabel(src, "Location", &lv_font_montserrat_20, PAL_ACCENT); lv_obj_set_pos(l, 20, 236);
  snprintf(b, sizeof(b), "%s  -  %s", g_zip, g_place);
  l = mkLabel(src, b, &lv_font_montserrat_20, PAL_TEXT); lv_obj_set_pos(l, 20, 268);
  snprintf(b, sizeof(b), "Lat %.4f", g_lat);
  l = mkLabel(src, b, &lv_font_montserrat_16, PAL_DIM); lv_obj_set_pos(l, 20, 296);
  snprintf(b, sizeof(b), "Lon %.4f", g_lon);
  l = mkLabel(src, b, &lv_font_montserrat_16, PAL_DIM); lv_obj_set_pos(l, 190, 296);

  /* ---- 25-band temperature scale ---- */
  lv_obj_t* sc = mkCard(s, 410, 72, 370, 344);
  l = mkLabel(sc, "Temp Color Scale (°F)", &lv_font_montserrat_20, PAL_ACCENT);
  lv_obj_set_pos(l, 20, 14);

  struct Band { const char* lbl; int rep; };
  static const Band bands[] = {
    {"100+",105},{"95-99",97},{"90-94",92},{"85-89",87},{"80-84",82},
    {"75-79",77},{"70-74",72},{"65-69",67},{"60-64",62},{"55-59",57},
    {"50-54",52},{"45-49",47},{"40-44",42},{"35-39",37},{"30-34",32},
    {"25-29",27},{"20-24",22},{"15-19",17},{"10-14",12},{"5-9",7},
    {"0-4",2},{"-1 To -5",-3},{"-6 To -10",-8},{"-11 To -15",-13},{"-16 & Below",-20}
  };
  for (int i = 0; i < 25; i++) {
    int col = i / 13, row = i % 13;
    int x = 20 + col * 172, y = 50 + row * 22;
    lv_obj_t* sw2 = lv_obj_create(sc);
    lv_obj_remove_style_all(sw2);
    lv_obj_set_pos(sw2, x, y); lv_obj_set_size(sw2, 34, 16);
    lv_obj_set_style_bg_color(sw2, lv_color_hex(hexForF(bands[i].rep)), 0);
    lv_obj_set_style_bg_opa(sw2, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(sw2, 3, 0);
    lv_obj_t* bl2 = mkLabel(sc, bands[i].lbl, &lv_font_montserrat_14, PAL_TEXT);
    lv_obj_set_pos(bl2, x + 42, y + 1);
  }

  /* ---- footer ---- */
  inUpd = mkLabel(s, g_lastUpdate[0] ? g_lastUpdate : "Updated --",
                  &lv_font_montserrat_20, weatherStale() ? PAL_AMBER : PAL_TEXT);
  fixW(inUpd, 500, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(inUpd, LV_ALIGN_BOTTOM_MID, 0, -34);
  l = mkLabel(s, "Tap Back For Settings", &lv_font_montserrat_14, PAL_DIM);
  lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -10);
  return s;
}

static void uiInfoTick() {
  if (inUpd) {
    lv_label_set_text(inUpd, g_lastUpdate[0] ? g_lastUpdate : "Updated --");
    lv_obj_set_style_text_color(inUpd, lv_color_hex(weatherStale() ? PAL_AMBER : PAL_TEXT), 0);
  }
  if (inRtc) {
    lv_label_set_text(inRtc, g_rtcOk ? "Backup RTC: Keeping Time" : "Backup RTC: Not Set");
  }
}

/* ===================================================================
   ======================== DIAGNOSTICS PAGE =========================
   ===================================================================
   Left: status, refreshed every second. Right: the event log, newest
   first, a page of DG_ROWS lines at a time.                           */
static const int DG_ROWS = 16;
static const int DG_N    = 12;
static const char* DG_KEY[DG_N] = { "Running", "Last Restart", "Bad Restarts",
                                    "Wi-Fi", "Wi-Fi Drops", "Web Page", "Weather", "Fetch Errors",
                                    "Outdoor", "Indoor", "Free Memory", "Screen Memory" };
static lv_obj_t *dgVal[DG_N], *dgTimes, *dgMsgs, *dgPageLbl;
static int      dgPage = 0;
static uint32_t dgShownSeq = 0;
static const int DG_MSG_W = 228;          // the message column, px

static void dgSet(int k, const char* txt, uint32_t col) {
  if (!dgVal[k]) return;
  lv_label_set_text(dgVal[k], txt);
  lv_obj_set_style_text_color(dgVal[k], lv_color_hex(col), 0);
}

/* append to a fixed buffer, never past its end */
static void catf(char* buf, size_t cap, int* pos, const char* fmt, ...) {
  if (*pos >= (int)cap - 1) return;
  va_list ap; va_start(ap, fmt);
  int n = vsnprintf(buf + *pos, cap - *pos, fmt, ap);
  va_end(ap);
  if (n > 0) *pos = (*pos + n < (int)cap - 1) ? *pos + n : (int)cap - 1;
}

static void dgRenderLog() {
  if (!dgMsgs) return;
  dgShownSeq = g_log.seq;
  int total = logOrdered(), n = 0;
  int pages = total ? (total + DG_ROWS - 1) / DG_ROWS : 1;
  if (dgPage >= pages) dgPage = pages - 1;
  if (dgPage < 0) dgPage = 0;
  LogEntry* snap = g_logView + dgPage * DG_ROWS;
  n = total - dgPage * DG_ROWS; if (n > DG_ROWS) n = DG_ROWS; if (n < 0) n = 0;

  static char tBuf[DG_ROWS * 24], mBuf[DG_ROWS * (LOG_LEN + 20)];
  int tp = 0, mp = 0;
  tBuf[0] = mBuf[0] = 0;
  for (int r = 0; r < n; r++) {
    LogEntry& e = snap[r];
    char w[20];
    if (e.lvl & 2) w[0] = 0;                                     // a detail: no time of its own
    else if (e.utc) whenTxt(e.utc, w, sizeof(w));
    else       snprintf(w, sizeof(w), "Boot+%lus", (unsigned long)e.up);
    catf(tBuf, sizeof(tBuf), &tp, "%s%s", r ? "\n" : "", w);

    /* one line each, never wrapped - so cut a long one down to fit */
    char m[LOG_LEN + 4];
    snprintf(m, sizeof(m), "%s", e.msg);
    for (char* c = m; *c; c++) if (*c == '#') *c = ' ';          // # starts a colour code
    if (txtW(m, &lv_font_montserrat_14) > DG_MSG_W) {
      int len = strlen(m);
      while (len > 0) {
        m[len] = 0; strcat(m, "...");
        if (txtW(m, &lv_font_montserrat_14) <= DG_MSG_W) break;
        m[len] = 0; len--;
      }
    }
    if (e.lvl & 1)      catf(mBuf, sizeof(mBuf), &mp, "%s#%06x %s#", r ? "\n" : "", (unsigned)PAL_AMBER, m);
    else if (e.lvl & 2) catf(mBuf, sizeof(mBuf), &mp, "%s#%06x %s#", r ? "\n" : "", (unsigned)PAL_DIM, m);
    else                catf(mBuf, sizeof(mBuf), &mp, "%s%s", r ? "\n" : "", m);
  }
  lv_label_set_text(dgTimes, tBuf);
  lv_label_set_text(dgMsgs, n ? mBuf : "No Events Yet");
  char pg[24];
  if (pages > 1) snprintf(pg, sizeof(pg), "%d / %d", dgPage + 1, pages); else pg[0] = 0;
  lv_label_set_text(dgPageLbl, pg);
}

static void dg_newer_cb(lv_event_t* e) { if (dgPage > 0) { dgPage--; dgRenderLog(); } }
static void dg_older_cb(lv_event_t* e) { dgPage++; dgRenderLog(); }        // render clamps it

/* One status row - for this page and the web page alike. col comes back
   PAL_TEXT, PAL_AMBER (something's wrong) or PAL_DIM (not in use). */
static void diagRow(int k, char* b, size_t n, uint32_t* col) {
  char w[24];
  *col = PAL_TEXT;
  switch (k) {
    case 0: durTxt(upSecs(), b, n); break;
    case 1: snprintf(b, n, "%s", g_bootTxt); if (g_bootBad) *col = PAL_AMBER; break;
    case 2:
      if (g_log.crashes) { snprintf(b, n, "%lu Since Power On", (unsigned long)g_log.crashes); *col = PAL_AMBER; }
      else snprintf(b, n, "None Since Power On");
      break;
    case 3:
      if (!haveWifiCfg()) { snprintf(b, n, "Not Set Up"); *col = PAL_DIM; }
      else if (WiFi.status() == WL_CONNECTED) {         // the signal, and which access point (2.22)
        uint8_t ap[6] = {0};
        WiFi.BSSID(ap);
        snprintf(b, n, "%d%%, AP %02X:%02X:%02X", rssiToPct(WiFi.RSSI()), ap[3], ap[4], ap[5]);
      }
      else { snprintf(b, n, "Not Connected"); *col = PAL_AMBER; }
      break;
    case 4:
      if (!g_wifiDrops) snprintf(b, n, "None");
      else if (g_wifiDropUtc) { whenTxt(g_wifiDropUtc, w, sizeof(w)); snprintf(b, n, "%lu, Last %s", (unsigned long)g_wifiDrops, w); }
      else snprintf(b, n, "%lu", (unsigned long)g_wifiDrops);
      break;
    case 5:
      if (!WEB_PAGE)     { snprintf(b, n, "Off"); *col = PAL_DIM; }
      else if (g_webUp)  snprintf(b, n, "%s.local", g_webName);
      else               { snprintf(b, n, "Waiting For Wi-Fi"); *col = PAL_DIM; }
      break;
    case 6:
      if (g_wxOkUtc) { whenTxt(g_wxOkUtc, w, sizeof(w)); snprintf(b, n, "Updated %s", w); if (weatherStale()) *col = PAL_AMBER; }
      else { snprintf(b, n, "%s", haveWeather ? "Updated" : "Not Yet"); if (!haveWeather && upSecs() > 120) *col = PAL_AMBER; }
      break;
    case 7:
      if (!g_wxFails) snprintf(b, n, "None");
      else {
        snprintf(b, n, "%lu, Last %s", (unsigned long)g_wxFails, g_wxErr);
        uint32_t u = utcNow();
        if (u && g_wxErrUtc && u - g_wxErrUtc < 3600) *col = PAL_AMBER;
      }
      break;
    case 8: case 9: {
      int i = k - 8;
      if (i == SENS_IN && !macValid(GOVEE_MAC_IN)) { snprintf(b, n, "Not Set"); *col = PAL_DIM; break; }
      uint32_t tot = g_scanTot[i];
      if (!tot) { snprintf(b, n, "Waiting"); *col = PAL_DIM; break; }
      int pct = (int)((g_scanHeard[i] * 100UL + tot / 2) / tot);
      if (sBatt[i] >= 0) snprintf(b, n, "Heard %d%%, Batt %d%%", pct, sBatt[i]);
      else               snprintf(b, n, "Heard %d%%", pct);
      /* a rate needs a few scans behind it: 2 of 3 is 67% but means nothing */
      if ((tot >= 10 && pct < 90) || (sBatt[i] >= 0 && sBatt[i] <= 15) || !sensValid(i)) *col = PAL_AMBER;
      break;
    }
    case 10: {
      uint32_t lo = ESP.getMinFreeHeap() / 1024;
      snprintf(b, n, "%lu KB, Low %lu KB", (unsigned long)(ESP.getFreeHeap() / 1024), (unsigned long)lo);
      if (lo < 24) *col = PAL_AMBER;
      break;
    }
    default: {
      int used = lvMemSample();
      snprintf(b, n, "%d%%, Peak %d%%", used, g_lvPeak);
      if (g_lvPeak >= 85) *col = PAL_AMBER;
      break;
    }
  }
}

/* refresh the status column; redraw the log only if something new came in */
static void uiDiagTick() {
  if (!dgVal[0]) return;
  char b[48]; uint32_t col;
  for (int k = 0; k < DG_N; k++) { diagRow(k, b, sizeof(b), &col); dgSet(k, b, col); }
  if (!g_shotMode) g_log.seenSeq = g_log.warnSeq;   // you're looking at them now (a picture isn't)
  if (g_log.seq != dgShownSeq) dgRenderLog();
}

static lv_obj_t* buildDiag() {
  lv_obj_t* s = mkPage("Diagnostics", navSettings, true);
  lv_obj_t* l;

  /* ---- status ---- */
  lv_obj_t* st = mkCard(s, 20, 72, 370, 392);
  l = mkLabel(st, "Status", &lv_font_montserrat_20, PAL_ACCENT); lv_obj_set_pos(l, 20, 12);
  int y = 48;
  for (int k = 0; k < DG_N; k++) {
    if (k == 3 || k == 8 || k == 10) y += 8;                     // gaps between the groups (10 until 2.17,
                                                                 // which left the last row 8 px off the bottom)
    l = mkLabel(st, DG_KEY[k], &lv_font_montserrat_16, PAL_DIM); lv_obj_set_pos(l, 20, y);
    dgVal[k] = mkLabel(st, "", &lv_font_montserrat_16, PAL_TEXT);
    lv_label_set_long_mode(dgVal[k], LV_LABEL_LONG_DOT);        // one line, "..." if it's ever too long
    lv_obj_set_size(dgVal[k], 196, lv_font_get_line_height(&lv_font_montserrat_16));
    lv_obj_set_pos(dgVal[k], 156, y);
    y += 26;
  }

  /* ---- event log ---- */
  lv_obj_t* lg = mkCard(s, 410, 72, 370, 392);
  l = mkLabel(lg, "Event Log", &lv_font_montserrat_20, PAL_ACCENT); lv_obj_set_pos(l, 20, 12);
  dgPageLbl = mkLabel(lg, "", &lv_font_montserrat_14, PAL_DIM);
  fixW(dgPageLbl, 66, LV_TEXT_ALIGN_RIGHT);
  lv_obj_set_pos(dgPageLbl, 170, 17);
  lv_obj_t* up = mkCard(lg, 246, 8, 52, 36);
  lv_obj_add_flag(up, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(up, dg_newer_cb, LV_EVENT_CLICKED, nullptr);
  l = mkLabel(up, LV_SYMBOL_UP, &lv_font_montserrat_20, PAL_TEXT); lv_obj_center(l);
  lv_obj_t* dn = mkCard(lg, 306, 8, 52, 36);
  lv_obj_add_flag(dn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(dn, dg_older_cb, LV_EVENT_CLICKED, nullptr);
  l = mkLabel(dn, LV_SYMBOL_DOWN, &lv_font_montserrat_20, PAL_TEXT); lv_obj_center(l);

  /* two columns that share one line height, so their rows stay lined up */
  dgTimes = mkLabel(lg, "", &lv_font_montserrat_14, PAL_DIM);
  lv_obj_set_style_text_line_space(dgTimes, 4, 0);
  lv_obj_set_pos(dgTimes, 20, 56);
  dgMsgs = mkLabel(lg, "", &lv_font_montserrat_14, PAL_TEXT);
  lv_label_set_recolor(dgMsgs, true);
  lv_obj_set_style_text_line_space(dgMsgs, 4, 0);
  lv_obj_set_pos(dgMsgs, 126, 56);

  dgPage = 0;
  dgShownSeq = g_log.seq - 1;                    // forces the first draw
  uiDiagTick();
  return s;
}

/* ===================================================================
   ========================= DAY DETAIL PAGE =========================
   =================================================================== */

static WxIconSlot icoDay;

/* one stat tile: small heading, big value, small sub-line. Three across
   and two down under the 760 px header card, 11 px apart every way (2.17:
   they were 10 across, 8 and 6 down, and stopped 2 px short on the right). */
static const int TILE_W = 246, TILE_H = 126;
static void mkTile(lv_obj_t* p, int x, int y, const char* title,
                   const char* val, const char* sub, uint32_t vcol) {
  lv_obj_t* t = mkCard(p, x, y, TILE_W, TILE_H);
  lv_obj_t* a = mkLabel(t, title, &lv_font_montserrat_16, PAL_ACCENT);
  lv_obj_align(a, LV_ALIGN_TOP_MID, 0, 12);
  lv_obj_t* v = mkLabel(t, val, &lv_font_montserrat_40, vcol);
  lv_obj_align(v, LV_ALIGN_TOP_MID, 0, 40);
  if (sub && sub[0]) {
    lv_obj_t* b = mkLabel(t, sub, &lv_font_montserrat_14, PAL_DIM);
    lv_obj_align(b, LV_ALIGN_TOP_MID, 0, 96);
  }
}

/* The rain tile. On a day with snow in its forecast it takes turns with
   snow - chance and total - DAY_SWAP_MS each, starting with the likelier.
   Its texts are fixed when the page is built, like the rest of the page;
   dayTick() (from loop) does the turning. */
static lv_obj_t *dtTitle, *dtVal, *dtSub;
static char      dtTxt[2][3][28];        // [rain, snow][title, value, sub-line]
static bool      dtSwap = false;         // this day has both
static int       dtShow = 0;             // 0 = rain, 1 = snow
static uint32_t  dtMs   = 0;

static void dtView(int k) {
  dtShow = k;
  lv_label_set_text(dtTitle, dtTxt[k][0]);
  lv_obj_set_style_text_color(dtTitle, lv_color_hex(k ? PAL_SNOW : PAL_ACCENT), 0);
  lv_label_set_text(dtVal, dtTxt[k][1]);
  lv_label_set_text(dtSub, dtTxt[k][2]);
}

static void dayTick() {
  if (!dtSwap || !dtTitle) return;
  if ((int32_t)(millis() - dtMs) < (int32_t)DAY_SWAP_MS) return;
  dtMs = millis();
  dtView(dtShow ^ 1);
}

static void pctTxt(char* b, size_t n, int p) {
  if (p >= 0) snprintf(b, n, "%d%%", p); else snprintf(b, n, "--");
}
/* "0.00 in Total" said nothing the snow tile's "Little Or None" doesn't (2.16) */
static void rainTotal(char* b, size_t n, float v, const char* u) {
  if (v < 0.005f) snprintf(b, n, "Little Or None");
  else            snprintf(b, n, "%.2f %s Total", v, u);
}

static lv_obj_t* buildDay() {
  int i = daySel; if (i < 0) i = 0; if (i > 2) i = 2;

  char title[56]; strcpy(title, "Forecast");
  time_t nu = time(nullptr);
  if (nu > 1700000000) {
    time_t fd = nu + g_tzoff + (time_t)(i + 1) * 86400;
    struct tm ft; gmtime_r(&fd, &ft);
    snprintf(title, sizeof(title), "%s, %s %d", WDAY[ft.tm_wday], MON[ft.tm_mon], ft.tm_mday);
  }
  lv_obj_t* s = mkPage(title, navMain, false);

  if (!haveWeather) {
    lv_obj_t* l = mkLabel(s, "No Forecast Data Yet", &lv_font_montserrat_24, PAL_DIM);
    lv_obj_center(l);
    return s;
  }

  /* the network task only holds this for a few ms while it assigns the
     parsed values, so a short wait is enough; on timeout we build anyway */
  bool locked = (xSemaphoreTake(g_dataMutex, pdMS_TO_TICKS(100)) == pdTRUE);

  const char* txt; WxType ic; wmo(fcCode[i], &txt, &ic);
  char v[48], sub[64];
  lv_obj_t* l;

  /* ---- header: high on the far left, low on the far right, so the two
     numbers can never be misread as one; icon and words in between ---- */
  lv_obj_t* h = mkCard(s, 20, 72, 760, 124);

  l = mkLabel(h, "HIGH", &lv_font_montserrat_16, PAL_DIM);
  lv_obj_align(l, LV_ALIGN_TOP_MID, -295, 12);
  snprintf(v, sizeof(v), "%d", (int)lroundf(fcHi[i]));
  l = mkLabel(h, v, &font_temp_100, hexFor(fcHi[i]));
  lv_obj_align(l, LV_ALIGN_TOP_MID, -295, 38);

  l = mkLabel(h, "LOW", &lv_font_montserrat_16, PAL_DIM);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 295, 12);
  snprintf(v, sizeof(v), "%d", (int)lroundf(fcLo[i]));
  l = mkLabel(h, v, &font_temp_100, hexFor(fcLo[i]));
  lv_obj_align(l, LV_ALIGN_TOP_MID, 295, 38);

  initIconSlot(&icoDay, h, 80);
  lv_obj_set_pos(icoDay.cont, 205, 22);
  buildIcon(&icoDay, ic, false, 80);              // a forecast day is always the day icon

  l = mkLabel(h, txt, &lv_font_montserrat_32, PAL_TEXT);
  lv_obj_set_pos(l, 300, 34);
  snprintf(sub, sizeof(sub), "Feels Like %d / %d",
           (int)lroundf(fcApHi[i]), (int)lroundf(fcApLo[i]));
  l = mkLabel(h, sub, &lv_font_montserrat_16, PAL_DIM);
  lv_obj_set_pos(l, 302, 78);

  /* ---- six tiles ---- */
  const int tx[3] = {20, 277, 534};              // 20 + 3 x 246 + 2 x 11 = 780, the header card's edge
  const int TY1 = 207, TY2 = 344;                // header ends at 195; 11, 126, 11, 126, 10 to the bottom

  /* rain - and on a day with snow in it, snow, in turn */
  const size_t TN = sizeof(dtTxt[0][0]);
  const char*  pu = IMPERIAL ? "in" : "mm";
  snprintf(dtTxt[0][0], TN, "Rain Chance");
  snprintf(dtTxt[1][0], TN, "Snow Chance");
  dtSwap = fcSnowy[i];
  if (dtSwap) {
    pctTxt(dtTxt[0][1], TN, fcPrecRain[i] >= 0 ? fcPrecRain[i] : fcPrec[i]);
    rainTotal(dtTxt[0][2], TN, fcRainSum[i], pu);
    pctTxt(dtTxt[1][1], TN, fcPrecSnow[i]);
    if (fcSnowSum[i] < SNOW_TRACE) snprintf(dtTxt[1][2], TN, "Little Or None");
    else snprintf(dtTxt[1][2], TN, "%.1f %s Total", fcSnowSum[i], IMPERIAL ? "in" : "cm");
  } else {
    pctTxt(dtTxt[0][1], TN, fcPrec[i]);
    rainTotal(dtTxt[0][2], TN, fcPrecSum[i], pu);
  }
  lv_obj_t* rt = mkCard(s, tx[0], TY1, TILE_W, TILE_H);  // same box as mkTile's
  dtTitle = mkLabel(rt, "", &lv_font_montserrat_16, PAL_ACCENT);
  fixW(dtTitle, 230, LV_TEXT_ALIGN_CENTER);  lv_obj_align(dtTitle, LV_ALIGN_TOP_MID, 0, 12);
  dtVal = mkLabel(rt, "", &lv_font_montserrat_40, PAL_TEXT);
  fixW(dtVal, 230, LV_TEXT_ALIGN_CENTER);    lv_obj_align(dtVal, LV_ALIGN_TOP_MID, 0, 40);
  dtSub = mkLabel(rt, "", &lv_font_montserrat_14, PAL_DIM);
  fixW(dtSub, 230, LV_TEXT_ALIGN_CENTER);    lv_obj_align(dtSub, LV_ALIGN_TOP_MID, 0, 96);
  int pc; bool snowFirst = dayPrecip(i, &pc);
  dtMs = millis();
  dtView(dtSwap && snowFirst ? 1 : 0);

  if (fcHum[i] >= 0) snprintf(v, sizeof(v), "%d%%", fcHum[i]); else strcpy(v, "--");
  mkTile(s, tx[1], TY1, "Humidity", v, "Daily Average", PAL_TEXT);

  snprintf(v, sizeof(v), "%d %s", (int)lroundf(fcWind[i]), IMPERIAL ? "mph" : "km/h");
  /* gusts only when they're above the wind - the two maxima come from
     different model fields, and "4 mph, Gusts 3" looked broken (2.16) */
  if (lroundf(fcGust[i]) > lroundf(fcWind[i]))
    snprintf(sub, sizeof(sub), "Gusts %d   From %s", (int)lroundf(fcGust[i]), dirName(fcWindDir[i]));
  else
    snprintf(sub, sizeof(sub), "From %s", dirName(fcWindDir[i]));
  mkTile(s, tx[2], TY1, "Wind", v, sub, PAL_TEXT);

  mkTile(s, tx[0], TY2, "Sunrise", fcRise[i], "", PAL_TEXT);

  long dl = fcDaylight[i];
  snprintf(sub, sizeof(sub), "%ldh %ldm Daylight", dl / 3600, (dl % 3600) / 60);
  mkTile(s, tx[1], TY2, "Sunset", fcSet[i], sub, PAL_TEXT);

  snprintf(v, sizeof(v), "%d", (int)lroundf(fcUv[i]));
  mkTile(s, tx[2], TY2, "UV Index", v, uvLabel(fcUv[i]), PAL_TEXT);

  if (locked) xSemaphoreGive(g_dataMutex);
  return s;
}

/* ===================================================================
   ======================== WI-FI SETUP PAGE =========================
   ===================================================================
   One screen with five states. wBody is emptied and refilled on each
   change of state, so only the current view exists in memory.        */

static WMode    wMode;
static lv_obj_t *wBody, *wTa, *wKb;
static Net      nets[16];
static int      netCount;
static char     wSsid[33], wPass[65];
static bool     wConnOk;
static uint32_t wDeadline;

static bool     wDirty = false;
static bool     wScanPending = false; // scan requested, waiting for the network task to go idle
static uint32_t wScanAt = 0;          // ...and for the screen to finish painting
static void wifiDraw();
static void wifiStartScan();

/* A tap handler lives on a child of wBody, and lv_obj_clean() would free
   that child while its own event is still running. So a redraw is only
   ever requested here and performed from wifiTick(), outside the event. */
static void wifiRender() { wDirty = true; }

/* de-duplicated scan results, strongest signal per SSID */
static void buildNetList(int scanN) {
  netCount = 0;
  for (int i = 0; i < scanN && netCount < 16; i++) {
    String ss = WiFi.SSID(i);
    if (ss.length() == 0) continue;                       // hidden
    int  rssi = WiFi.RSSI(i);
    bool open = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
    int found = -1;
    for (int j = 0; j < netCount; j++) if (ss.equals(nets[j].ssid)) { found = j; break; }
    if (found >= 0) { if (rssi > nets[found].rssi) { nets[found].rssi = rssi; nets[found].open = open; } }
    else { ss.toCharArray(nets[netCount].ssid, 33); nets[netCount].rssi = rssi;
           nets[netCount].open = open; netCount++; }
  }
}

static void wifiTryConnect() {
  wMode = WM_CONN;
  WiFi.disconnect();
  delay(100);                      // let the radio drop any attempt in progress first
  WiFi.begin(wSsid, wPass);
  wDeadline = millis() + 15000;
  wifiRender();
}

static void row_cb(lv_event_t* e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (i < 0 || i >= netCount) return;
  strncpy(wSsid, nets[i].ssid, sizeof(wSsid)); wSsid[sizeof(wSsid)-1] = 0;
  wPass[0] = 0;
  if (nets[i].open) wifiTryConnect();
  else { wMode = WM_KEY; wifiRender(); }
}
static void rescan_cb(lv_event_t* e) { wifiStartScan(); }
static void toList_cb(lv_event_t* e) { wMode = WM_LIST; wifiRender(); }
static void toKey_cb (lv_event_t* e) { wMode = WM_KEY;  wifiRender(); }

/* the keyboard's tick button = connect, its X = back to the list */
static void kb_ready_cb(lv_event_t* e) {
  const char* t = lv_textarea_get_text(wTa);
  strncpy(wPass, t ? t : "", sizeof(wPass)); wPass[sizeof(wPass)-1] = 0;
  wifiTryConnect();
}

static lv_obj_t* wifiBtn(lv_obj_t* p, int x, int y, int w, int h,
                         const char* txt, uint32_t col, lv_event_cb_t cb) {
  lv_obj_t* b = mkCard(p, x, y, w, h);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* l = mkLabel(b, txt, &lv_font_montserrat_20, col);
  lv_obj_center(l);
  return b;
}

static void wifiDraw() {
  if (!wBody) return;
  lv_obj_clean(wBody);
  wTa = wKb = nullptr;
  char b[96];

  if (wMode == WM_SCAN || wMode == WM_CONN) {
    /* Plain text, nothing animated - this panel tears on anything that
       redraws continuously. */
    if (wMode == WM_SCAN) strcpy(b, "Scanning For Networks...");
    else                  snprintf(b, sizeof(b), "Connecting To %s...", wSsid);
    lv_obj_t* l = mkLabel(wBody, b, &lv_font_montserrat_28, PAL_TEXT);
    fixW(l, SCRN_W - 40, LV_TEXT_ALIGN_CENTER);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 130);
    return;
  }

  if (wMode == WM_LIST) {
    lv_obj_t* list = lv_obj_create(wBody);
    lv_obj_remove_style_all(list);
    lv_obj_set_pos(list, 0, 0);
    lv_obj_set_size(list, SCRN_W, 330);
    lv_obj_set_style_pad_all(list, 0, 0);
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_style_bg_color(list, lv_color_hex(PAL_LINE), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(list, 6, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(list, 3, LV_PART_SCROLLBAR);

    for (int i = 0; i < netCount; i++) {
      bool saved = (strcmp(nets[i].ssid, g_ssid) == 0);
      lv_obj_t* r = mkCard(list, 20, i * 48, 760, 42);
      if (saved) lv_obj_set_style_bg_color(r, lv_color_hex(PAL_ACCENT), 0);
      lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_add_event_cb(r, row_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);

      lv_obj_t* n = mkLabel(r, nets[i].ssid, &lv_font_montserrat_20, PAL_TEXT);
      lv_obj_align(n, LV_ALIGN_LEFT_MID, 18, 0);
      if (nets[i].open) {          // unsecured is the notable case, so name it
        lv_obj_t* k = mkLabel(r, "Open", &lv_font_montserrat_16, PAL_AMBER);
        lv_obj_align(k, LV_ALIGN_RIGHT_MID, -92, 0);
      }
      snprintf(b, sizeof(b), "%d%%", rssiToPct(nets[i].rssi));
      lv_obj_t* p2 = mkLabel(r, b, &lv_font_montserrat_20, saved ? PAL_TEXT : PAL_DIM);
      lv_obj_align(p2, LV_ALIGN_RIGHT_MID, -18, 0);
    }
    if (netCount == 0) {
      lv_obj_t* l = mkLabel(wBody, "No Networks Found", &lv_font_montserrat_24, PAL_DIM);
      lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 130);
    }
    wifiBtn(wBody, 300, 344, 200, 50, "Rescan", PAL_ACCENT, rescan_cb);
    return;
  }

  if (wMode == WM_KEY) {
    snprintf(b, sizeof(b), "Password For %s", wSsid);
    lv_obj_t* l = mkLabel(wBody, b, &lv_font_montserrat_20, PAL_DIM);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 4);

    wTa = lv_textarea_create(wBody);
    lv_obj_set_pos(wTa, 60, 34);
    lv_obj_set_size(wTa, 680, 54);
    lv_textarea_set_one_line(wTa, true);
    lv_textarea_set_max_length(wTa, 64);
    lv_textarea_set_text(wTa, wPass);
    lv_textarea_set_placeholder_text(wTa, "Network Password");
    lv_obj_set_style_bg_color(wTa, lv_color_hex(PAL_PANEL), 0);
    lv_obj_set_style_text_color(wTa, lv_color_hex(PAL_TEXT), 0);
    lv_obj_set_style_text_font(wTa, &lv_font_montserrat_24, 0);
    lv_obj_set_style_border_color(wTa, lv_color_hex(PAL_LINE), 0);

    wKb = lv_keyboard_create(wBody);
    /* lv_keyboard aligns itself BOTTOM_MID on creation; set_pos would only add
       an offset to that and push the last row off-screen. Re-align instead. */
    lv_obj_set_size(wKb, SCRN_W, 300);
    lv_obj_align(wKb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_text_font(wKb, &lv_font_montserrat_24, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(wKb, lv_color_hex(PAL_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_color(wKb, lv_color_hex(PAL_PANEL), LV_PART_ITEMS);
    lv_obj_set_style_text_color(wKb, lv_color_hex(PAL_TEXT), LV_PART_ITEMS);
    lv_keyboard_set_textarea(wKb, wTa);
    lv_obj_add_event_cb(wKb, kb_ready_cb, LV_EVENT_READY,  nullptr);
    lv_obj_add_event_cb(wKb, toList_cb,   LV_EVENT_CANCEL, nullptr);
    return;
  }

  /* WM_RESULT */
  if (wConnOk) {
    lv_obj_t* l = mkLabel(wBody, "Connected", &lv_font_montserrat_40, 0x50d278);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_t* n = mkLabel(wBody, wSsid, &lv_font_montserrat_24, PAL_TEXT);
    lv_obj_align(n, LV_ALIGN_TOP_MID, 0, 140);
    lv_obj_t* d = mkLabel(wBody, "Saved - Will Reconnect On Boot", &lv_font_montserrat_16, PAL_DIM);
    lv_obj_align(d, LV_ALIGN_TOP_MID, 0, 180);
    wifiBtn(wBody, 330, 240, 140, 52, "Done", PAL_TEXT, navSettings);
  } else {
    lv_obj_t* l = mkLabel(wBody, "Could Not Connect", &lv_font_montserrat_40, PAL_RED);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_t* d = mkLabel(wBody, "Wrong Password? Try Again.", &lv_font_montserrat_20, PAL_DIM);
    lv_obj_align(d, LV_ALIGN_TOP_MID, 0, 146);
    wifiBtn(wBody, 228, 240, 160, 52, "Retry", PAL_TEXT, toKey_cb);
    wifiBtn(wBody, 412, 240, 160, 52, "Back",  PAL_TEXT, toList_cb);
  }
}

/* A BLE scan or a weather fetch may be mid-flight on the other core when
   this page opens. Starting a Wi-Fi scan on top of a BLE scan tends to
   produce an empty list, so the scan waits until the network task is
   idle - it won't start anything new while this page is open. */
static void wifiStartScan() {
  wMode = WM_SCAN;
  wScanPending = true;
  /* WiFi.scanNetworks() blocks inside the driver for a few hundred ms. If
     that lands while LVGL is still painting this page, the half-drawn
     framebuffer is what the panel scans out - which is the flicker you see
     the moment a scan starts. Give the screen a few frames first. */
  wScanAt   = millis() + 250;
  wDeadline = millis() + 25000;
  wifiRender();
}
static void wifiReallyScan() {
  wScanPending = false;
  wDeadline = millis() + 20000;    // the scan gets its own full allowance
  WiFi.setAutoReconnect(false);    // stop the watchdog fighting the scan
  WiFi.disconnect();
  WiFi.scanDelete();
  WiFi.scanNetworks(true, false, false, 150);   // async, skip hidden, active
}

static lv_obj_t* buildWifi() {
  lv_obj_t* s = mkPage("Wi-Fi Setup", navSettings, false);
  wBody = lv_obj_create(s);
  lv_obj_remove_style_all(wBody);
  lv_obj_set_pos(wBody, 0, 70);
  lv_obj_set_size(wBody, SCRN_W, 410);
  lv_obj_clear_flag(wBody, LV_OBJ_FLAG_SCROLLABLE);
  if (g_shotMode) {
    /* Only being photographed for the web page: a real scan disconnects
       Wi-Fi, which would cut the page off. Show the last list instead (or
       the network it's on), or the password view with its keyboard. */
    wScanPending = false;
    if (g_shotWifiKey) {
      snprintf(wSsid, sizeof(wSsid), "%s", g_ssid[0] ? g_ssid : "Network");
      wPass[0] = 0;
      wMode = WM_KEY;
    } else {
      if (netCount == 0 && WiFi.status() == WL_CONNECTED) {
        snprintf(nets[0].ssid, sizeof(nets[0].ssid), "%s", g_ssid);
        nets[0].rssi = WiFi.RSSI(); nets[0].open = false; netCount = 1;
      }
      wMode = WM_LIST;
    }
  } else wifiStartScan();
  wDirty = false; wifiDraw();      // first paint happens right away
  return s;
}

/* polled every pass while the page is open */
static void wifiTick() {
  if (wDirty) { wDirty = false; wifiDraw(); }
  if (wMode == WM_SCAN && wScanPending) {
    if (!g_netBusy && (int32_t)(millis() - wScanAt) >= 0) wifiReallyScan();
    else if ((int32_t)(millis() - wDeadline) > 0) { netCount = 0; wScanPending = false; wMode = WM_LIST; wifiRender(); }
    return;
  }
  if (wMode == WM_SCAN) {
    int n = WiFi.scanComplete();
    if (n >= 0)                         { buildNetList(n); WiFi.scanDelete(); wMode = WM_LIST; wifiRender(); }
    else if (n == WIFI_SCAN_FAILED ||
             (int32_t)(millis() - wDeadline) > 0) { netCount = 0; wMode = WM_LIST; wifiRender(); }
  } else if (wMode == WM_CONN) {
    if (WiFi.status() == WL_CONNECTED) {
      wConnOk = true;
      strncpy(g_ssid, wSsid, sizeof(g_ssid)); g_ssid[sizeof(g_ssid)-1] = 0;
      strncpy(g_pass, wPass, sizeof(g_pass)); g_pass[sizeof(g_pass)-1] = 0;
      saveCreds(g_ssid, g_pass);
      WiFi.setAutoReconnect(true);
      firstWeather = true;                       // pull fresh weather on the new link
      wMode = WM_RESULT; wifiRender();
      Out.printf("wifi saved: %s\n", g_ssid);
    } else if ((int32_t)(millis() - wDeadline) > 0) {
      wConnOk = false; wMode = WM_RESULT; wifiRender();
      Out.println("wifi connect failed");
    }
  }
}

/* put the radio back the way we found it when the page closes */
static void wifiLeave() {
  wDirty = false;
  if (wMode == WM_SCAN && !wScanPending) esp_wifi_scan_stop();   // backing out mid-scan
  wScanPending = false;
  WiFi.scanDelete();
  WiFi.setAutoReconnect(true);
  if (WiFi.status() != WL_CONNECTED && haveWifiCfg()) {
    WiFi.begin(g_ssid, g_pass);
    lastWifiTry = millis();          // the watchdog would otherwise begin() again at once
  }
  wBody = wTa = wKb = nullptr;
}

/* ===================================================================
   ========================= LOCATION PAGE ===========================
   =================================================================== */

static char      locBuf[6];
static int       locLen;
static lv_obj_t *locShow, *locStat;
static uint32_t  locDoneAt;

static const char* locKeys[] = { "1","2","3","\n",
                                 "4","5","6","\n",
                                 "7","8","9","\n",
                                 LV_SYMBOL_BACKSPACE,"0","Save","" };

static void locShowDigits() {
  char v[16]; int n = 0;
  for (int i = 0; i < 5; i++) { v[n++] = (i < locLen) ? locBuf[i] : '_'; if (i < 4) v[n++] = ' '; }
  v[n] = 0;
  if (locShow) lv_label_set_text(locShow, v);
}
static void locSay(const char* m, uint32_t col) {
  if (!locStat) return;
  lv_label_set_text(locStat, m);
  lv_obj_set_style_text_color(locStat, lv_color_hex(col), 0);
}

static void locSave() {
  if (locLen < 5)                     { locSay("Enter All 5 Digits", PAL_RED); return; }
  if (WiFi.status() != WL_CONNECTED)  { locSay("Wi-Fi Not Connected", PAL_RED); return; }

  char m[64];
  snprintf(m, sizeof(m), "Looking Up %s ...", locBuf);
  locSay(m, PAL_ACCENT);

  strncpy(g_locReqZip, locBuf, sizeof(g_locReqZip)); g_locReqZip[5] = 0;
  g_locResult = 0;
  g_locReq = true;                    // the network task does the lookup
}

/* the network task has answered */
static void locApplyResult(int r) {
  char m[64];
  if (r < 0) { locSay("ZIP Not Found - Check And Try Again", PAL_RED); return; }

  g_lat = g_locLat; g_lon = g_locLon;
  strncpy(g_zip, g_locReqZip, sizeof(g_zip));  g_zip[sizeof(g_zip)-1] = 0;
  strncpy(g_place, g_locPlace, sizeof(g_place)); g_place[sizeof(g_place)-1] = 0;
  saveLoc();

  haveWeather = false; firstWeather = true; syncedRedraw = false;   // refetch everything
  snprintf(m, sizeof(m), "Found: %s", g_place);
  locSay(m, 0x50d278);
  locDoneAt = millis() + 1500;        // let it be read, then bounce back
  Out.printf("location set: %s %s\n", g_zip, g_place);
  evInfo("Location Set: %s", g_zip);
}

static void locKey_cb(lv_event_t* e) {
  lv_obj_t* bm = lv_event_get_target(e);
  const char* t = lv_btnmatrix_get_btn_text(bm, lv_btnmatrix_get_selected_btn(bm));
  if (!t) return;
  if (!strcmp(t, "Save")) { locSave(); return; }
  if (!strcmp(t, LV_SYMBOL_BACKSPACE)) { if (locLen > 0) locBuf[--locLen] = 0; locShowDigits(); return; }
  if (locLen < 5) { locBuf[locLen++] = t[0]; locBuf[locLen] = 0; locShowDigits(); }
}

static lv_obj_t* buildLoc() {
  char b[80];
  locLen = 0; locBuf[0] = 0; locDoneAt = 0; g_locReq = false; g_locResult = 0;
  lv_obj_t* s = mkPage("Set Location", navSettings, false);

  snprintf(b, sizeof(b), "Current: %s  -  %s", g_zip, g_place);
  lv_obj_t* cur = mkLabel(s, b, &lv_font_montserrat_16, PAL_DIM);
  lv_obj_align(cur, LV_ALIGN_TOP_MID, 0, 72);

  lv_obj_t* box = mkCard(s, 250, 96, 300, 56);
  locShow = mkLabel(box, "", &lv_font_montserrat_32, PAL_TEXT);
  lv_obj_center(locShow);
  locShowDigits();

  locStat = mkLabel(s, "Enter A 5-Digit ZIP Code", &lv_font_montserrat_16, PAL_DIM);
  fixW(locStat, 700, LV_TEXT_ALIGN_CENTER);
  lv_obj_align(locStat, LV_ALIGN_TOP_MID, 0, 162);

  lv_obj_t* bm = lv_btnmatrix_create(s);
  lv_obj_set_pos(bm, 230, 192);
  lv_obj_set_size(bm, 340, 272);
  lv_btnmatrix_set_map(bm, locKeys);
  lv_obj_set_style_text_font(bm, &lv_font_montserrat_28, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(bm, lv_color_hex(PAL_BG), LV_PART_MAIN);
  lv_obj_set_style_border_width(bm, 0, LV_PART_MAIN);
  lv_obj_set_style_bg_color(bm, lv_color_hex(PAL_PANEL), LV_PART_ITEMS);
  lv_obj_set_style_text_color(bm, lv_color_hex(PAL_TEXT), LV_PART_ITEMS);
  lv_obj_set_style_radius(bm, 8, LV_PART_ITEMS);
  lv_btnmatrix_set_btn_ctrl(bm, 11, LV_BTNMATRIX_CTRL_CHECKED);      // Save
  lv_obj_set_style_bg_color(bm, lv_color_hex(PAL_ACCENT), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(bm, locKey_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  return s;
}

static void locTick() {
  if (g_locResult) { int r = g_locResult; g_locResult = 0; locApplyResult(r); }
  if (locDoneAt && (int32_t)(millis() - locDoneAt) > 0) { locDoneAt = 0; gotoPage(PG_SETTINGS); }
}

/* ---------- page switching: build on entry, free on exit ---------- */
/* Asking to change page only sets a flag. The switch itself happens in
   doPageSwitch() from loop(), outside any event callback - which means
   the page being left can be deleted outright, before the next one is
   built. Doing it the other way round meant two pages existed at once,
   and that peak is what exhausted LVGL's pool. */
static Page pendPage;
static bool pendSwitch = false;

static void gotoPage(Page p) {
  if (p == curPage) return;
  pendPage = p; pendSwitch = true;
}

void doPageSwitch() {
  if (!pendSwitch) return;
  pendSwitch = false;
  Page p = pendPage;
  if (p == curPage) return;
  g_log.crumbUi = CU_PAGE;

  if (curPage == PG_WIFI) wifiLeave();

  /* every one of these points into the page we're about to free */
  stNet = stStat = stSig = stIp = stMac = nullptr;
  stGovee = stGoveeIn = stHeap = stBriVal = stBriCap = stBriSld = stLoc = nullptr;
  inUpd = inRtc = nullptr;
  locShow = locStat = nullptr;
  dtTitle = dtVal = dtSub = nullptr; dtSwap = false;
  stDiag = nullptr; dgTimes = dgMsgs = dgPageLbl = nullptr;
  for (int k = 0; k < DG_N; k++) dgVal[k] = nullptr;

  if (scrSub) {
    lv_scr_load(scrMain);          // can't delete the screen we're standing on
    lv_obj_del(scrSub);
    scrSub = nullptr;
  }
  if (p != PG_MAIN) {
    scrSub = (p == PG_SETTINGS) ? buildSettings()
           : (p == PG_INFO)     ? buildInfo()
           : (p == PG_WIFI)     ? buildWifi()
           : (p == PG_LOC)      ? buildLoc()
           : (p == PG_DAY)      ? buildDay()
                                : buildDiag();
    lv_scr_load(scrSub);
  }
  curPage = p;
  lastInputMs = millis();          // a newly opened page gets its full idle time
  g_log.page = (uint8_t)p;
  g_log.crumbUi = CU_IDLE;

  lv_mem_monitor_t m; lv_mem_monitor(&m);
  if ((int)m.used_pct > g_lvPeak) g_lvPeak = (int)m.used_pct;   // a page is the high-water mark (2.16)
  if (g_shotMode) return;          // pictures for the web page aren't worth a line each
  Out.printf("page %d | lvgl %u KB free of %u KB (%u%% used, %u%% frag) | heap %u\n",
                (int)p, (unsigned)(m.free_size / 1024), (unsigned)(m.total_size / 1024),
                (unsigned)m.used_pct, (unsigned)m.frag_pct, ESP.getFreeHeap());
}


/* the page itself - written as plain HTML/JS so it can be read and edited */
static const char WEB_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Weather Station</title>
<style>
:root{--bg:#0e141d;--bg2:#18232f;--panel:#1c2733;--line:#2e3d4f;--text:#f2f6fb;--dim:#8ea0b3;--acc:#5aaafa;--amb:#ffb000}
*{box-sizing:border-box}
html{background:var(--bg)}
body{margin:0 auto;max-width:1180px;padding:16px;color:var(--text);background:var(--bg);
  font:15px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;-webkit-text-size-adjust:100%}
h1{font-size:22px;font-weight:600;margin:0}
.sub{color:var(--dim);font-size:13px;margin-top:2px}
.bar{display:flex;flex-wrap:wrap;gap:8px;margin:14px 0 4px}
button{background:var(--panel);color:var(--text);border:1px solid var(--line);border-radius:10px;
  padding:9px 14px;font:inherit;cursor:pointer}
button:active{background:var(--line)}
button.small{padding:4px 10px;font-size:13px;float:right;margin-top:-2px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:14px 16px;margin:12px 0;min-width:0}
.card h2{color:var(--acc);font-size:17px;font-weight:600;margin:0 0 10px}
.kv{display:grid;grid-template-columns:max-content 1fr;gap:3px 16px}
.k{color:var(--dim)}
.w{color:var(--amb)}
.d{color:var(--dim)}
.log>div{display:grid;grid-template-columns:7.2em 1fr;gap:10px;padding:1px 0}
.log .t{color:var(--dim);white-space:nowrap}
.log .det>span+span{padding-left:1em}
.note{color:var(--dim);font-size:13px;margin:-4px 0 10px}
.shots{display:grid;grid-template-columns:repeat(auto-fill,minmax(420px,1fr));gap:14px}
@media (max-width:480px){.shots{grid-template-columns:1fr}}
.shot{margin:0}
.shot img{display:block;width:100%;aspect-ratio:5/3;border-radius:8px;border:1px solid var(--line);background:#000}
.shot img[src^="data:"]{cursor:zoom-in}
.shot figcaption{color:var(--dim);font-size:13px;margin:5px 2px 0}
pre{margin:0;max-height:440px;overflow:auto;color:#cfd8e3;white-space:pre-wrap;word-break:break-word;
  font:12px/1.4 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
.toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%);background:var(--acc);color:#04111f;
  padding:8px 18px;border-radius:20px;font-weight:600;opacity:0;transition:opacity .25s;pointer-events:none}
.toast.on{opacity:1}
/* full-size view of one picture */
.lb{position:fixed;inset:0;z-index:5;background:rgba(8,12,18,.985);display:none;flex-direction:column;align-items:center;justify-content:center;padding:12px}
.lb.on{display:flex}
.lb img{display:block;border-radius:4px;max-width:100%}
.lb .cap{color:var(--text);margin:10px 0 4px;text-align:center}
.lb .row{display:flex;gap:8px;flex-wrap:wrap;justify-content:center}
.lb a{color:var(--acc);text-decoration:none;border:1px solid var(--line);border-radius:10px;padding:9px 14px;background:var(--panel)}
@media (min-width:860px){.two{display:grid;grid-template-columns:1fr 1fr;gap:12px}.two>.card{margin:0}}
@media (max-width:480px){pre{font-size:10.5px}}   /* a typical serial line fits a phone's width */
</style></head>
<body>
<h1>Weather Station</h1>
<div class="sub" id="sub">Connecting...</div>
<div class="bar">
  <button onclick="copyReport()">Copy Report</button>
  <button onclick="capAll()">Capture All Screens</button>
  <button onclick="capNow()">Capture Current Screen</button>
  <button onclick="downloadAll()">Download All</button>
</div>
<div class="two">
  <div class="card"><h2>Status</h2><div class="kv" id="st"></div></div>
  <div class="card"><h2>Event Log</h2><div class="log" id="ev"></div></div>
</div>
<div class="card"><h2>Screens</h2>
  <div class="note" id="shotmsg">Pictures Are Drawn Off To The Side - The Board's Own Screen Doesn't Change. Download All Saves Every Picture Plus The Report In One Zip File.</div>
  <div class="shots" id="shots"></div></div>
<div class="card"><h2>Serial Log <button class="small" onclick="copySerial()">Copy</button></h2><pre id="ser"></pre></div>
<div class="toast" id="toast"></div>
<div class="lb" id="lb" onclick="if (event.target === this) lbClose()">
  <img id="lbimg" alt="">
  <div class="cap" id="lbcap"></div>
  <div class="row">
    <button onclick="lbStep(-1)">&#8249; Previous</button>
    <a id="lbsave" href="#" download>Save Picture</a>
    <button onclick="lbStep(1)">Next &#8250;</button>
    <button onclick="lbClose()">Close</button>
  </div>
</div>
<script>
var S = null, SER = '', busy = false, VER0 = null;
function $(id) { return document.getElementById(id); }
function esc(s) { return String(s).replace(/[&<>]/g, function (c) { return {'&': '&amp;', '<': '&lt;', '>': '&gt;'}[c]; }); }
function toast(m) { var t = $('toast'); t.textContent = m; t.className = 'toast on'; setTimeout(function () { t.className = 'toast'; }, 1600); }

async function poll() {
  if (busy) return;                       /* the board serves one thing at a time */
  try {
    var r = await fetch('/status.json', {cache: 'no-store'});
    S = await r.json();
    /* New firmware on the board: this page, and any pictures on it, belong to
       the old one - load the board's page again (2.18) */
    if (VER0 === null) VER0 = S.ver;
    else if (S.ver !== VER0) { toast('Board Updated - Reloading'); setTimeout(function () { location.reload(); }, 900); return; }
    $('sub').textContent = S.ver + ' \u00b7 ' + S.name + '.local \u00b7 ' + S.ip + ' \u00b7 ' + S.now;
    $('st').innerHTML = S.rows.map(function (x) {
      return '<div class="k">' + esc(x[0]) + '</div><div class="' + ['', 'w', 'd'][x[2]] + '">' + esc(x[1]) + '</div>';
    }).join('');
    /* [time, text, warning, detail] - a detail line belongs to the line above it */
    $('ev').innerHTML = S.events.length ? S.events.map(function (e) {
      return '<div' + (e[3] ? ' class="det"' : '') + '><span class="t">' + (e[3] ? '' : esc(e[0])) + '</span><span class="' +
             (e[2] ? 'w' : e[3] ? 'd' : '') + '">' + esc(e[1]) + '</span></div>';
    }).join('') : '<div class="d">No Events Yet</div>';
    var s = await fetch('/serial.txt', {cache: 'no-store'});
    var t = await s.text();
    if (t !== SER) {
      var p = $('ser'), atEnd = p.scrollTop + p.clientHeight >= p.scrollHeight - 8;
      SER = t; p.textContent = t;
      if (atEnd) p.scrollTop = p.scrollHeight;
    }
  } catch (e) { $('sub').textContent = 'Board Not Answering - Retrying...'; }
}

/* A screen arrives as 800 x 480 RGB565 pixels, run-length packed: a word with
   the top bit set is a run (count, then one colour), otherwise a literal
   (count, then that many colours). Unpacked here and turned into a PNG. */
async function shot(q) {
  var r = await fetch('/shot' + q, {cache: 'no-store'});
  if (!r.ok) throw new Error('HTTP ' + r.status);
  var b = await r.arrayBuffer(), v = new DataView(b);
  if (b.byteLength < 8 || v.getUint32(0, true) !== 0x36315357) throw new Error('not a screen');
  var w = v.getUint16(4, true), h = v.getUint16(6, true), n = w * h;
  var c = document.createElement('canvas'); c.width = w; c.height = h;
  var x = c.getContext('2d'), im = x.createImageData(w, h), o = im.data;
  var i = 8, k = 0, px = 0, j, z, col, R, G, B;
  function put(col) {
    R = (col >> 11) & 31; G = (col >> 5) & 63; B = col & 31;
    o[k] = (R << 3) | (R >> 2); o[k + 1] = (G << 2) | (G >> 4); o[k + 2] = (B << 3) | (B >> 2); o[k + 3] = 255; k += 4;
  }
  while (px < n && i + 2 <= b.byteLength) {
    z = v.getUint16(i, true); i += 2;
    if (z & 0x8000) { z &= 0x7fff; col = v.getUint16(i, true); i += 2; for (j = 0; j < z; j++) put(col); }
    else { for (j = 0; j < z; j++) { put(v.getUint16(i, true)); i += 2; } }
    px += z;
  }
  if (px !== n) throw new Error('short picture');
  x.putImageData(im, 0, 0);
  return c.toDataURL('image/png');
}

function figure(name, first) {
  var f = document.createElement('figure'); f.className = 'shot'; f.dataset.name = name;
  f.innerHTML = '<img alt=""><figcaption></figcaption>';
  f.querySelector('figcaption').textContent = name;
  f.querySelector('img').onclick = function () { lbOpen(f); };
  var g = $('shots'); if (first && g.firstChild) g.insertBefore(f, g.firstChild); else g.appendChild(f);
  return f;
}
async function fill(f, name, q) {
  try { f.querySelector('img').src = await shot(q); }
  catch (e) { f.querySelector('figcaption').textContent = name + ' - Failed (' + e.message + ')'; }
}

/* [caption, page, day, Wi-Fi view] - page numbers as the board numbers them */
var SCREENS = [['Main', 0], ['Settings', 1], ['Info', 2], ['Diagnostics', 6],
               ['Wi-Fi Networks', 3, 0, 0], ['Wi-Fi Password', 3, 0, 1], ['Location', 4],
               ['Day 1', 5, 0], ['Day 2', 5, 1], ['Day 3', 5, 2]];
function screenList() {
  var days = (S && S.days && S.days.length === 3) ? S.days : null, out = [];
  SCREENS.forEach(function (e) {
    if (e[1] !== 5) { out.push([e[0], e[1], e[2] || 0, e[3] || 0]); return; }
    if (!days) return;                       /* no forecast yet - nothing to show on a Day page */
    var n = 'Day Page - ' + days[e[2]];
    if (S.snowy && S.snowy[e[2]]) { out.push([n + ', Rain', 5, e[2], 0]); out.push([n + ', Snow', 5, e[2], 1]); }
    else out.push([n, 5, e[2], 0]);
  });
  return out;
}
async function capAll() {
  if (busy) return; busy = true;
  $('shots').innerHTML = '';
  var L = screenList();
  for (var s = 0; s < L.length; s++) {
    $('shotmsg').textContent = 'Capturing ' + (s + 1) + ' Of ' + L.length + '...';
    await fill(figure(L[s][0]), L[s][0], '?p=' + L[s][1] + '&d=' + L[s][2] + '&m=' + L[s][3]);
  }
  $('shotmsg').textContent = 'Captured ' + new Date().toLocaleTimeString([], {hour: 'numeric', minute: '2-digit'}) +
                             ' - Click A Picture To See It Full Size.';
  busy = false; await poll();
}
async function capNow() {
  if (busy) return; busy = true;
  var name = 'Current Screen, ' + new Date().toLocaleTimeString([], {hour: 'numeric', minute: '2-digit'});
  await fill(figure(name, true), name, '');
  busy = false;
}

function report() {
  if (!S) return SER;
  var t = 'Weather Station ' + S.ver + ' (' + S.name + '.local, ' + S.ip + ') - ' + S.now + '\n\nSTATUS\n';
  S.rows.forEach(function (x) { t += x[0] + ': ' + x[1] + (x[2] === 1 ? '  (!)' : '') + '\n'; });
  t += '\nEVENT LOG (newest first)\n';
  var pad = '';
  S.events.forEach(function (e) {
    if (e[3]) { t += pad + '  ' + e[1] + '\n'; return; }
    pad = e[0].replace(/./g, ' ') + '  ';
    t += e[0] + '  ' + e[1] + (e[2] ? '  (!)' : '') + '\n';
  });
  return t + '\nSERIAL LOG\n' + SER;
}
/* Pages served over plain http can't use the modern clipboard API, so copy
   the old way: a hidden text box, selected, then the copy command. */
function copyText(t) {
  var a = document.createElement('textarea');
  a.value = t; a.setAttribute('readonly', '');
  a.style.position = 'fixed'; a.style.top = '0'; a.style.left = '0'; a.style.opacity = '0';
  document.body.appendChild(a); a.focus(); a.select(); a.setSelectionRange(0, t.length);
  var ok = false; try { ok = document.execCommand('copy'); } catch (e) {}
  document.body.removeChild(a);
  if (!ok && navigator.clipboard && window.isSecureContext) { navigator.clipboard.writeText(t); ok = true; }
  toast(ok ? 'Copied' : 'Copy Blocked - Open /report.txt Instead');
}
function copyReport() { copyText(report()); }

/* ---- one picture, full size: 1:1, or 2x when the window has room (whole
   pixels, so spacing reads true); arrow keys step, Esc closes ---- */
var lbAt = null;
function shotFigs() {
  return Array.prototype.filter.call(document.querySelectorAll('#shots figure'), function (f) {
    return f.querySelector('img').src.indexOf('data:image/png') === 0;
  });
}
function lbSize() {
  var im = $('lbimg'), s = Math.min(2, (innerWidth - 24) / 800, (innerHeight - 120) / 480);
  if (s >= 1) s = Math.floor(s);
  im.style.width = Math.round(800 * s) + 'px';
  im.style.imageRendering = s >= 1 ? 'pixelated' : 'auto';
}
function lbOpen(f) {
  var src = f.querySelector('img').src;
  if (src.indexOf('data:image/png') !== 0) return;
  lbAt = f;
  $('lbimg').src = src;
  $('lbcap').textContent = f.dataset.name;
  $('lbsave').href = src; $('lbsave').download = fileName(f.dataset.name) + '.png';
  lbSize(); $('lb').className = 'lb on';
}
function lbClose() { $('lb').className = 'lb'; lbAt = null; }
function lbStep(d) {
  var F = shotFigs(), i = F.indexOf(lbAt);
  if (i < 0 || !F.length) return;
  lbOpen(F[(i + d + F.length) % F.length]);
}
addEventListener('keydown', function (e) {
  if (!lbAt) return;
  if (e.key === 'Escape') lbClose();
  else if (e.key === 'ArrowLeft') lbStep(-1);
  else if (e.key === 'ArrowRight') lbStep(1);
});
addEventListener('resize', function () { if (lbAt) lbSize(); });

/* ---- Download All: every picture at full size plus the report, in one
   plain zip (stored, not compressed - PNGs are already compressed) ---- */
function fileName(s) { return s.replace(/[\\/:*?"<>|]/g, '-'); }
var CRC = null;
function crc32(u) {
  if (!CRC) {
    CRC = new Uint32Array(256);
    for (var n = 0; n < 256; n++) { var c = n; for (var k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320 ^ (c >>> 1)) : (c >>> 1); CRC[n] = c >>> 0; }
  }
  var r = 0xFFFFFFFF;
  for (var i = 0; i < u.length; i++) r = CRC[(r ^ u[i]) & 255] ^ (r >>> 8);
  return (r ^ 0xFFFFFFFF) >>> 0;
}
function zip(files) {                       /* [{name, data: Uint8Array}] -> Blob */
  var parts = [], dir = [], off = 0, d = new Date(), enc = new TextEncoder();
  var tm = (d.getHours() << 11) | (d.getMinutes() << 5) | (d.getSeconds() >> 1);
  var dt = ((d.getFullYear() - 1980) << 9) | ((d.getMonth() + 1) << 5) | d.getDate();
  files.forEach(function (f) {
    var nm = enc.encode(f.name), crc = crc32(f.data), n = f.data.length;
    var h = new DataView(new ArrayBuffer(30));
    h.setUint32(0, 0x04034b50, true); h.setUint16(4, 20, true); h.setUint16(6, 0x0800, true);
    h.setUint16(10, tm, true); h.setUint16(12, dt, true); h.setUint32(14, crc, true);
    h.setUint32(18, n, true); h.setUint32(22, n, true); h.setUint16(26, nm.length, true);
    parts.push(h, nm, f.data);
    var c = new DataView(new ArrayBuffer(46));
    c.setUint32(0, 0x02014b50, true); c.setUint16(4, 20, true); c.setUint16(6, 20, true); c.setUint16(8, 0x0800, true);
    c.setUint16(12, tm, true); c.setUint16(14, dt, true); c.setUint32(16, crc, true);
    c.setUint32(20, n, true); c.setUint32(24, n, true); c.setUint16(28, nm.length, true); c.setUint32(42, off, true);
    dir.push(c, nm);
    off += 30 + nm.length + n;
  });
  var size = 0; dir.forEach(function (b) { size += b.byteLength; });
  var e = new DataView(new ArrayBuffer(22));
  e.setUint32(0, 0x06054b50, true); e.setUint16(8, files.length, true); e.setUint16(10, files.length, true);
  e.setUint32(12, size, true); e.setUint32(16, off, true);
  return new Blob(parts.concat(dir, [e]), {type: 'application/zip'});
}
function saveBlob(b, name) {
  var a = document.createElement('a');
  a.href = URL.createObjectURL(b); a.download = name;
  document.body.appendChild(a); a.click(); document.body.removeChild(a);
  setTimeout(function () { URL.revokeObjectURL(a.href); }, 5000);
}
async function downloadAll() {
  if (busy) return;
  await capAll();                            /* always new pictures, from the same moment as the report (2.18) */
  var files = [];
  shotFigs().forEach(function (f, k) {
    var bin = atob(f.querySelector('img').src.split(',')[1]), u = new Uint8Array(bin.length);
    for (var i = 0; i < bin.length; i++) u[i] = bin.charCodeAt(i);
    files.push({name: (k < 9 ? '0' : '') + (k + 1) + ' ' + fileName(f.dataset.name) + '.png', data: u});
  });
  files.push({name: 'report.txt', data: new TextEncoder().encode(report())});
  var d = new Date(), two = function (n) { return (n < 10 ? '0' : '') + n; };
  saveBlob(zip(files), (S ? S.name : 'weather') + '-' + d.getFullYear() + two(d.getMonth() + 1) + two(d.getDate()) +
           '-' + two(d.getHours()) + two(d.getMinutes()) + '.zip');
  toast('Saved ' + (files.length - 1) + ' Pictures Plus The Report');
}
function copySerial() { copyText(SER); }

poll(); setInterval(poll, 5000);
</script>
</body></html>
)HTML";

/* ===================================================================
   =========================== WEB PAGE (2.15) =======================
   ===================================================================
   A small web server on the home network, run from loop() - so every
   handler is on the same thread as LVGL and may touch the screen.      */
WebServer web(80);

/* switch page even if it's the one showing (the Day page for another day) */
static void forcePage(Page p) {
  if (p == curPage && p != PG_MAIN) { pendPage = PG_MAIN; pendSwitch = true; doPageSwitch(); }
  pendPage = p; pendSwitch = true; doPageSwitch();
}

/* Draw a page into g_shotBuf without showing it: switch to it, render one
   frame - my_disp_flush keeps that frame instead of sending it to the panel
   - then switch back. p < 0 = whatever is on screen now. m: the Wi-Fi
   page's password view, or on a Day page with snow, 0 = rain 1 = snow.
   A freshly built page is still mid-fade for a moment (the theme fades a
   switch's colour in over ~150 ms), so time is let pass first - with only
   the animations stepped, nothing drawn (2.16). */
static const uint32_t SHOT_SETTLE_MS = 250;
static bool shotTake(int p, int d, int m) {
  Page back = curPage; int backDay = daySel;
  if (back == PG_WIFI) back = PG_SETTINGS;     // coming back to Wi-Fi would start a scan
  g_shotMode = true; g_shotWifiKey = (m == 1);
  bool moved = false;
  if (p >= 0 && p <= PG_DIAG) {
    if (p == PG_DAY) { daySel = constrain(d, 0, 2); forcePage(PG_DAY); moved = true; }
    else if (p != curPage || p == PG_WIFI) { forcePage((Page)p); moved = true; }
  }
  if (p == PG_DAY && dtSwap) dtView(m ? 1 : 0);
  if (moved) {
    uint32_t t0 = millis();
    do { delay(25); lv_anim_refr_now(); } while (millis() - t0 < SHOT_SETTLE_MS);
  }
  lv_obj_invalidate(lv_scr_act());
  g_shotWant = true;
  lv_refr_now(NULL);
  bool ok = !g_shotWant;
  g_shotWant = false;
  if (moved) { daySel = backDay; forcePage(back); }
  g_shotMode = false; g_shotWifiKey = false;
  return ok;
}

/* PackBits-style runs over 16-bit pixels: a word with the top bit set is a
   run (count, then one colour), otherwise a literal (count, then that many
   colours). Flat panels and the gradient pack to a fraction; never bigger
   than the input plus one word per 32767 pixels. Returns words written. */
static size_t rle565(const uint16_t* px, size_t n, uint16_t* out) {
  size_t i = 0, o = 0;
  while (i < n) {
    size_t run = 1;
    while (i + run < n && px[i + run] == px[i] && run < 0x7FFF) run++;
    if (run >= 3) { out[o++] = (uint16_t)(0x8000 | run); out[o++] = px[i]; i += run; continue; }
    size_t start = i, len = 0;
    while (i < n && len < 0x7FFF) {
      if (i + 2 < n && px[i] == px[i + 1] && px[i] == px[i + 2]) break;
      i++; len++;
    }
    out[o++] = (uint16_t)len;
    memcpy(out + o, px + start, len * 2); o += len;
  }
  return o;
}

static bool shotAlloc() {
  const size_t px = (size_t)SCRN_W * SCRN_H;
  if (!g_shotBuf) g_shotBuf = (uint16_t*)heap_caps_malloc(px * 2, MALLOC_CAP_SPIRAM);
  if (!g_rleBuf)  g_rleBuf  = (uint8_t*)heap_caps_malloc(8 + (px + px / 0x7FFF + 8) * 2, MALLOC_CAP_SPIRAM);
  return g_shotBuf && g_rleBuf;
}

/* a quoted, escaped JSON string */
static void jstr(char* b, size_t cap, int* pos, const char* s) {
  catf(b, cap, pos, "\"");
  for (const char* c = s; *c; c++) {
    if (*c == '"' || *c == '\\') catf(b, cap, pos, "\\%c", *c);
    else if ((uint8_t)*c < 0x20) catf(b, cap, pos, " ");
    else catf(b, cap, pos, "%c", *c);
  }
  catf(b, cap, pos, "\"");
}

static char*  webBuf = nullptr;                   // scratch for answers, PSRAM
static const size_t WEB_CAP = 40 * 1024;
static bool webScratch() {
  if (!webBuf) webBuf = (char*)heap_caps_malloc(WEB_CAP, MALLOC_CAP_SPIRAM);
  if (!webBuf) web.send(500, "text/plain", "No Memory");
  return webBuf != nullptr;
}

static void logTime(const LogEntry& e, char* w, size_t n) {
  if (e.utc) whenTxt(e.utc, w, n); else snprintf(w, n, "Boot+%lus", (unsigned long)e.up);
}
static const char* verShort() { const char* v = strrchr(FW_VERSION, ' '); return v ? v + 1 : FW_VERSION; }
static void nowTxt(char* w, size_t n) { uint32_t u = utcNow(); if (u) whenTxt(u, w, n); else snprintf(w, n, "Clock Not Set"); }

static void webRoot() {
  web.sendHeader("Cache-Control", "no-store");    // a reflash must bring its own page (2.18)
  web.send_P(200, "text/html", WEB_HTML);
}

static void webStatus() {
  if (!webScratch()) return;
  char* b = webBuf; int p = 0; char v[48]; uint32_t col;
  catf(b, WEB_CAP, &p, "{\"ver\":");  jstr(b, WEB_CAP, &p, verShort());
  catf(b, WEB_CAP, &p, ",\"name\":"); jstr(b, WEB_CAP, &p, g_webName);
  catf(b, WEB_CAP, &p, ",\"ip\":");   jstr(b, WEB_CAP, &p, WiFi.localIP().toString().c_str());
  nowTxt(v, sizeof(v));
  catf(b, WEB_CAP, &p, ",\"now\":");  jstr(b, WEB_CAP, &p, v);
  catf(b, WEB_CAP, &p, ",\"days\":[");
  if (haveWeather) for (int i = 0; i < 3; i++) { catf(b, WEB_CAP, &p, i ? "," : ""); jstr(b, WEB_CAP, &p, WDS[fcWday[i] % 7]); }
  catf(b, WEB_CAP, &p, "],\"snowy\":[");                    // days with a snow view too (2.16)
  if (haveWeather) for (int i = 0; i < 3; i++) catf(b, WEB_CAP, &p, "%s%d", i ? "," : "", fcSnowy[i] ? 1 : 0);
  catf(b, WEB_CAP, &p, "],\"rows\":[");
  for (int k = 0; k < DG_N; k++) {
    diagRow(k, v, sizeof(v), &col);
    catf(b, WEB_CAP, &p, "%s[", k ? "," : "");
    jstr(b, WEB_CAP, &p, DG_KEY[k]); catf(b, WEB_CAP, &p, ",");
    jstr(b, WEB_CAP, &p, v);
    catf(b, WEB_CAP, &p, ",%d]", col == PAL_AMBER ? 1 : col == PAL_DIM ? 2 : 0);
  }
  catf(b, WEB_CAP, &p, "],\"events\":[");             // [time, text, warning, detail]
  int n = logOrdered(); LogEntry* ev = g_logView;
  for (int k = 0; k < n; k++) {
    logTime(ev[k], v, sizeof(v));
    catf(b, WEB_CAP, &p, "%s[", k ? "," : "");
    jstr(b, WEB_CAP, &p, v); catf(b, WEB_CAP, &p, ",");
    jstr(b, WEB_CAP, &p, ev[k].msg);
    catf(b, WEB_CAP, &p, ",%d,%d]", ev[k].lvl & 1, (ev[k].lvl >> 1) & 1);
  }
  catf(b, WEB_CAP, &p, "]}");
  web.sendHeader("Cache-Control", "no-store");
  web.send_P(200, "application/json", b, p);
}

static void webSerial() {
  if (!webScratch()) return;
  size_t n = Out.snapshot(webBuf, WEB_CAP);
  web.sendHeader("Cache-Control", "no-store");
  web.send_P(200, "text/plain; charset=utf-8", webBuf, n);
}

/* everything as plain text - for copying when the page's Copy is blocked */
static void webReport() {
  if (!webScratch()) return;
  char* b = webBuf; int p = 0; char v[48], w[24]; uint32_t col;
  IPAddress ip = WiFi.localIP();
  nowTxt(w, sizeof(w));
  catf(b, WEB_CAP, &p, "Weather Station %s (%s.local, %s) - %s\n\nSTATUS\n", verShort(), g_webName, ip.toString().c_str(), w);
  for (int k = 0; k < DG_N; k++) { diagRow(k, v, sizeof(v), &col); catf(b, WEB_CAP, &p, "%s: %s%s\n", DG_KEY[k], v, col == PAL_AMBER ? "  (!)" : ""); }
  catf(b, WEB_CAP, &p, "\nEVENT LOG (newest first)\n");
  int n = logOrdered(), pad = 0; LogEntry* ev = g_logView;
  for (int k = 0; k < n; k++) {
    if (ev[k].lvl & 2) { catf(b, WEB_CAP, &p, "%*s%s\n", pad + 4, "", ev[k].msg); continue; }   // under its line
    logTime(ev[k], v, sizeof(v)); pad = (int)strlen(v);
    catf(b, WEB_CAP, &p, "%s  %s%s\n", v, ev[k].msg, (ev[k].lvl & 1) ? "  (!)" : "");
  }
  catf(b, WEB_CAP, &p, "\nSERIAL LOG\n");
  p += (int)Out.snapshot(b + p, WEB_CAP - p - 1);
  web.sendHeader("Cache-Control", "no-store");
  web.send_P(200, "text/plain; charset=utf-8", b, p);
}

/* /shot?p=<page>&d=<day>&m=<1 = Wi-Fi password view>; no p = the screen as it is */
static void webShot() {
  if (!shotAlloc()) { web.send(500, "text/plain", "No Memory"); return; }
  int p = web.hasArg("p") ? web.arg("p").toInt() : -1;
  int d = web.arg("d").toInt(), m = web.arg("m").toInt();
  if (!shotTake(p, d, m)) { web.send(503, "text/plain", "Could Not Draw"); return; }
  size_t words = rle565(g_shotBuf, (size_t)SCRN_W * SCRN_H, (uint16_t*)(g_rleBuf + 8));
  memcpy(g_rleBuf, "WS16", 4);
  ((uint16_t*)g_rleBuf)[2] = SCRN_W;
  ((uint16_t*)g_rleBuf)[3] = SCRN_H;
  size_t bytes = 8 + words * 2;
  web.sendHeader("Cache-Control", "no-store");
  web.setContentLength(bytes);
  web.send(200, "application/octet-stream", "");
  WiFiClient c = web.client();
  for (size_t off = 0; off < bytes; ) {
    size_t chunk = bytes - off; if (chunk > 4096) chunk = 4096;
    size_t sent = c.write(g_rleBuf + off, chunk);
    if (!sent) break;
    off += sent;
    esp_task_wdt_reset();          // a slow phone mustn't look like a frozen screen
  }
}

static void webStart() {
  if (!WEB_PAGE) return;
  web.on("/", webRoot);
  web.on("/status.json", webStatus);
  web.on("/serial.txt", webSerial);
  web.on("/report.txt", webReport);
  web.on("/shot", webShot);
  web.onNotFound([] { web.send(404, "text/plain", "Not Found"); });
  web.begin();
}

/* once Wi-Fi is up: announce name.local (the driver keeps it going after) */
static void webAnnounce() {
  if (!WEB_PAGE || g_webUp) return;
  if (MDNS.begin(g_webName)) {
    MDNS.addService("http", "tcp", 80);
    g_webUp = true;
  }
  Out.printf("[%6lu ms] web page: http://%s.local  or  http://%s\n", (unsigned long)millis(),
             g_webName, WiFi.localIP().toString().c_str());
}

/* ===================================================================
   ========================= NETWORK TASK ============================
   ===================================================================
   Runs on core 0 (loop() is on core 1). Owns every operation that can
   block: the weather fetch, the Govee BLE scan, the zip lookup. It writes
   only the data globals - never an LVGL object - and signals the UI
   thread with flags. It also stays off the radio while the Wi-Fi page
   is open, and never touches I2C (that bus belongs to the UI thread). */
void netTask(void* arg) {
  (void)arg;

  // ---- BLE (Govee H5074) ----
  uint32_t t0 = millis();
  g_log.crumbNet = CN_BT;
  BLEDevice::init("");
  pScan = BLEDevice::getScan();
  pScan->setAdvertisedDeviceCallbacks(new GoveeCB(), true);   // true = every packet, see GoveeCB
  pScan->setActiveScan(true);
  pScan->setInterval(100);
  pScan->setWindow(99);
  bleReady = true;
  g_log.crumbNet = CN_IDLE;
  Out.printf("[%6lu ms] BLE ready (took %lu ms)\n",
                (unsigned long)millis(), (unsigned long)(millis() - t0));
  if (millis() - t0 > 10000) evWarn("Bluetooth Slow To Start: %lus", (unsigned long)((millis() - t0) / 1000));

  const uint32_t GOVEE_BOOT_HOLD_MS = 12000;        // offline: scan anyway after this
  bool firstScan = true;
  for (;;) {
    uint32_t now = millis();
    bool radioBusy = (curPage == PG_WIFI);

    if (!radioBusy && g_locReq) {                     // zip lookup, on request
      g_locReq = false;
      g_netBusy = true;
      double la, lo; char pl[48];
      g_log.crumbNet = CN_ZIP;
      bool ok = geocodeZip(g_locReqZip, &la, &lo, pl, sizeof(pl));
      g_log.crumbNet = CN_IDLE;
      if (ok) { g_locLat = la; g_locLon = lo; strncpy(g_locPlace, pl, sizeof(g_locPlace)); g_locPlace[47] = 0; }
      g_locResult = ok ? 1 : -1;
      g_netBusy = false;
    }

    bool wantWeather = (!radioBusy && WiFi.status() == WL_CONNECTED &&
                        (firstWeather || (int32_t)(now - lastWeatherMs) >= (int32_t)weatherInterval));
    /* Boot: no Govee scan until the first weather fetch is done. A scan
       holds this task for 1-6 s (it ends when the sensor next broadcasts),
       and BLE is up at ~1.8 s while Wi-Fi is still joining - so in 2.6/2.7
       the scan always started first and the weather waited behind it. The
       hold lifts after GOVEE_BOOT_HOLD_MS so the sensor still works with
       no network at all.                                                   */
    bool bootHold = firstWeather && haveWifiCfg() && (int32_t)(now - t0) < (int32_t)GOVEE_BOOT_HOLD_MS;
    bool wantGovee   = (!radioBusy && bleReady && !bootHold &&
                        (int32_t)(now - lastGoveeScanMs) >= (int32_t)GOVEE_SCAN_EVERY_MS);

    /* After boot the Govee scan leads: it's a local packet, usually a
       second or two, where the fetch takes several. The first fetch always
       goes first - it fills most of the screen, the scan fills one number. */
    if (wantWeather && (firstWeather || !wantGovee)) {
      g_netBusy = true;
      g_log.crumbNet = CN_FETCH;
      bool ok = fetchWeather();
      g_log.crumbNet = CN_IDLE;
      /* the first failure of a run is logged, then the recovery and how
         long it was out - not one line a minute while the internet is down */
      static uint32_t failRun = 0, failStartMs = 0;
      if (ok) {
        firstWeather = false; weatherInterval = 300000UL;
        g_wxOkUtc = utcNow();
        if (failRun) {
          char d[16]; durTxt((millis() - failStartMs) / 1000, d, sizeof(d));
          evInfo("Weather Back After %s", d);
        }
        failRun = 0;
      } else {
        weatherInterval = 60000UL;
        Out.printf("weather fetch failed (free heap %u)\n", ESP.getFreeHeap());
        g_wxFails = g_wxFails + 1; g_wxErrUtc = utcNow();
        if (failRun++ == 0) {
          failStartMs = millis(); evWarn("Weather Failed: %s", g_wxErr);
          for (int i = 0; i < 3; i++) if (g_wxD[i][0]) evDetail("%s", g_wxD[i]);   // how it failed (2.21, 2.22)
        }
      }
      lastWeatherMs = millis();
      g_netBusy = false;
      g_uiDirty = true;
    } else if (wantGovee) {
      lastGoveeScanMs = now;
      g_netBusy = true;
      uint32_t ts = millis();
      g_log.crumbNet = CN_SCAN;
      goveeScan();                                    // only this task waits
      g_lastScanEndMs = millis();                     // for the failure line on Serial (2.21)
      g_log.crumbNet = CN_IDLE;
      g_netBusy = false;
      g_uiDirty = true;
      bool inSet = macValid(GOVEE_MAC_IN);
      bool miss  = !sHit[SENS_OUT] || (inSet && !sHit[SENS_IN]);
      const char* why = g_discover ? ", listening for other sensors" : "";
      if (firstScan || miss) {                        // the first one, and any miss
        if (inSet)
          Out.printf("[%6lu ms] sensors: outdoor %s, indoor %s (scan %lu ms%s)\n", (unsigned long)millis(),
                        sHit[SENS_OUT] ? "read" : "NOT heard", sHit[SENS_IN] ? "read" : "NOT heard",
                        (unsigned long)(millis() - ts), why);
        else
          Out.printf("[%6lu ms] outdoor sensor %s (scan %lu ms%s)\n", (unsigned long)millis(),
                        sHit[SENS_OUT] ? "read" : "NOT heard", (unsigned long)(millis() - ts), why);
      }
      /* a listing scan that found a new strongest: say how to use it */
      static char shownNear[18] = "";
      if (g_discover && g_nearMac[0] && strcmp(shownNear, g_nearMac) != 0) {
        strcpy(shownNear, g_nearMac);
        Out.printf("  strongest other Govee: %s (signal %d dBm). To use it indoors, set:\n"
                      "    const char*  GOVEE_MAC_IN = \"%s\";\n", g_nearMac, g_nearRssi, g_nearMac);
      }
      firstScan = false;

      /* per-sensor record for the Diagnostics page: how often it's heard,
         three silent scans in a row (~3 min), its return, a low battery */
      static const char* SN[2] = { "Outdoor", "Indoor" };
      static uint8_t missRun[2] = { 0, 0 };
      static bool    battLow[2] = { false, false };
      bool on[2] = { true, inSet };
      for (int i = 0; i < 2; i++) {
        if (!on[i]) continue;
        g_scanTot[i] = g_scanTot[i] + 1;
        if (sHit[i]) {
          g_scanHeard[i] = g_scanHeard[i] + 1;
          if (missRun[i] >= 3) evInfo("%s Sensor Back", SN[i]);
          missRun[i] = 0;
          if (sBatt[i] >= 0 && sBatt[i] <= 15 && !battLow[i]) { battLow[i] = true; evWarn("%s Battery Low: %d%%", SN[i], sBatt[i]); }
          else if (sBatt[i] >= 30) battLow[i] = false;
        } else {
          if (missRun[i] < 255) missRun[i]++;
          if (missRun[i] == 3) evWarn("%s Not Heard For 3 Min", SN[i]);
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

/* ===================================================================
   ============================ SETUP ================================
   =================================================================== */
/* First thing in setup(): keep the log if it survived, and take the last
   run's breadcrumbs before this run starts writing its own - including
   which step of setup() it had reached, so a restart during startup can be
   placed (2.16). diagBoot() writes the lines once the clock is set. */
static bool     g_logKept = false;
static uint8_t  g_lastUi, g_lastNet, g_lastPage, g_lastStart;
static uint32_t g_lastRan;
static void diagGrab() {
  bool kept = g_log.magic == LOG_MAGIC && g_log.head < (uint32_t)LOG_N &&
              g_log.count <= (uint32_t)LOG_N && g_log.crumbUi <= CU_WEATHER &&
              g_log.crumbNet <= CN_BT && g_log.page <= PG_DIAG && g_log.crumbStart <= CS_NET;
  if (!kept) { memset(&g_log, 0, sizeof(g_log)); g_log.magic = LOG_MAGIC; }
  for (int i = 0; i < LOG_N; i++) { g_log.e[i].msg[LOG_LEN - 1] = 0; g_log.e[i].lvl &= 3; }
  g_logKept = kept;
  g_lastUi = g_log.crumbUi; g_lastNet = g_log.crumbNet; g_lastPage = g_log.page;
  g_lastStart = g_log.crumbStart; g_lastRan = g_log.lastUp;
  g_log.crumbUi = CU_IDLE; g_log.crumbNet = CN_IDLE; g_log.page = PG_MAIN; g_log.lastUp = 0;
  g_log.crumbStart = CS_WAKE;
  g_log.boots++;
}

/* Start of day for the log: why this boot happened and - after a crash -
   what the last run was doing. Runs after the RTC has set the clock, so
   these lines get real times. */
static void diagBoot() {
  bool kept = g_logKept;
  uint8_t cu = g_lastUi, cn = g_lastNet, pg = g_lastPage, cs = g_lastStart;
  uint32_t ran = g_lastRan;

  esp_reset_reason_t r = esp_reset_reason();
  switch (r) {
    case ESP_RST_POWERON:   g_bootTxt = "Power On";        break;
    case ESP_RST_EXT:       g_bootTxt = "Reset Button";    break;
    case ESP_RST_SW:        g_bootTxt = "Software";        break;
    case ESP_RST_DEEPSLEEP: g_bootTxt = "Woke From Sleep"; break;
    case ESP_RST_PANIC:     g_bootTxt = "Crash";             g_bootBad = true; break;
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       g_bootTxt = "Froze (Watchdog)";  g_bootBad = true; break;
    case ESP_RST_BROWNOUT:  g_bootTxt = "Low Voltage";       g_bootBad = true; break;
    default:                g_bootTxt = "Other";           break;
  }
  if (r == ESP_RST_POWERON) g_log.crashes = 0;
  if (g_bootBad) g_log.crashes++;

  if (r == ESP_RST_POWERON) evInfo("Power On");
  else if (g_bootBad)       evWarn("Restarted: %s", g_bootTxt);
  else                      evInfo("Restarted: %s", g_bootTxt);
  if (g_bootBad && kept) {                 // the breadcrumbs are only real if the log survived
    if (cs != CS_RUN) evDetail("During Startup: %s", CRUMB_START[cs]);
    else {
      char d[16]; durTxt(ran, d, sizeof(d));
      evDetail("Ran For %s", d);
      evDetail("Screen: %s, %s", PAGE_NAME[pg], CRUMB_UI[cu]);
    }
    if (cn != CN_IDLE) evDetail("Network: %s", CRUMB_NET[cn]);
  }

  /* a new build since last time (only knowable if the log survived) */
  uint32_t h = 2166136261u;
  for (const char* c = FW_VERSION; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
  if (kept && g_log.fwHash != h) {
    const char* v = strrchr(FW_VERSION, ' ');
    evInfo("Installed %s", v ? v + 1 : FW_VERSION);
  }
  g_log.fwHash = h;

  if (!g_rtcOk) evWarn("Backup Clock Not Set");
}

/* Once a second, from loop(): the breadcrumb clock, times for lines logged
   before the clock was set, and the slow problems. */
static void diagSecond() {
  uint32_t up = upSecs();
  g_log.lastUp = up;

  uint32_t nowU = utcNow();
  if (g_logNoTime && nowU) {
    portENTER_CRITICAL(&g_logMux);
    for (int i = 0; i < LOG_N; i++) {
      LogEntry& e = g_log.e[i];
      if (!e.utc && e.msg[0] && e.boot == (uint16_t)g_log.boots) e.utc = nowU - (up - e.up);
    }
    g_logNoTime = false;
    portEXIT_CRITICAL(&g_logMux);
  }

  /* a network is saved but a minute on there's still no Wi-Fi */
  static bool wifiSlowSaid = false;
  if (!wifiSlowSaid && !g_wifiEverUp && haveWifiCfg() && up >= 60) {
    wifiSlowSaid = true;
    char w[24];
    if (g_wifiReason) { wifiWhy(g_wifiReason, w, sizeof(w)); evWarn("No Wi-Fi: %s", w); }
    else              evWarn("No Wi-Fi After 1 Minute");
  }

  /* memory, every 10 s: the main heap, and LVGL's own pool */
  static uint32_t lastMem = 0;
  static bool heapSaid = false, lvSaid = false;
  if (up - lastMem >= 10) {
    lastMem = up;
    uint32_t heap = ESP.getFreeHeap();
    if (!heapSaid && heap < 24UL * 1024UL) {
      heapSaid = true; evWarn("Low Memory: %lu KB Free", (unsigned long)(heap / 1024));
    } else if (heapSaid && heap > 40UL * 1024UL) heapSaid = false;
    int used = lvMemSample();
    if (!lvSaid && used >= 85) { lvSaid = true; evWarn("Screen Memory High: %d%%", used); }
    else if (lvSaid && used < 70) lvSaid = false;
  }
}

/* Boot timing. Every mark is its own line carrying its own millis(), so a
   slow step is unambiguous even if the serial monitor stamps lines oddly. */
static void mark(const char* what) { Out.printf("[%6lu ms] %s\n", (unsigned long)millis(), what); }

void setup() {
  Serial.begin(115200);
  Out.begin();                     // the copy of everything printed, for the web page (2.15)
  diagGrab();                      // the last run's breadcrumbs, before this run's overwrite them (2.16)
  delay(300);
  Out.printf("\n=== %s ===\n", FW_VERSION);
  g_dataMutex = xSemaphoreCreateMutex();

  pinMode(19, OUTPUT);
  Wire.begin(15, 16);
  delay(50);

  // proven GT911 wake: pre-light + pulse reset until the 0x30 micro answers
  uint32_t tWake = millis();
  while (millis() - tWake < 4000 && !i2cPresent(0x30)) {
    backlight(250);
    pinMode(1, OUTPUT); digitalWrite(1, LOW); delay(120); pinMode(1, INPUT);
    delay(100);
  }

  g_log.crumbStart = CS_CLOCK;
  loadLoc();                       // saved zip/coords + last UTC offset
  loadDisp();                      // saved brightness / day / night / auto-dim

  // seed the clock from the battery-backed RTC so the time shows at once
  {
    struct tm rt;
    if (rtcRead(&rt)) {
      struct timeval tv; tv.tv_sec = (time_t)tmToUtc(&rt); tv.tv_usec = 0;
      settimeofday(&tv, nullptr);
      g_rtcOk = true;
      Out.printf("RTC restored: %04d-%02d-%02d %02d:%02d:%02d UTC\n",
                    rt.tm_year+1900, rt.tm_mon+1, rt.tm_mday, rt.tm_hour, rt.tm_min, rt.tm_sec);
    } else Out.println("RTC has no valid time (first run, or backup cell flat)");
  }
  diagBoot();                      // the event log, and why we just booted (2.14)

  g_log.crumbStart = CS_DISPLAY;
  gfx.init();
  gfx.setRotation(2);              // unit mounted upside down
  pinMode(0, INPUT_PULLUP);        // BOOT button: jumps to Settings and back

  // the RTC has already seeded the clock, so we know whether it's night
  setBrightnessPct(g_blPct);       // backlight only for now - no overlay yet
  applyDimNow();                   // ...and the schedule if it applies

  // ---- LVGL ----
  g_log.crumbStart = CS_LVGL;
  lv_init();
  size_t px = SCRN_W * BUF_LINES;
  buf1 = (lv_color_t*)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
  buf2 = (lv_color_t*)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
  if (!buf1 || !buf2) {              // drop back rather than fail to boot
    if (buf1) free(buf1);
    if (buf2) free(buf2);
    BUF_LINES = 40;
    px = SCRN_W * BUF_LINES;
    buf1 = (lv_color_t*)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    buf2 = (lv_color_t*)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    Out.println("full-screen draw buffer unavailable - using 40 lines");
  }
  if (!buf1 || !buf2) { Out.println("PSRAM buffer alloc FAILED"); while (true) delay(1000); }
  Out.printf("LVGL draw buffer %u lines, PSRAM free %u KB\n",
                (unsigned)BUF_LINES, (unsigned)(ESP.getFreePsram() / 1024));
  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, px);
  static lv_disp_drv_t disp_drv; lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCRN_W; disp_drv.ver_res = SCRN_H;
  disp_drv.flush_cb = my_disp_flush; disp_drv.draw_buf = &draw_buf;
  /* Without this, LVGL flushes each changed region separately. When the
     weather lands, ~20 labels change at once across the card and the three
     forecast cards, so the panel receives several pushes in a row and you
     watch the update walk down the glass. full_refresh composes the whole
     screen in PSRAM and hands it over in a single push - one sweep of the
     panel's own scan instead of several.
     The cost is that ANY change redraws all 800x480. That is fine here
     because the clock only re-renders when the minute changes, but it is
     the first thing to turn off if dragging the brightness slider feels
     heavy. */
  disp_drv.full_refresh = FULL_REFRESH ? 1 : 0;
  lv_disp_drv_register(&disp_drv);
  static lv_indev_drv_t indev_drv; lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER; indev_drv.read_cb = my_touch_read;
  lv_indev_drv_register(&indev_drv);

  /* the dim sheet lives on LVGL's top layer so it covers every page.
     Clicks pass straight through it. */
  dimOverlay = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(dimOverlay);
  lv_obj_set_size(dimOverlay, SCRN_W, SCRN_H);
  lv_obj_set_pos(dimOverlay, 0, 0);
  lv_obj_set_style_bg_color(dimOverlay, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(dimOverlay, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(dimOverlay, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  setBrightnessPct(g_blPct);       // re-apply, now that the overlay exists

  mark("LVGL up");
  g_log.crumbStart = CS_SCREEN;
  buildMain();
  mark("main screen built");
  uiClock();
  uiWeather();
  lv_timer_handler();              // paint the first frame before the network waits below
  mark("first frame painted");

  // ---- time + Wi-Fi (unchanged from Rev 1.50) ----
  g_log.crumbStart = CS_WIFI;
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  WiFi.onEvent(onWifiEvent);       // drops and returns, for the log (2.14)
  if (WEB_NAME[0]) snprintf(g_webName, sizeof(g_webName), "%s", WEB_NAME);
  else { uint8_t mac[6]; esp_read_mac(mac, ESP_MAC_WIFI_STA); snprintf(g_webName, sizeof(g_webName), "weather-%02x%02x", mac[4], mac[5]); }
  WiFi.setHostname(g_webName);     // also how the router lists it
  WiFi.mode(WIFI_STA);
  /* Join the strongest access point with this network's name (2.22). The
     core's default is a fast scan that takes the first one it hears, so a
     board could end up on a far one with a near one in range. Every channel
     is scanned now - a second or two longer per connect. */
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  loadCreds();
  mark("wifi mode set");
  /* Don't wait for the association here. It takes anywhere from 0.8 s to
     5 s depending on the router, and everything downstream - BLE, the first
     Govee scan, the first fetch - was queued behind it for no reason. The
     network task checks WL_CONNECTED itself, so hand off immediately. */
  if (haveWifiCfg()) {
    WiFi.begin(g_ssid, g_pass);
    WiFi.setAutoReconnect(true);
    mark("WiFi.begin returned (associating in background)");
  } else {
    Out.println("no Wi-Fi network saved - set one in Settings");
  }

  /* Everything that blocks now lives on the other core - including bringing
     up the BLE stack, which usually takes a second but has been seen to take
     over a minute when Wi-Fi is already associated. Nothing waits for it. */
  lastGoveeScanMs = millis() - GOVEE_SCAN_EVERY_MS;   // scan straight away
  g_log.crumbStart = CS_NET;
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
  webStart();                      // the web page (2.15); answers once Wi-Fi is up

  /* Screen watchdog (2.14). If loop() stops for SCREEN_WDT_S - a hang, like
     the old freezes when LVGL ran out of memory and stopped dead - the chip
     restarts instead of sitting frozen, and the next boot logs it with what
     the screen was doing. Nothing on this thread blocks for anything like
     that long (the Wi-Fi scan is asynchronous). Core 0's idle task stays
     watched, as the core already set it up; only the timeout is longer. */
  esp_task_wdt_config_t wdc = { .timeout_ms = SCREEN_WDT_S * 1000, .idle_core_mask = 1, .trigger_panic = true };
  if (esp_task_wdt_reconfigure(&wdc) != ESP_OK) esp_task_wdt_init(&wdc);
  esp_task_wdt_add(NULL);          // this task - setup() and loop() share it
  g_log.crumbStart = CS_RUN;
  mark("setup done");
}

/* ===================================================================
   ============================= LOOP ================================
   =================================================================== */
void loop() {
  esp_task_wdt_reset();            // the screen watchdog (2.14)
  if (WEB_PAGE) web.handleClient();  // the web page (2.15) - its handlers may draw
  uint32_t now = millis();
  g_log.crumbUi = CU_DRAW;
  lv_timer_handler();
  g_log.crumbUi = CU_IDLE;

  // the moment Wi-Fi comes up (and each reconnect). Reported here, not in
  // netTask: a scan there could delay the line by seconds (it did in 2.6-2.7)
  {
    static bool wasUp = false;
    bool up = (WiFi.status() == WL_CONNECTED);
    if (up && !wasUp) { Out.printf("[%6lu ms] WiFi connected\n", (unsigned long)millis()); webAnnounce(); }
    wasUp = up;
  }

  // BOOT button: hop to Settings and back (a way in when a case covers touch)
  {
    static bool down = false;
    bool pressed = (digitalRead(0) == LOW);
    if (pressed && !down) { down = true; gotoPage(curPage == PG_MAIN ? PG_SETTINGS : PG_MAIN); }
    if (!pressed && down) down = false;
  }

  // idle: a page left open goes back to the main screen. Signed compare with
  // a fresh millis() - lastInputMs can be newer than this pass's 'now'.
  if (IDLE_HOME_MIN && curPage != PG_MAIN && !pendSwitch &&
      (int32_t)(millis() - lastInputMs) >= (int32_t)(IDLE_HOME_MIN * 60000UL)) {
    Out.printf("no touch for %lu min -> back to the main screen\n", (unsigned long)IDLE_HOME_MIN);
    gotoPage(PG_MAIN);
  }

  doPageSwitch();                  // outside lv_timer_handler, so deletes are safe

  // pages that need polling faster than once a second
  if      (curPage == PG_WIFI) wifiTick();
  else if (curPage == PG_LOC)  locTick();
  else if (curPage == PG_DAY)  dayTick();          // rain / snow turns (2.13)

  uiSensorTick();                  // outdoor / indoor rotation on the main card

  // clock, once a second
  if (now - lastClockMs >= 1000) {
    lastClockMs = now;
    uiClock(); uiStale();
    diagSecond();
    if      (curPage == PG_SETTINGS) uiSettingsTick();
    else if (curPage == PG_INFO)     uiInfoTick();
    else if (curPage == PG_DIAG)     uiDiagTick();
  }

  /* While the Wi-Fi page owns the radio the reconnect watchdog stands
     down (the network task does the same for the fetch and the scan). */
  bool radioBusy = (curPage == PG_WIFI);

  // the network task has new data: redraw. Skip this pass if it's mid-write.
  if (g_uiDirty && xSemaphoreTake(g_dataMutex, 0) == pdTRUE) {
    g_uiDirty = false;
    g_log.crumbUi = CU_WEATHER;
    uiWeather(); uiStale();
    g_log.crumbUi = CU_IDLE;
    xSemaphoreGive(g_dataMutex);
  }

  // the RTC write requested by the fetch - done here because I2C is ours
  if (g_rtcSyncReq) {
    g_rtcSyncReq = false;
    time_t nowu = time(nullptr); struct tm ut; gmtime_r(&nowu, &ut);
    if (rtcWrite(&ut)) Out.println("RTC updated from network time");
  }

  // once the clock has synced, refresh the forecast labels so weekdays are right
  if (!syncedRedraw && haveWeather && time(nullptr) > 1700000000 &&
      xSemaphoreTake(g_dataMutex, 0) == pdTRUE) {
    syncedRedraw = true;
    g_log.crumbUi = CU_WEATHER; uiWeather(); g_log.crumbUi = CU_IDLE;
    xSemaphoreGive(g_dataMutex);
  }

  // auto-dim schedule (once time is valid)
  if (time(nullptr) > 1700000000) {
    time_t lo = time(nullptr) + g_tzoff; struct tm tt; gmtime_r(&lo, &tt);
    int per = (tt.tm_hour >= NIGHT_HOUR || tt.tm_hour < DAY_HOUR) ? 1 : 0;
    if (per != dimPeriod) {
      dimPeriod = per;
      if (g_autoDim) {
        setBrightnessPct(per ? g_nightPct : g_dayPct);
        Out.printf("auto-dim -> %s, %d%%\n", per ? "night" : "day", g_blPct);
      }
      if (curPage == PG_SETTINGS) briSync();   // keep an open slider honest
    }
  }

  // keep Wi-Fi alive
  /* signed compare: lastWifiTry can be set to a time *after* this pass's
     'now' (by wifiLeave), and unsigned subtraction would wrap to ~4 billion */
  if (!radioBusy && haveWifiCfg() && WiFi.status() != WL_CONNECTED &&
      (int32_t)(now - lastWifiTry) >= 15000) {
    lastWifiTry = now; Out.println("WiFi down -> reconnecting"); WiFi.begin(g_ssid, g_pass);
  }

  delay(5);
}
