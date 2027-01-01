/*
 * RC-Leckagesensor - Wassermelder fuer RC-Modellboote
 * Autor: PiperPilot
 *
 * Bis zu zwei Fuehler in der Bilge, gemessen ueber ADC mit getaktetem
 * Pull-up (einmal pro Sekunde 50 ms), damit die Kontakte kaum korrodieren.
 * Alarm nach einstellbarer Zeit, gemeldet
 *   - per CRSF-Telemetrie an den Sender (Temperatur-Frame, siehe README),
 *   - mit der Onboard-LED und einem Alarmausgang (Summer/Lampe).
 * Einstellungen ueber das Lua-Menue am Sender oder die Weboberflaeche.
 *
 * Boards und Pins: board_config.h. Versionen: CHANGELOG.md.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "board_config.h"

#include "src/RC_Common/rc_common.h"
#include "src/RC_Common/CRSF_ESP32/crsf_esp32.h"
#include "src/RC_Common/lua_menu.h"
#include "src/RC_Common/settings_common.h"
#include "src/RC_Common/status_led.h"
#include "src/RC_Common/wifi_failsafe.h"
#include "src/RC_Common/web_common.h"
#include "src/RC_Common/factory_reset.h"   // v0.11: Werkseinstellung
#include "src/RC_Common/rc_restart.h"      // v0.18: einheitlicher Neustart
#include "src/RC_Common/wifi_ap.h"   // RC_Common 1.10.2: DHCP ohne Router, Seite mit Zeitlimit

// Version als Zahl (10 = v0.10), geht auch als CRSF "Parameter Version" raus
static constexpr int Version = 20;

// ── Messung ─────────────────────────────────────────────────────────
static constexpr unsigned long MESS_INTERVALL_MS = 1000;
// Fuehlertypen: 0 Eigenbau 100k, 1 Grove Water Sensor 1M, 2 Modul mit
// Transistor (rotes "Water Level Sensor"-Modul, S8050): beim Modul STEIGT
// die Spannung mit Wasser (Emitterfolger, max. ca. 3,3 V - 0,7 V).
// 3 Ohne VCC: Fuehler (z. B. Grove, VCC frei) nur an Mess-GPIO und GND, der
// interne Pull-up (ca. 45 kOhm) wird nur zum Messen eingeschaltet, danach
// zieht der Pin auf LOW (Fuehler spannungslos). Entscheidung digital
// (LOW = nass), die Spannung wird nur zur Info gemessen. So soll der Sensor
// spaeter an RX eines UART-Ports der Module laufen (TX frei).
// Ladezeit vor dem Lesen: Eigenbau 100k/100nF = 5 x 10 ms, Grove 1M (mit
// 10 nF, auch ohne oder bis 100 nF) laenger.
static constexpr uint8_t       SENSOR_TYPES        = 4;
static constexpr unsigned long MESS_LADEZEIT_MS[4] = {50, 250, 50, 50};
static constexpr uint8_t       THR_DEFAULT[4]      = {30, 50, 30, 50};
static constexpr uint32_t      MV_MODUL_NASS       = 2600;
static constexpr unsigned long CRSF_TIMEOUT_MS   = 2000;
static constexpr unsigned long TEST_DAUER_MS     = 10000;
static constexpr uint32_t      MV_TROCKEN        = 3300;  // Knoten ohne Wasser

// ── Einstellungen (NVS-Namensraum "leck") ───────────────────────────
static RcCommonSettings rc;          // WLAN, Geraetename, Moduladresse
static uint8_t g_type     = 0;       // Fuehlertyp: 0 Eigenbau 100k, 1 Grove 1M, 2 Modul S8050
static uint8_t g_thr      = 30;      // Schwelle in % Naesse
static uint8_t g_alarmSec = 3;       // so viele nasse Messungen = Alarm
static bool    g_s2       = false;   // Fuehler 2 angeschlossen
static uint8_t g_outMode  = 1;       // 0 aus, 1 Dauer, 2 Blinken
static uint8_t g_teleId   = 0;       // CRSF-Quelle des Temperatur-Frames
static bool    g_ledRgb   = LED_RGB_DEFAULT;

// ── Zustand ─────────────────────────────────────────────────────────
static uint8_t  g_wet[2]   = {0, 0};   // Naesse 0-100 %
static uint32_t g_mv[2]    = {0, 0};   // gemessene Spannung
static uint8_t  g_wetCnt   = 0;        // nasse Messungen in Folge
static uint8_t  g_dryCnt   = 0;        // trockene Messungen in Folge
static bool     g_alarm    = false;
static unsigned long g_testUntil = 0;
static unsigned long g_lastCrsf  = 0;
static bool     g_busOk    = false;
static uint32_t g_alarmCount = 0;

CRSF crsf;
static WebServer   webServer(80);
static StatusLed   statusLed;
static WifiFailsafe wifiFs;
static bool        g_apActive = false;

static bool testActive() { return g_testUntil && (long)(g_testUntil - millis()) > 0; }
static bool alarmShown() { return g_alarm || testActive(); }
static uint8_t crsfAddr() { return 0xC0 + (uint8_t)constrain(rc.moduleAddr, 0, 15); }

// ── NVS ─────────────────────────────────────────────────────────────
static void defaults() {
    memset(&rc, 0, sizeof(rc));
    strcpy(rc.ssid, "RC-Leckagesensor");
    strcpy(rc.pass, "12345678");
    strcpy(rc.ip, "192.168.1.1");
    strcpy(rc.devName, "Leckagesensor");
    rc.moduleAddr  = 12;
    rc.wifiAuto    = false;   // v0.18: Auto-WLAN ab Werk aus (alle Module gleich)
    rc.wifiTimeout = 60;
    rc.wifiAlways  = true;
}

static void sanitize() {
    rcSettingsSanitize(rc);
    if (rc.moduleAddr > 15) rc.moduleAddr = 15;
    g_thr      = constrain(g_thr, 5, 95);
    g_alarmSec = constrain(g_alarmSec, 1, 30);
    if (g_outMode > 2) g_outMode = 1;
    if (g_teleId > 31) g_teleId = 0;
    if (g_type >= SENSOR_TYPES) g_type = 0;
}

static void nvsLoad() {
    defaults();
    Preferences p;
    p.begin("leck", true);
    rcSettingsLoad(p, rc, nullptr);
    g_type     = p.getUChar("ftyp", g_type);
    g_thr      = p.getUChar("thr", g_thr);
    g_alarmSec = p.getUChar("asec", g_alarmSec);
    g_s2       = p.getBool("s2", g_s2);
    g_outMode  = p.getUChar("aout", g_outMode);
    g_teleId   = p.getUChar("tid", g_teleId);
    g_ledRgb   = p.getBool("ledrgb", g_ledRgb);
    p.end();
    sanitize();
}

static void nvsSave() {
    sanitize();
    Preferences p;
    p.begin("leck", false);
    rcSettingsSave(p, rc);
    p.putUChar("ftyp", g_type);
    p.putUChar("thr", g_thr);
    p.putUChar("asec", g_alarmSec);
    p.putBool("s2", g_s2);
    p.putUChar("aout", g_outMode);
    p.putUChar("tid", g_teleId);
    p.putBool("ledrgb", g_ledRgb);
    p.end();
}

// ── Messung ─────────────────────────────────────────────────────────
// Takt-GPIO HIGH, nach 50 ms ADC lesen, Takt wieder LOW: zwischen den
// Messungen liegen beide Fuehler auf 0 V (keine Elektrolyse).
static void measureLoop() {
    static unsigned long start = 0;
    static bool charging = false;
    unsigned long now = millis();
    if (!charging) {
        if (now - start < MESS_INTERVALL_MS) return;
        start = now;
        charging = true;
        for (int i = 0; i < 2; i++) {
            if (g_type == 3) {   // ohne VCC: Takt bleibt LOW, interner Pull-up
                digitalWrite(SENS_TAKT[i], LOW);
                pinMode(SENS_MESS[i], INPUT_PULLUP);
            } else {
                pinMode(SENS_MESS[i], INPUT);
                digitalWrite(SENS_TAKT[i], HIGH);
            }
        }
        return;
    }
    if (now - start < MESS_LADEZEIT_MS[g_type]) return;
    charging = false;
    for (int i = 0; i < 2; i++) {
        if (g_type == 3) {
            bool low = digitalRead(SENS_MESS[i]) == LOW;
            g_mv[i] = analogReadMilliVolts(SENS_MESS[i]);   // nur Info
            pinMode(SENS_MESS[i], OUTPUT);
            digitalWrite(SENS_MESS[i], LOW);                // spannungslos
            g_wet[i] = low ? 100 : 0;
            continue;
        }
        g_mv[i] = analogReadMilliVolts(SENS_MESS[i]);
        digitalWrite(SENS_TAKT[i], LOW);
        if (g_type == 2) {   // Modul mit Transistor: hoch = nass
            uint32_t mv = min(g_mv[i], MV_MODUL_NASS);
            g_wet[i] = (uint8_t)(mv * 100 / MV_MODUL_NASS);
        } else {             // Pull-up: tief = nass
            uint32_t mv = min(g_mv[i], MV_TROCKEN);
            g_wet[i] = (uint8_t)((MV_TROCKEN - mv) * 100 / MV_TROCKEN);
        }
    }
    if (!g_s2) g_wet[1] = 0;

    bool wet = g_wet[0] >= g_thr || (g_s2 && g_wet[1] >= g_thr);
    if (wet) { g_dryCnt = 0; if (g_wetCnt < 255) g_wetCnt++; }
    else     { g_wetCnt = 0; if (g_dryCnt < 255) g_dryCnt++; }
    if (!g_alarm && g_wetCnt >= g_alarmSec) {
        g_alarm = true;
        g_alarmCount++;
        Serial.printf("LECK-ALARM: Fuehler 1 %u %%, Fuehler 2 %u %%\n", g_wet[0], g_wet[1]);
    } else if (g_alarm && g_dryCnt >= g_alarmSec) {
        g_alarm = false;
        Serial.println("Leck-Alarm vorbei (wieder trocken)");
    }

    // Telemetrie: Temperatur-Frame, Werte in 0,1 Einheiten
    //   Wert 1 = Alarm (0 oder 100), Wert 2/3 = Naesse Fuehler 1/2 in %
    if (g_busOk) {
        crsf.send_tele_Temp(g_teleId, {alarmShown() ? 1000 : 0,
                                       (int32_t)g_wet[0] * 10, (int32_t)g_wet[1] * 10});
    }
}

static void alarmOutput() {
    bool on = false;
    if (alarmShown()) {
        if (g_outMode == 1) on = true;
        else if (g_outMode == 2) on = (millis() / 500) % 2 == 0;
    }
    digitalWrite(ALARM_PIN, on ? HIGH : LOW);
}

static FactoryButton bootBtn;   // v0.11, siehe bootButtonCheck()

static void updateLed() {
    unsigned long now = millis();
    statusLed.setRgbOrder(g_ledRgb);
    uint8_t fr, fg, fb;   // v0.11: BOOT gehalten -> blau / rot blinkend / rot
    if (factoryButtonLook(bootBtn.phase(now), now, true, fr, fg, fb)) { statusLed.writeRgb(fr, fg, fb); return; }
    if (alarmShown()) {
        // Alarm: rot blinkend 250/250 ms (einfache LED: Dauerlicht)
#if LED_WS2812
        statusLed.writeRgb((now / 250) % 2 == 0 ? 40 : 0, 0, 0);
#else
        statusLed.writeRgb(40, 0, 0);
#endif
        return;
    }
    const LinkStatistics& ls = crsf.getLinkStatistics();
    StatusLedInput in = {};
    in.configError   = crsf.isDuplicateAddress();
    in.crsf          = true;
    in.busOk         = g_busOk;
    in.lastRcFrameMs = crsf.getLastRcFrameMs();
    in.linkStatsMs   = ls.lastUpdate;
    in.uplinkLQ      = ls.uplinkLQ;
    statusLed.update(statusLedMode(in, now), now, in.configError, g_apActive);
}

// ── WLAN ────────────────────────────────────────────────────────────
static void apOn() {
    if (g_apActive) return;
    IPAddress ip, mask(255, 255, 255, 0);
    if (!ip.fromString(rc.ip)) ip.fromString("192.168.1.1");
    WiFi.softAPConfig(ip, ip, mask);
    WiFi.softAP(rc.ssid, rc.pass);
    rcApDhcpOhneRouter();   // RC_Common 1.10.2: Windows trennt sonst nach einigen Minuten
    g_apActive = true;
    Serial.printf("WLAN an: %s, http://%s\n", rc.ssid, WiFi.softAPIP().toString().c_str());
}

static void apOff() {
    if (!g_apActive) return;
    WiFi.softAPdisconnect(true);
    g_apActive = false;
    Serial.println("WLAN aus");
}

// BOOT-Taste, ausgewertet beim Loslassen (v0.11, RC_Common FactoryButton):
// 2-5 s = WLAN an/aus, 10-15 s = Werkseinstellung, > 15 s = abgebrochen
static void bootButtonCheck() {
    uint8_t ev = bootBtn.update(digitalRead(BOOT_BTN_PIN) == LOW, millis());
    if (ev == FBTN_EV_WIFI) { if (g_apActive) apOff(); else apOn(); }
    else if (ev == FBTN_EV_RESET) { Serial.println("BOOT-Taste: Werkseinstellung"); rcFactoryRequest(RC_FACTORY_RESET); }
}

// v0.11: Werkseinstellung, loescht NVS "leck" komplett
static const char* const FACTORY_NS[] = {"leck"};
static const RcFactoryConfig FACTORY_CFG = {FACTORY_NS, 1, nullptr, 0, "RC-Leckagesensor", false, nullptr};

// ── Lua-Menue ───────────────────────────────────────────────────────
// v0.18: einheitlicher Neustart (RC_Common 1.15.0 rc_restart.h): speichern,
// 500 ms nach der Antwort neu starten; war der WLAN-AP an, ist er danach
// sofort wieder an
static bool restartApActive() { return g_apActive; }
static const RcRestartConfig RESTART_CFG = {nvsSave, nullptr, restartApActive};
static uint8_t luaGetRestart(uint8_t)            { return rcRestartPending() ? 1 : 0; }
static void    luaSetRestart(uint8_t, uint8_t v) { if (v) rcRestartRequest(); }

static constexpr uint8_t FACTORY_FI = 18;   // v0.11: Ordner "Werkseinstellung" (18-21)
static constexpr uint8_t RESTART_FI = 22;   // v0.18: Neustart (Hauptmenue)
static constexpr uint8_t LUA_COUNT = 22;
static LuaItem luaItems[LUA_COUNT + 1];
static LuaMenu luaMenu(luaItems, LUA_COUNT + 1);

static uint8_t lgAddr(uint8_t)            { return (uint8_t)rc.moduleAddr; }
static void    lsAddr(uint8_t, uint8_t v) { rc.moduleAddr = v; crsf.setDeviceAddress(crsfAddr()); nvsSave(); }
// Fuehlertyp wechseln setzt die Schwelle auf den Vorschlag des Typs
static void setType(uint8_t t) { if (t >= SENSOR_TYPES) t = 0; if (t != g_type) { g_type = t; g_thr = THR_DEFAULT[t]; } }
static uint8_t lgType(uint8_t)            { return g_type; }
static void    lsType(uint8_t, uint8_t v) { setType(v); nvsSave(); }
static uint8_t lgThr(uint8_t)             { return g_thr; }
static void    lsThr(uint8_t, uint8_t v)  { g_thr = v; nvsSave(); }
static uint8_t lgSec(uint8_t)             { return g_alarmSec; }
static void    lsSec(uint8_t, uint8_t v)  { g_alarmSec = v; nvsSave(); }
static uint8_t lgS2(uint8_t)              { return g_s2 ? 1 : 0; }
static void    lsS2(uint8_t, uint8_t v)   { g_s2 = v != 0; nvsSave(); }
static uint8_t lgOut(uint8_t)             { return g_outMode; }
static void    lsOut(uint8_t, uint8_t v)  { g_outMode = v; nvsSave(); }
static uint8_t lgTid(uint8_t)             { return g_teleId; }
static void    lsTid(uint8_t, uint8_t v)  { g_teleId = v; nvsSave(); }
static uint8_t lgTest(uint8_t)            { return testActive() ? 1 : 0; }
static void    lsTest(uint8_t, uint8_t v) { g_testUntil = v ? millis() + TEST_DAUER_MS : 0; }
static uint8_t lgRgb(uint8_t)             { return g_ledRgb ? 0 : 1; }
static void    lsRgb(uint8_t, uint8_t v)  { g_ledRgb = (v == 0); nvsSave(); }
static uint8_t lgWAuto(uint8_t)           { return rc.wifiAuto ? 1 : 0; }
static void    lsWAuto(uint8_t, uint8_t v){ rc.wifiAuto = v != 0; nvsSave(); }
static uint8_t lgWTmo(uint8_t)            { return (uint8_t)rc.wifiTimeout; }
static void    lsWTmo(uint8_t, uint8_t v) { rc.wifiTimeout = v; nvsSave(); }
static uint8_t lgWAlw(uint8_t)            { return rc.wifiAlways ? 1 : 0; }
static void    lsWAlw(uint8_t, uint8_t v) { rc.wifiAlways = v != 0; nvsSave(); if (v) apOn(); }

static void lvSensor(uint8_t i, LuaView& v, char* buf) {
    if (i == 1 && !g_s2) { v.hidden = true; return; }
    snprintf(buf, LUA_VIEW_BUF, "%u %% (%s)", g_wet[i], g_wet[i] >= g_thr ? "nass" : "trocken");
    v.text = buf;
}
static void lvStatus(uint8_t, LuaView& v, char*) {
    v.text = testActive() ? "TEST-ALARM" : g_alarm ? "LECK-ALARM" : "trocken";
}
static void lvHide(uint8_t, LuaView& v, char*) { v.hidden = true; }

static void buildLuaMenu() {
    LuaMenu& m = luaMenu;
    m.clear();
    m.folder(0, 0, "");
    static char ver[16];
    snprintf(ver, sizeof(ver), "v%d.%02d %s", Version / 100, Version % 100, BOARD_NAME);
    m.info(1, 0, "Version", ver);
    m.info(2, 0, "Status", "")->view = lvStatus;
    m.info(3, 0, "Fuehler 1", "")->view = lvSensor;
    LuaItem* f2 = m.info(4, 0, "Fuehler 2", "");
    f2->view = lvSensor;
    f2->arg  = 1;
    m.u8(5, 0, "Schwelle", 5, 95, "%", lgThr, lsThr);
    m.u8(6, 0, "Alarm nach", 1, 30, "s", lgSec, lsSec);
    m.select(7, 0, "Fuehler 2 benutzen", "Aus;An", lgS2, lsS2);
    m.select(8, 0, "Alarmausgang", "Aus;Dauer;Blinken", lgOut, lsOut);
    m.select(9, 0, "Alarm testen", "Aus;10 s", lgTest, lsTest);
    m.u8(10, 0, "Modul Adresse", 0, 15, "", lgAddr, lsAddr);
    m.u8(11, 0, "Telemetrie ID", 0, 31, "", lgTid, lsTid);
#if LED_WS2812
    m.select(12, 0, "LED Farbfolge", "RGB (S3-Zero);GRB", lgRgb, lsRgb);
#else
    m.info(12, 0, "LED Farbfolge", "keine RGB-LED")->view = lvHide;
#endif
    m.folder(13, 0, "WLAN");
    m.select(14, 13, "Auto-Failsafe", "Aus;Ein", lgWAuto, lsWAuto);
    m.u8(15, 13, "Auto Timeout", 5, 240, "s", lgWTmo, lsWTmo);
    m.select(16, 13, "Dauerhaft an", "Aus;Ein", lgWAlw, lsWAlw);
    m.select(17, 0, "Fuehlertyp", "Eigenbau 100k;Grove 1M;Modul S8050;Ohne VCC (int. Pull-up)", lgType, lsType);
    factoryLuaAdd(m, FACTORY_FI);   // v0.11: Werkseinstellung, gleich wie in den Modulen
    // v0.18: Neustart (wie in allen Modulen), wirkt 500 ms nach der Antwort
    m.select(RESTART_FI, 0, "Neustart", "Nein;Jetzt", luaGetRestart, luaSetRestart);
    static_assert(FACTORY_FI + 4 == RESTART_FI && RESTART_FI == LUA_COUNT, "Lua-Feldnummern nicht lueckenlos");
}

static void crsfLoop() {
    crsf.read_packets(0);
    static uint32_t lastValid = 0;
    uint32_t v = crsf.getValidFrames();
    if (v != lastValid) { lastValid = v; g_lastCrsf = millis(); g_busOk = true; }
    if (millis() - g_lastCrsf > CRSF_TIMEOUT_MS) g_busOk = false;

    uint16_t slot = (uint16_t)constrain(rc.moduleAddr, 0, 15) * 2 * 5;   // wie die anderen Module
    if (crsf.getDeviceInfoReplyPending() && millis() - crsf.getPingTime() >= slot) {
        crsf.setDeviceInfoReplyPending(false);
        char name[24];
        snprintf(name, sizeof(name), "%s@%d", rc.devName, rc.moduleAddr);
        crsf.send_device_info(name, luaMenu.maxId(), (uint8_t)(Version & 0xFF));
    }
    if (crsf.getDeviceReadReplyPending()) {
        crsf.setDeviceReadReplyPending(false);
        luaMenu.send(crsf, crsf.getParamReadIndex());
    }
    if (crsf.getDeviceWriteReplyPending()) {
        uint8_t i = crsf.getParamWriteIndex(), val = crsf.getParamWriteValue();
        crsf.setDeviceWriteReplyPending(false);
        luaMenu.write(i, val);
        luaMenu.send(crsf, i);
    }
    if (crsf.getDeviceCommandReplyPending()) crsf.setDeviceCommandReplyPending(false);
}

// ── Weboberflaeche ──────────────────────────────────────────────────
#include "webui.h"

static void sendJson(const String& s) {
    webServer.sendHeader("Cache-Control", "no-cache");
    webServer.send(200, "application/json", s);
}
static void sendOk()  { sendJson("{\"ok\":true}"); }
static void sendErr(const char* e) {
    webServer.send(400, "application/json", String("{\"ok\":false,\"error\":\"") + e + "\"}");
}

static void handleStatus() {
    const LinkStatistics& ls = crsf.getLinkStatistics();
    bool rgb = LED_WS2812;
    String j = "{";
    j += "\"version\":\"" + String(Version / 100) + "." + (Version % 100 < 10 ? "0" : "") + String(Version % 100) + "\"";
    j += ",\"board\":\"" BOARD_NAME "\"";
    j += ",\"rc\":" + String(g_busOk ? "true" : "false");
    j += ",\"lq\":" + String(ls.uplinkLQ);
    j += ",\"alarm\":" + String(g_alarm ? "true" : "false");
    j += ",\"test\":" + String(testActive() ? "true" : "false");
    j += ",\"alarmCount\":" + String(g_alarmCount);
    j += ",\"wetCount\":" + String(g_wetCnt);
    j += ",\"s2\":" + String(g_s2 ? "true" : "false");
    j += ",\"wet\":[" + String(g_wet[0]) + "," + String(g_wet[1]) + "]";
    j += ",\"mv\":[" + String(g_mv[0]) + "," + String(g_mv[1]) + "]";
    j += ",\"thr\":" + String(g_thr);
    j += ",\"moduleAddr\":" + String(rc.moduleAddr);
    j += ",\"dupAddr\":" + String(crsf.isDuplicateAddress() ? "true" : "false");
    j += ",\"ledText\":\"" + webJsonEscape(alarmShown() ? (rgb ? "rot blinkend: Leck-Alarm" : "Dauerlicht: Leck-Alarm")
        : statusLedText(statusLedMode({crsf.isDuplicateAddress(), true, g_busOk, crsf.getLastRcFrameMs(),
                                       ls.lastUpdate, ls.uplinkLQ, 0, false}, millis()),
                        crsf.isDuplicateAddress(), g_apActive, rgb)) + "\"";
    j += ",\"uptime\":" + String(millis() / 1000);
    j += "}";
    sendJson(j);
}

static String configJson() {
    String j = "{\"type\":\"leckagesensor\"";
    j += ",\"thr\":" + String(g_thr);
    j += ",\"alarmSec\":" + String(g_alarmSec);
    j += ",\"sensorType\":" + String(g_type);
    j += ",\"s2\":" + String(g_s2 ? "true" : "false");
    j += ",\"outMode\":" + String(g_outMode);
    j += ",\"teleId\":" + String(g_teleId);
    j += ",\"moduleAddr\":" + String(rc.moduleAddr);
    j += ",\"ledRgb\":" + String(g_ledRgb ? "true" : "false");
    j += ",\"rgbLed\":" + String(LED_WS2812 ? "true" : "false");
    j += ",\"ssid\":\"" + webJsonEscape(rc.ssid) + "\"";
    j += ",\"ip\":\"" + webJsonEscape(rc.ip) + "\"";
    j += ",\"devName\":\"" + webJsonEscape(rc.devName) + "\"";
    j += ",\"wifiAuto\":" + String(rc.wifiAuto ? "true" : "false");
    j += ",\"wifiTimeout\":" + String(rc.wifiTimeout);
    j += ",\"wifiAlways\":" + String(rc.wifiAlways ? "true" : "false");
    j += "}";
    return j;
}

static void handleConfig() {
    if (webServer.method() == HTTP_GET) { sendJson(configJson()); return; }
    if (!webServer.hasArg("plain")) { sendErr("bad_request"); return; }
    String b = webServer.arg("plain");
    int iv; bool bv; String sv;
    if (webJsonInt(b, "sensorType", iv)) setType((uint8_t)constrain(iv, 0, SENSOR_TYPES - 1));
    if (webJsonInt(b, "thr", iv))         g_thr = (uint8_t)constrain(iv, 5, 95);
    if (webJsonInt(b, "alarmSec", iv))    g_alarmSec = (uint8_t)constrain(iv, 1, 30);
    if (webJsonBool(b, "s2", bv))         g_s2 = bv;
    if (webJsonInt(b, "outMode", iv))     g_outMode = (uint8_t)constrain(iv, 0, 2);
    if (webJsonInt(b, "teleId", iv))      g_teleId = (uint8_t)constrain(iv, 0, 31);
    if (webJsonInt(b, "moduleAddr", iv)) { rc.moduleAddr = constrain(iv, 0, 15); crsf.setDeviceAddress(crsfAddr()); }
    if (webJsonBool(b, "ledRgb", bv))     g_ledRgb = bv;
    if (webJsonString(b, "ssid", sv) && sv.length() >= 1 && sv.length() <= 32) strlcpy(rc.ssid, sv.c_str(), sizeof(rc.ssid));
    if (webJsonString(b, "pass", sv)) {
        if (sv.length() < 8 || sv.length() > 64) { sendErr("pass_length"); return; }
        strlcpy(rc.pass, sv.c_str(), sizeof(rc.pass));
    }
    if (webJsonString(b, "ip", sv)) {
        IPAddress t;
        if (!t.fromString(sv)) { sendErr("bad_ip"); return; }
        strlcpy(rc.ip, sv.c_str(), sizeof(rc.ip));
    }
    if (webJsonString(b, "devName", sv) && sv.length() >= 1) strlcpy(rc.devName, sv.c_str(), sizeof(rc.devName));
    if (webJsonBool(b, "wifiAuto", bv))   rc.wifiAuto = bv;
    if (webJsonInt(b, "wifiTimeout", iv)) rc.wifiTimeout = (uint16_t)constrain(iv, 5, 240);
    if (webJsonBool(b, "wifiAlways", bv)) rc.wifiAlways = bv;
    nvsSave();
    sendOk();
}

static void handleTest() {
    String b = webServer.arg("plain");
    bool on = true;
    webJsonBool(b, "on", on);
    g_testUntil = on ? millis() + TEST_DAUER_MS : 0;
    sendOk();
}

static void webBegin() {
    // Treiber anlegen, bevor der Server startet. v0.17: im STA-Modus (ohne
    // Anmelden, sendet nichts). Vorher WiFi.mode(WIFI_AP): das startete den
    // im ESP32 gespeicherten Zugang sofort sichtbar, auch bei "Dauerhaft an"
    // = aus. Den AP schaltet jetzt nur apOn() ein.
    WiFi.setSleep(false);
    WiFi.mode(WIFI_STA);
    webServer.on("/", HTTP_GET, [] { rcSendPage(webServer, "text/html", (const uint8_t*)WEBUI_HTML, strlen(WEBUI_HTML)); });   // RC_Common 1.10.2: 3 s Zeitlimit
    webServer.on("/api/status",  HTTP_GET,  handleStatus);
    webServer.on("/api/config",  HTTP_GET,  handleConfig);
    webServer.on("/api/config",  HTTP_POST, handleConfig);
    webServer.on("/api/test",    HTTP_POST, handleTest);
    webServer.on("/api/restart", HTTP_POST, [] { sendOk(); rcRestartRequest(); });   // v0.18: RC_Common rc_restart.h
    webCommonRegister(webServer, nvsSave);   // /api/otaupdate, /rc_common.js
    rcFactoryRegister(webServer);            // v0.11: /api/factory, Werkseinstellung + Rueckholen
    webServer.begin();
    if (rc.wifiAlways || rcRestartKeepAp()) apOn();   // v0.18: nach gewolltem Neustart mit WLAN an wieder an
}

// ── Setup / Loop ────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    nvsLoad();
    rcFactoryBegin(FACTORY_CFG);   // v0.11
    rcRestartBegin(RESTART_CFG);   // v0.18: liest den WLAN-Merker vom letzten Neustart

    for (int i = 0; i < 2; i++) {
        pinMode(SENS_TAKT[i], OUTPUT);
        digitalWrite(SENS_TAKT[i], LOW);
        pinMode(SENS_MESS[i], INPUT);
        analogSetPinAttenuation(SENS_MESS[i], ADC_11db);
    }
    pinMode(ALARM_PIN, OUTPUT);
    digitalWrite(ALARM_PIN, LOW);
    pinMode(BOOT_BTN_PIN, INPUT_PULLUP);

    crsf.init_crsf(&CRSF_SERIAL, CRSF_RX, CRSF_TX);
    crsf.setDeviceAddress(crsfAddr());
    buildLuaMenu();

    statusLed.begin(LED_PIN, LED_WS2812, LED_BRIGHTNESS, LED_ACTIVE_HIGH);
    webBegin();

    Serial.printf("RC-Leckagesensor %s v%d.%02d (RC_Common %s), CRSF RX %d TX %d, Adresse 0x%02X\n",
                  BOARD_NAME, Version / 100, Version % 100, RC_COMMON_VERSION, CRSF_RX, CRSF_TX, crsfAddr());
}

void loop() {
    rcFactoryLoop();   // v0.11: Werkseinstellung/Rueckholen, startet danach neu
    bootButtonCheck();
    crsfLoop();
    measureLoop();
    alarmOutput();
    updateLed();
    if (wifiFs.check(millis(), rc.wifiAlways, rc.wifiAuto, rc.wifiTimeout, g_busOk, g_apActive)) apOn();
    if (g_apActive) webServer.handleClient();
    rcRestartLoop();   // v0.18: Neustart aus Web/Lua, 500 ms nach der Antwort
}
