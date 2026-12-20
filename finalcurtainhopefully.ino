/*
 * Curtain App - ESP32 + N20 DC motor + L293D H-Bridge driver
 *
 * The motor OPENS the curtain, then spins back the same amount so the
 * curtain can be closed by hand.
 * Serves a phone app (web page you add to your home screen) at
 * http://192.168.4.1 (or http://wakecurtain.local) with:
 *   - a big Open button (and Stop)
 *   - alarms: any time, any days (up to 8)
 *   - a 1-minute setup that times how long a full open takes
 *   - speed and direction settings
 * Also supports uploading new code over Wi-Fi (no USB cable needed after
 * the first upload): in the Arduino IDE pick the "wakecurtain" network port.
 *
 * Wiring (L293D H-Bridge 1):
 *   L293D Pin 1 (EN1)  -> ESP32 GPIO 27 (Speed / PWM)
 *   L293D Pin 2 (IN1)  -> ESP32 GPIO 26 (Direction 1)
 *   L293D Pin 7 (IN2)  -> ESP32 GPIO 14 (Direction 2)
 *   L293D Pin 3 (OUT1) -> N20 Motor Wire 1
 *   L293D Pin 6 (OUT2) -> N20 Motor Wire 2
 *   L293D Pin 4/5 (GND)-> Shared Ground (ESP32 + External Power -)
 *   L293D Pin 8 (VCC2) -> External Power + (Motor supply)
 *   L293D Pin 16 (VCC1)-> Mini560 5V out (shared with ESP32 VIN)
 *
 * Files: page.h is the app's look and buttons, icon.h is the home-screen icon.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <time.h>
#include "page.h"
#include "icon.h"
#include <WiFiMulti.h>

WiFiMulti wifiMulti;

// ---- EDIT THESE ----
const char* ssid         = "BELL174";
const char* password     = "A2937DAC916F";
const char* OTA_PASSWORD = "curtain";                  // asked for when you upload over Wi-Fi
const char* timeZone     = "EST5EDT,M3.2.0,M11.1.0";   // Eastern time, automatic daylight saving
const int REWIND_PCT     = 100;   // how far to spin back after opening, as % of the forward run
// ---------------------

const char* HOSTNAME = "wakecurtain";
const int EN1 = 14;                        // L293D Pin 1 (Enable / Speed PWM)
const int IN1 = 26;                        // L293D Pin 2 (Direction 1)
const int IN2 = 27;                        // L293D Pin 7 (Direction 2)
const int MAX_DUTY = 170;                  // 170/255 of 9V ~= 6V, the motor's rated voltage (raise to 255 if using a 6V supply)
const unsigned long NUDGE_MS = 500;        // "run a bit" in setup
const unsigned long PAUSE_MS = 800;        // rest between opening and spinning back
const unsigned long CAL_LIMIT_MS = 120000; // setup gives up after 2 minutes
const int MAX_ALARMS = 8;

// days: bit 0 = Sunday ... bit 6 = Saturday
struct Alarm { uint8_t used, en, h, m, days; };
Alarm alarms[MAX_ALARMS];

// OPENING/NUDGE/CALIB turn forward; PAUSE rests; REWIND spins back.
enum Mode { IDLE, OPENING, NUDGE, CALIB, PAUSE, REWIND };
Mode mode = IDLE;

unsigned long segStart = 0, segDur = 0, brakeUntil = 0;
unsigned long wound = 0;        // ms of forward turning not yet spun back
unsigned long runMs = 8000;     // time for a full open, measured by setup
bool calibrated = false;
int speedPct = 100;             // 40-100% of MAX_DUTY
bool reverseDir = false;
uint32_t lastOpened = 0;        // when the curtain last opened (unix time), 0 = never
long lastAlarmMinute = -1;

WebServer server(80);
Preferences prefs;

// ---------- motor ----------

// d = 1 turns the "open" way, -1 spins back, 0 lets it coast
// d = 1 turns the "open" way, -1 spins back, 0 lets it coast
void drive(int speed) {
  if (speed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(EN1, HIGH);
  } else if (speed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(EN1, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(EN1, LOW);
  }
}

// Brake for a moment so it stops sharply; updateMotor() lets it coast afterwards.
void brake() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(EN1, HIGH);
  brakeUntil = millis() + 150;
}

void startSeg(Mode m, int d, unsigned long dur) {
  mode = m;
  segStart = millis();
  segDur = dur;
  brakeUntil = 0;
  drive(d);
}

// Rest a moment, then spin back everything that was turned forward.
void beginRewind() {
  prefs.putULong("wound", wound);
  brake();
  if (wound == 0) { mode = IDLE; return; }
  mode = PAUSE;
  segStart = millis();
  segDur = PAUSE_MS;
}

// Stop right now, remembering how far forward it still is.
void stopMotor() {
  unsigned long el = min(millis() - segStart, segDur);
  if (mode == OPENING || mode == NUDGE || mode == CALIB) {
    wound += el;
  } else if (mode == REWIND) {
    unsigned long back = el * 100 / REWIND_PCT;
    wound = wound > back ? wound - back : 0;
  }
  mode = IDLE;
  brake();
  prefs.putULong("wound", wound);
}

void openCurtain() {
  if (mode != IDLE) return;   // already busy
  unsigned long left = wound < runMs ? runMs - wound : 0;
  if (left == 0) { beginRewind(); return; }
  startSeg(OPENING, 1, left);
  time_t now = time(nullptr);
  if (now > 1700000000) {
    lastOpened = (uint32_t)now;
    prefs.putULong("last", lastOpened);
  }
}

void updateMotor() {
  if (mode != IDLE && millis() - segStart >= segDur) {
    switch (mode) {
      case OPENING:
      case NUDGE:
      case CALIB:   // setup ran 2 minutes without being stopped
        wound += segDur;
        beginRewind();
        break;
      case PAUSE:
        startSeg(REWIND, -1, wound * REWIND_PCT / 100);
        break;
      case REWIND:
        wound = 0;
        mode = IDLE;
        brake();
        prefs.putULong("wound", 0);
        break;
      default:
        break;
    }
  }
  if (brakeUntil && (long)(millis() - brakeUntil) >= 0) {
    brakeUntil = 0;
    if (mode == IDLE || mode == PAUSE) drive(0);
  }
}

// ---------- setup / calibration ----------

bool calDone() {
  if (mode != CALIB) return false;
  unsigned long el = millis() - segStart;
  wound += el;
  if (el < 1000) { beginRewind(); return false; }
  runMs = el;
  calibrated = true;
  prefs.putULong("runms", runMs);
  prefs.putBool("cal", true);
  beginRewind();
  return true;
}

// ---------- saved settings ----------

void saveAlarms() { prefs.putBytes("alarms5", alarms, sizeof(alarms)); }

void loadSettings() {
  prefs.begin("curtain", false);
  memset(alarms, 0, sizeof(alarms));
  if (prefs.isKey("alarms5")) {
    prefs.getBytes("alarms5", alarms, sizeof(alarms));
  } else {
    // carry over the alarm from the old curtain code, if there was one
    int oldH = prefs.getInt("h", -1);
    if (oldH >= 0 && oldH <= 23) {
      alarms[0] = { 1, 1, (uint8_t)oldH, (uint8_t)constrain(prefs.getInt("m", 0), 0, 59), 127 };
      saveAlarms();
    }
  }
  runMs = prefs.getULong("runms", 8000);
  calibrated = prefs.getBool("cal", false);
  speedPct = prefs.getInt("speed", 100);
  reverseDir = prefs.getBool("rev", false);
  lastOpened = prefs.getULong("last", 0);
  wound = prefs.getULong("wound", 0);
}

// ---------- alarms ----------

void checkAlarms() {
  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year <= 120) return;
  long key = (long)t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min;
  if (key == lastAlarmMinute) return;
  lastAlarmMinute = key;
  for (int i = 0; i < MAX_ALARMS; i++) {
    Alarm& a = alarms[i];
    if (a.used && a.en && (a.days >> t.tm_wday & 1) && a.h == t.tm_hour && a.m == t.tm_min) {
      openCurtain();
    }
  }
}

// ---------- web app ----------

int argInt(const char* name, int def) {
  return server.hasArg(name) ? server.arg(name).toInt() : def;
}

String stateJson() {
  struct tm t;
  bool timeOk = getLocalTime(&t, 0) && t.tm_year > 120;
  const char* m = mode == OPENING ? "opening" : mode == NUDGE ? "nudge" : mode == CALIB ? "calib" :
                  mode == PAUSE ? "pause" : mode == REWIND ? "rewind" : "idle";
  unsigned long el = min(millis() - segStart, segDur);
  int prog = 0;
  unsigned long left = 0;   // ms until spinning back is finished
  if (mode == OPENING) prog = min(100UL, (wound + el) * 100 / max(1UL, runMs));
  if (mode == PAUSE)   left = (segDur - el) + wound * REWIND_PCT / 100;
  if (mode == REWIND)  left = segDur - el;

  String s;
  s.reserve(900);
  s += "{\"mode\":\""; s += m; s += "\"";
  s += ",\"prog\":";   s += prog;
  s += ",\"left\":";   s += left;
  s += ",\"wound\":";  s += wound;
  s += ",\"run\":";    s += runMs;
  s += ",\"cal\":";    s += calibrated ? 1 : 0;
  s += ",\"speed\":";  s += speedPct;
  s += ",\"rev\":";    s += reverseDir ? 1 : 0;
  s += ",\"last\":";   s += lastOpened;
  s += ",\"now\":";    s += (uint32_t)time(nullptr);
  s += ",\"timeOk\":"; s += timeOk ? 1 : 0;
  if (timeOk) {
    s += ",\"h\":";  s += t.tm_hour;
    s += ",\"m\":";  s += t.tm_min;
    s += ",\"wd\":"; s += t.tm_wday;
  }
s += ",\"ip\":\"";  s += WiFi.localIP().toString(); s += "\"";
  s += ",\"rssi\":";  s += WiFi.RSSI();
  s += ",\"alarms\":[";
  bool first = true;
  for (int i = 0; i < MAX_ALARMS; i++) {
    Alarm& a = alarms[i];
    if (!a.used) continue;
    if (!first) s += ",";
    first = false;
    s += "{\"id\":";    s += i;
    s += ",\"en\":";    s += a.en;
    s += ",\"h\":";     s += a.h;
    s += ",\"m\":";     s += a.m;
    s += ",\"days\":";  s += a.days;
    s += "}";
  }
  s += "]}";
  return s;
}

void sendState() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", stateJson());
}

void setupRoutes() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/manifest.json", HTTP_GET, []() { server.send_P(200, "application/manifest+json", MANIFEST_JSON); });
  server.on("/icon.png", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "max-age=86400");
    server.send_P(200, "image/png", (const char*)ICON_PNG, sizeof(ICON_PNG));
  });

  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/open", HTTP_ANY, []() { openCurtain(); sendState(); });
  server.on("/api/stop", HTTP_ANY, []() { if (mode != IDLE) stopMotor(); sendState(); });
  server.on("/api/rewind", HTTP_ANY, []() { if (mode == IDLE && wound > 0) beginRewind(); sendState(); });
  server.on("/api/nudge", HTTP_ANY, []() { if (mode == IDLE) startSeg(NUDGE, 1, NUDGE_MS); sendState(); });

  server.on("/api/cal/start", HTTP_ANY, []() {
    if (mode != IDLE) { server.send(400, "text/plain", "Wait for the motor to finish first."); return; }
    if (wound > 0) { server.send(400, "text/plain", "Tap Reset on the main screen first, so the motor starts from the beginning."); return; }
    startSeg(CALIB, 1, CAL_LIMIT_MS);
    sendState();
  });
  server.on("/api/cal/done", HTTP_ANY, []() {
    if (!calDone()) { server.send(400, "text/plain", "That was too quick. Tap Start and wait for the curtain to fully open."); return; }
    sendState();
  });
  server.on("/api/cal/cancel", HTTP_ANY, []() {
    if (mode == CALIB) { stopMotor(); beginRewind(); }
    sendState();
  });

  server.on("/api/alarm/save", HTTP_ANY, []() {
    int id = argInt("id", -1);
    if (id < 0 || id >= MAX_ALARMS || !alarms[id].used) {
      id = -1;
      for (int i = 0; i < MAX_ALARMS; i++) if (!alarms[i].used) { id = i; break; }
    }
    if (id < 0) { server.send(400, "text/plain", "You can have up to 8 alarms. Delete one first."); return; }
    int days = argInt("days", 0) & 127;
    if (!days) { server.send(400, "text/plain", "Pick at least one day."); return; }
    alarms[id] = { 1,
                   (uint8_t)(argInt("en", 1) ? 1 : 0),
                   (uint8_t)constrain(argInt("h", 7), 0, 23),
                   (uint8_t)constrain(argInt("m", 0), 0, 59),
                   (uint8_t)days };
    saveAlarms();
    sendState();
  });
  server.on("/api/alarm/delete", HTTP_ANY, []() {
    int id = argInt("id", -1);
    if (id >= 0 && id < MAX_ALARMS) { alarms[id].used = 0; saveAlarms(); }
    sendState();
  });

  server.on("/api/settings", HTTP_ANY, []() {
    if (server.hasArg("speed")) {
      int ns = constrain(argInt("speed", 100), 40, 100);
      if (ns != speedPct) {
        if (mode != IDLE) stopMotor();
        runMs = runMs * speedPct / ns;   // slower motor = longer run; keeps timing roughly right
        wound = wound * speedPct / ns;
        speedPct = ns;
        prefs.putInt("speed", speedPct);
        prefs.putULong("runms", runMs);
        prefs.putULong("wound", wound);
      }
    }
    if (server.hasArg("rev")) {
      if (mode != IDLE) stopMotor();
      reverseDir = argInt("rev", 0) != 0;
      prefs.putBool("rev", reverseDir);
    }
    sendState();
  });

  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302); });
}

// ---------- main ----------

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(EN1, OUTPUT);
  digitalWrite(EN1, LOW);  // Start stopped (no PWM)
  // ledcAttach(EN1, 20000, 8);  // Disabled PWM for L293D compatibility

  // Keep loadSettings(); here if your sketch uses it
  loadSettings();

  WiFi.mode(WIFI_STA);
  wifiMulti.addAP(ssid, password);
  // Add the second household's Wi-Fi below on your final edit:
  // wifiMulti.addAP("SECOND_HOME_WIFI_NAME", "SECOND_HOME_PASSWORD");

  unsigned long startAttempt = millis();
  while (wifiMulti.run() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
  }

  // Commented out offline / laptop-only lines:
  // configTzTime(timeZone, "pool.ntp.org", "time.google.com");
  // ArduinoOTA.setHostname(HOSTNAME);
  // ArduinoOTA.setPassword(OTA_PASSWORD);
  // ArduinoOTA.onStart([]() { if (mode != IDLE) stopMotor(); drive(0); });
  // ArduinoOTA.begin();
  // MDNS.begin("wakecurtain");
  // MDNS.addService("http", "tcp", 80);

  setupRoutes();
  server.begin();
}

void loop() {
  // ArduinoOTA.handle();  // Commented out
    // ArduinoOTA.handle();  // Commented out
  wifiMulti.run();
  server.handleClient();
  updateMotor();
  checkAlarms();

  // Keep any existing timer/motor-stop logic from your original loop() here
}
