// Demo-Zustand fuer das Rendern der Weboberflaeche auf dem PC.
// Alle Werte sind erfunden. Nichts davon ist eine echte Zugangsangabe.
#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <RTClib.h>
#include <ArduinoJson.h>
#include "storage.h"
#include "door.h"
#include "logic.h"
#include "motor.h"
#include "light.h"
#include "lux.h"
#include "system.h"
#include "logger.h"
#include "bme.h"
#include "climate.h"
#include "mqtt.h"
#include "telegram.h"
#include "relay.h"

SerialStub Serial;
EspStub ESP;
WiFiStub WiFi;
WebServer server;
uint32_t EspStub::getFreeHeap() { return 214632; }
unsigned long g_millis = 3UL * 3600UL * 1000UL + 17UL * 60000UL;
unsigned long millis() { return g_millis; }

const char *FW_VERSION = "5.1.3";
DateTime g_now(2026, 6, 14, 7, 42, 10);
DateTime RTC_DS3231::now() { return g_now; }
DateTime nowRTC() { return g_now; }
RTC_DS3231 rtc;
bool rtcOk = true;

Settings settings;
MqttSettings mqttSettings = {true, "192.168.178.20", 1883, "stall", "demo-passwort", "cooptronic", "huehnerklappe"};
TelegramSettings telegramSettings = {true, "123456789:DEMO-TOKEN-NICHT-ECHT", "-1001234567890", 8, 30, true, true};

String openMode = "light", closeMode = "light", openTime = "07:00", closeTime = "21:30";
int openLightThreshold = 120, closeLightThreshold = 15;
int lampPreOpen = 15, lampPostOpen = 10, lampPreClose = 20, lampPostClose = 10, closeDelayMin = 10;
String uiTheme = "auto";
long openPosition = 14200, closePosition = 13800;
bool useLimitSwitches = false;

Door2Settings door2Settings;
String door2OpenMode = "time", door2CloseMode = "light", door2OpenTime = "08:00", door2CloseTime = "21:00";
int door2OpenLightThreshold = 150, door2CloseLightThreshold = 10, door2CloseDelayMin = 5;
long door2OpenPosition = 9500, door2ClosePosition = 9200;
bool door2Open = false, door2UseLimitSwitches = true;
float door2BlockadeThresholdA = 1.8f;

bool doorOpen = true;
MotorState motorState = MOTOR_STOPPED, motor2State = MOTOR_STOPPED;
String motorReason = "Lichtautomatik";
unsigned long motorStartedAt = 0;
unsigned long manualOverrideUntil = 0;
bool learningActive = false, learningOpenDone = false;
unsigned long learnStartTime = 0;

bool lightActive = false, manualLightActive = false, stallLightActive = false, rgbRedActive = false;
LightState lightState = LIGHT_OFF;
unsigned long lightStateUntil = 0;
bool stallLightAutoOff = true;
int stallLightMinutes = 30;
uint8_t rgbColorR = 255, rgbColorG = 160, rgbColorB = 40, rgbColorW = 80, rgbBrightness = 180, rgbRedBrightness = 60;
bool nightAlarmEnabled = true;
uint8_t nightAlarmH = 22, nightAlarmM = 30;

float lux = 412.6f;
bool lightAutomationAvailable = true;
bool forecastTestMode = false;
float testLuxStart = 5, testLuxEnd = 300, testDurationMin = 20;
unsigned long testStartMillis = 0;

bool blockadeEnabled = true;
float blockadeThresholdA = 2.2f, currentBaseline = 0.06f, peakCurrentA = 1.12f;

bool bmeOk = true;
float bmeTemp = 14.8f, bmeHumidity = 71.5f, bmePressure = 1012.4f;
BmeSource bmeSource = BME_SOURCE_ESPNOW;
unsigned long bmeLastReceived = g_millis - 23000;
uint8_t bmeLastSenderMac[6] = {0x24, 0x6F, 0x28, 0xA1, 0x3C, 0x5E};

bool relayEnabled = true;
uint8_t relayMac[6] = {0x34, 0x85, 0x18, 0x07, 0xB2, 0x4C};
unsigned long relayLastHeartbeat = g_millis - 8000;
bool relayMacValid() { return true; }

String climateMac = "7c:c6:b6:72:48:07";
uint8_t climateSource = 1;
unsigned long climateTimeout = 300;
bool climateSave(uint8_t, const String &, unsigned long) { return true; }
void climateStatus(JsonDocument &doc) {
    doc["climateSource"] = climateSource; doc["climateMqtt"] = true;
    doc["climateSeen"] = true; doc["climateAge"] = 42; doc["climateFresh"] = true;
    doc["climateTemp"] = 14.6; doc["climateHumidity"] = 72; doc["climateBattery"] = 88; doc["climateRssi"] = -71;
}

int statOpenCount = 1, statCloseCount = 0;
unsigned long statOpenDurationMs = 63UL * 60000UL;

String logbook[LOG_SIZE];
int logIndex = 0;
void addLog(const String &t) { logbook[logIndex] = t; logIndex = (logIndex + 1) % LOG_SIZE; }

bool systemError() { return false; }
void updateSystemHealth() {}
bool mqttClientConnected() { return true; }
void mqttSafeDisconnect() {}
void mqttSetup() {}
bool telegramSendRaw(const String &) { return true; }
void saveCloseDelay() {} void saveDoor2CloseDelay() {} void saveDoor2Settings() {} void saveMqttSettings() {}
void saveNightAlarm() {} void saveTelegramSettings() {} void applyDoor2SettingsToRam() {}
bool applySettingsFromJson(const JsonDocument &, String &) { return true; }
bool simIsActive() { return false; }
long simGetOffsetSeconds() { return 0; }
bool simLuxIsActive() { return false; }
float simLuxGetValue() { return 0; }
void simSetOffset(int, int) {}
void startMotorOpen(unsigned long) {}

// --------------------------------------------------------------
void handleRoot(); void handleSettings(); void handleDoor2Settings(); void handleClimate();
void handleAdvanced(); void handleEspNow(); void handleRgb(); void handleFw(); void handleBlockade();
void handleSelftest(); void handleMqtt(); void handleTelegram(); void handleCalibration();
void handleLearnPage(); void handleLogbook(); void handleSimulation();

static void seedLog() {
    const char *e[] = {
        "13.06.2026 05:09 – Locklicht vor Öffnung gestartet (Prognose stabil) – 64.2 lx",
        "13.06.2026 05:25 – Öffnung gestartet (Schwellen-Erfüllung)",
        "13.06.2026 05:25 – Klappe geöffnet (Lichtautomatik) – 123.8 lx",
        "13.06.2026 05:25 – Locklicht nach Öffnung gestartet – 123.8 lx",
        "13.06.2026 05:35 – Locklicht nach Öffnung beendet",
        "13.06.2026 08:00 – Klappe2 Öffnung (Zeitautomatik)",
        "13.06.2026 18:05 – BME280 ESP-NOW Timeout",
        "13.06.2026 18:06 – ESP-NOW BME280 aktiv, MAC: 24:6F:28:A1:3C:5E",
        "13.06.2026 21:18 – Locklicht vor Schließen gestartet (Dämmerung) – 31.5 lx",
        "13.06.2026 21:31 – Lux-Schwelle erreicht – Schließverzögerung 10 min – 14.6 lx",
        "13.06.2026 21:41 – Schließvorgang gestartet (Schwellen-Erfüllung)",
        "13.06.2026 21:41 – Klappe geschlossen (Lichtautomatik) – 9.3 lx",
        "13.06.2026 21:41 – Nacht-Sperre aktiv (durch Abschluss Schließen)",
        "13.06.2026 21:51 – Locklicht nach Schließen beendet",
        "14.06.2026 00:00 – 📊 Tagesstatistik: 1× geöffnet, 1× geschlossen, offen 976 min",
        "14.06.2026 04:31 – Stalllicht AN (Auto-Aus in 30 min)",
        "14.06.2026 05:01 – Stalllicht ausgeschaltet",
        "14.06.2026 05:08 – Locklicht vor Öffnung gestartet (Prognose stabil) – 61.0 lx",
        "14.06.2026 05:24 – Öffnung gestartet (Schwellen-Erfüllung)",
        "14.06.2026 05:24 – Klappe geöffnet (Lichtautomatik) – 121.7 lx",
        "14.06.2026 05:24 – Locklicht nach Öffnung gestartet – 121.7 lx",
        "14.06.2026 05:34 – Locklicht nach Öffnung beendet",
    };
    for (auto s : e) addLog(s);
}

#include <fstream>
#include <functional>
int main(int argc, char **argv) {
    seedLog();
    std::string dir = argc > 1 ? argv[1] : "out";
    struct P { const char *name; std::function<void()> fn; } pages[] = {
        {"index", handleRoot}, {"settings", handleSettings}, {"door2-settings", handleDoor2Settings},
        {"climate", handleClimate}, {"advanced", handleAdvanced}, {"espnow", handleEspNow}, {"rgb", handleRgb},
        {"fw", handleFw}, {"blockade", handleBlockade}, {"systemtest", handleSelftest}, {"mqtt", handleMqtt},
        {"telegram", handleTelegram}, {"calibration", handleCalibration}, {"learn-page", handleLearnPage},
        {"log", handleLogbook}, {"simulation", handleSimulation},
    };
    for (auto &p : pages) {
        server.out = String(); server.args.clear();
        p.fn();
        std::ofstream f(dir + "/" + p.name + ".html"); f << server.out.s;
        printf("%-16s %6zu Bytes  (HTTP %d)\n", p.name, server.out.s.size(), server.code);
    }
}
