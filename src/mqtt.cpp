#include "mqtt.h"
#include "climate.h"
#include "storage.h"
#include "door.h"
#include "logic.h"
#include "motor.h"
#include "light.h"
#include "lux.h"
#include "system.h"
#include "logger.h"
#include <WiFi.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include "esp_task_wdt.h"


extern const char *FW_VERSION;

// ==================================================
// GLOBALE VARIABLEN
// ==================================================
WiFiClient   mqttWifi;
PubSubClient mqttClient(mqttWifi);

static unsigned long mqttLastConnectAttempt = 5000UL;  // 5s Boot-Verzögerung
static unsigned long mqttLastStatus         = 0;
static unsigned long mqttRetryInterval      = 30000UL;  // Start: 30s, steigt bis 5min
static bool          mqttWasConnected       = false;    // für Log-Spam-Vermeidung
static unsigned long mqttDisconnectAt       = 0;        // Zeitstempel des Disconnects (Logspam-Schutz)
static bool          mqttDisconnectLogged   = false;    // wurde der aktuelle Disconnect schon geloggt?
const  unsigned long MQTT_STATUS_INTERVAL_MS = 10000UL;

// Nur Aussetzer ab dieser Dauer ins Web-Log schreiben. Kurze Reconnects
// (typisch 30-180s, folgenlos) würden das Log sonst zumüllen. Wird erst beim
// Wiederverbinden RÜCKWIRKEND ausgewertet: war die Lücke kürzer, bleibt das
// Log still (kein "verloren" UND kein "verbunden").
const  unsigned long MQTT_LOG_MIN_DOWN_MS    = 120000UL;  // 2 min

// ---- Crash-Schutz ----
// WiFi-Disconnect kann den TCP-Socket unter PubSubClient wegziehen.
// Wenn PubSubClient dann .loop(), .connected() oder .disconnect() aufruft,
// crasht lwIP (use-after-free auf dem PCB). Lösung: Flag das sofort gesetzt
// wird wenn WiFi verloren geht. Danach wird KEINE PubSubClient-Funktion
// mehr aufgerufen bis WiFi stabil zurück ist und wir .stop()+.connect() machen.
static volatile bool mqttSocketSafe = false;

// ---- Publish-on-Change ----
// Merkt sich die zuletzt gesendeten Zustände. Ändert sich einer (egal ob durch
// MQTT, Taster oder Automatik), wird SOFORT gesendet statt erst beim nächsten
// 10-Sekunden-Takt. -1 = "noch nie gesendet" -> erzwingt ersten Publish.
static int8_t        lastDoorOpen      = -1;
static int8_t        lastDoor2Open     = -1;
static int8_t        lastMoving        = -1;
static int8_t        lastMoving2       = -1;
static int8_t        lastLightActive   = -1;
static int8_t        lastStallLight    = -1;
static int8_t        lastSensorOk      = -1;
static unsigned long lastChangePublish = 0;
// Änderungen innerhalb dieses Fensters werden gebündelt (verhindert Mehrfach-
// Sendungen wenn mehrere Zustände quasi gleichzeitig kippen).
const  unsigned long MQTT_CHANGE_THROTTLE_MS = 150UL;

// ==================================================
// HELPER
// ==================================================
static inline String t(const char *sub) { return String(mqttSettings.base) + "/" + sub; }
static inline void   mqttPublish(const String &topic, const String &payload, bool retained = false)
{
    if (!mqttSocketSafe) return;  // Crash-Schutz: kein Zugriff auf toten Socket
    mqttClient.publish(topic.c_str(), payload.c_str(), retained);
}

bool mqttClientConnected() { return mqttSocketSafe && mqttClient.connected(); }

void mqttSafeDisconnect()
{
    mqttSocketSafe   = false;
    mqttWasConnected = false;
    mqttWifi.stop();     // Nur fd schließen, kein Senden auf totem Socket
}

// ==================================================
// PUBLISH
// ==================================================
void mqttPublishAvailability(const char *state)
{
    if (!mqttSocketSafe) return;
    mqttPublish(t("tele/availability"), state, true);
}

void mqttPublishRaw(const String &topic, const String &payload)
{
    if (!mqttSocketSafe || !mqttClient.connected()) return;
    String fullTopic = String(mqttSettings.base) + "/" + topic;
    mqttClient.publish(fullTopic.c_str(), payload.c_str(), false);
}

void mqttPublishSettings(bool retained)
{
    JsonDocument doc;
    doc["openMode"]             = openMode;
    doc["closeMode"]            = closeMode;
    doc["openTime"]             = openTime;
    doc["closeTime"]            = closeTime;
    doc["openLightThreshold"]   = openLightThreshold;
    doc["closeLightThreshold"]  = closeLightThreshold;
    doc["lampPreOpen"]          = lampPreOpen;
    doc["lampPostOpen"]         = lampPostOpen;
    doc["lampPreClose"]         = lampPreClose;
    doc["lampPostClose"]        = lampPostClose;
    String out; serializeJson(doc, out);
    mqttPublish(t("tele/settings"), out, retained);
}

void mqttPublishStatus()
{
    DateTime nowDT = nowRTC();
    JsonDocument doc;
    bool timeValid    = rtcOk || (nowDT.year() > 2000);
    doc["time"]       = timeValid ? nowDT.timestamp(DateTime::TIMESTAMP_TIME) : "--:--:--";
    doc["date"]       = timeValid ? (String(nowDT.day()) + "." + String(nowDT.month()) + "." + String(nowDT.year())) : "-";

    doc["door"]       = doorOpen;                        // bool: true = offen
    doc["moving"]     = (motorState != MOTOR_STOPPED);   // bool

    // Türposition in % berechnen
    int doorPct = 0;
    if (doorOpen && motorState == MOTOR_STOPPED) {
        doorPct = 100;
    } else if (!doorOpen && motorState == MOTOR_STOPPED) {
        doorPct = 0;
    } else if (motorState == MOTOR_OPENING && openPosition > 0) {
        unsigned long elapsed = millis() - motorStartedAt;
        doorPct = (int)constrain((long)elapsed * 100 / openPosition, 0, 99);
    } else if (motorState == MOTOR_CLOSING && closePosition > 0) {
        unsigned long elapsed = millis() - motorStartedAt;
        doorPct = (int)constrain(100 - (long)elapsed * 100 / closePosition, 1, 100);
    }
    doc["door_pct"]   = doorPct;

    if (isfinite(lux)) doc["light"] = lux;               // echter Float statt String
    else               doc["light"] = nullptr;           // -> JSON null statt "n/a"
    doc["sensorOk"]   = (hasVEML && !vemlHardError);     // bool statt "VEML7700 OK"/"…Fehler"
    doc["lightState"] = lightActive;                     // bool: Locklicht
    doc["stallLight"] = stallLightActive;                // bool: Stalllicht
    doc["fw"]         = FW_VERSION;
    doc["statOpen"]   = statOpenCount;
    doc["statClose"]  = statCloseCount;
    doc["statMinOpen"]= (int)(statOpenDurationMs / 60000UL);
    // Klappe 2
    doc["door2"]      = door2Open;                        // bool
    doc["moving2"]    = (motor2State != MOTOR_STOPPED);   // bool
    String out; serializeJson(doc, out);
    mqttPublish(t("tele/status"), out);
}

// Einzelne, retained Zustands-Topics für Symcon (ohne eigenes Auswerte-Skript).
// Jedes Topic lässt sich im Standard-MQTT-Modul direkt an eine Variable binden.
// Durch das Retain-Flag hat Symcon nach einem Neustart sofort den letzten Stand.
void mqttPublishStates()
{
    if (!mqttSocketSafe) return;
    mqttPublish(t("stat/door"),       doorOpen                       ? "true" : "false", true);
    mqttPublish(t("stat/door2"),      door2Open                      ? "true" : "false", true);
    mqttPublish(t("stat/moving"),     (motorState  != MOTOR_STOPPED) ? "true" : "false", true);
    mqttPublish(t("stat/moving2"),    (motor2State != MOTOR_STOPPED) ? "true" : "false", true);
    mqttPublish(t("stat/light"),      lightActive                    ? "true" : "false", true);
    mqttPublish(t("stat/stalllight"), stallLightActive               ? "true" : "false", true);
    mqttPublish(t("stat/sensorOk"),   (hasVEML && !vemlHardError)    ? "true" : "false", true);
    if (isfinite(lux)) mqttPublish(t("stat/lux"), String(lux, 1), true);
}

// Prüft bei jedem Loop-Durchlauf, ob sich ein Zustand geändert hat. Wenn ja,
// wird SOFORT gesendet (statt erst beim 10-Sekunden-Takt). So kommt eine
// Taster-/App-/Automatik-Änderung nahezu verzögerungsfrei bei Symcon an.
static void mqttPublishIfChanged()
{
    if (!mqttSocketSafe) return;

    bool dOpen  = doorOpen;
    bool d2Open = door2Open;
    bool mv     = (motorState  != MOTOR_STOPPED);
    bool mv2    = (motor2State != MOTOR_STOPPED);
    bool lgt    = lightActive;
    bool stl    = stallLightActive;
    bool sok    = (hasVEML && !vemlHardError);

    bool changed =
        (int8_t)dOpen  != lastDoorOpen    ||
        (int8_t)d2Open != lastDoor2Open   ||
        (int8_t)mv     != lastMoving      ||
        (int8_t)mv2    != lastMoving2     ||
        (int8_t)lgt    != lastLightActive ||
        (int8_t)stl    != lastStallLight  ||
        (int8_t)sok    != lastSensorOk;

    if (!changed) return;

    // Kurzer Throttle: mehrere fast gleichzeitige Änderungen in einem Publish
    // bündeln. Bleibt "changed", wird im nächsten Loop erneut geprüft.
    unsigned long nowMs = millis();
    if (nowMs - lastChangePublish < MQTT_CHANGE_THROTTLE_MS) return;
    lastChangePublish = nowMs;

    lastDoorOpen    = dOpen;
    lastDoor2Open   = d2Open;
    lastMoving      = mv;
    lastMoving2     = mv2;
    lastLightActive = lgt;
    lastStallLight  = stl;
    lastSensorOk    = sok;

    mqttPublishStatus();
    mqttPublishStates();
    mqttLastStatus = millis();   // 10s-Heartbeat zurücksetzen (kein Doppel-Publish)
}

void mqttPublishLog(const String &line)
{
    mqttPublish(t("tele/log"), line);
}

// ==================================================
// SETTINGS APPLY
// ==================================================
bool applySettingsFromJson(const JsonDocument &doc, String &err)
{
    Settings s = settings;
    if (!doc["openMode"].isNull())          { strncpy(s.openMode,  doc["openMode"],  5);  s.openMode[5]  = '\0'; }
    if (!doc["closeMode"].isNull())         { strncpy(s.closeMode, doc["closeMode"], 5);  s.closeMode[5] = '\0'; }
    if (!doc["openTime"].isNull())          { strncpy(s.openTime,  doc["openTime"],  5);  s.openTime[5]  = '\0'; }
    if (!doc["closeTime"].isNull())         { strncpy(s.closeTime, doc["closeTime"], 5);  s.closeTime[5] = '\0'; }
    if (!doc["openLightThreshold"].isNull())  s.openLightThreshold  = doc["openLightThreshold"].as<int>();
    if (!doc["closeLightThreshold"].isNull()) s.closeLightThreshold = doc["closeLightThreshold"].as<int>();
    if (!doc["lampPreOpen"].isNull())   s.lampPreOpen   = doc["lampPreOpen"].as<int>();
    if (!doc["lampPostOpen"].isNull())  s.lampPostOpen  = doc["lampPostOpen"].as<int>();
    if (!doc["lampPreClose"].isNull())  s.lampPreClose  = doc["lampPreClose"].as<int>();
    if (!doc["lampPostClose"].isNull()) s.lampPostClose = doc["lampPostClose"].as<int>();

    if (strcmp(s.openMode, "light") == 0 && strcmp(s.closeMode, "light") == 0)
    {
        if (s.openLightThreshold <= s.closeLightThreshold)
        {
            err = "Fehler: Öffnen-Lux muss größer sein als Schließen-Lux!";
            return false;
        }
    }
    settings = s;
    saveSettings();
    applySettingsToRam();
    return true;
}

// ==================================================
// CALLBACK
// ==================================================
void mqttCallback(char *topic, byte *payload, unsigned int length)
{
    if (strncmp(topic, "symcon/shellyblu/", sizeof("symcon/shellyblu/")-1)==0) { climateReceive(topic,payload,length); return; }
    String top = String(topic);
    String pay; pay.reserve(length + 1);
    for (unsigned int i = 0; i < length; i++) pay += (char)payload[i];
    String cmd = pay; cmd.trim(); cmd.toUpperCase();

    // DOOR
    if (top == t("cmnd/door"))
    {
        if (otaInProgress || ioSafeState) { addLog("MQTT: Motor gesperrt"); return; }
        if (cmd == "OPEN" && !doorOpen && motorState == MOTOR_STOPPED)
        {
            doorPhase = PHASE_OPENING; motorReason = "manuell/MQTT";
            startMotorOpen(openPosition); actionLock = true;
            preLightCloseDone = false; preLightOpenDone = false;
            manualOverrideUntil = millis() + 900000UL;  // 15 Minuten
            lightBelowSince = 0;
            nightLock = false;
            addLog("Öffnung gestartet (MQTT) – Automatik pausiert 15 min");
        }
        else if (cmd == "CLOSE" && doorOpen && motorState == MOTOR_STOPPED)
        {
            doorPhase = PHASE_CLOSING; motorReason = "manuell/MQTT";
            startMotorClose(closePosition); actionLock = true;
            preLightOpenDone = false;
            manualOverrideUntil = millis() + 300000UL;
            addLog("Schließvorgang gestartet (MQTT)");
        }
        else if (cmd == "STOP" && motorState != MOTOR_STOPPED)
        {
            motorStop(); motorState = MOTOR_STOPPED;
            motorReason = "Stop/MQTT";
            doorPhase   = doorOpen ? PHASE_OPEN : PHASE_IDLE;
            addLog("Motor gestoppt (MQTT)");
        }
        else if (cmd == "TOGGLE")
        {
            if (motorState != MOTOR_STOPPED)
            {
                motorStop(); motorState = MOTOR_STOPPED;
                doorPhase = doorOpen ? PHASE_OPEN : PHASE_IDLE;
                addLog("Motor gestoppt (MQTT/Toggle)");
            }
            else if (doorOpen)
            {
                doorPhase = PHASE_CLOSING; motorReason = "manuell/MQTT";
                startMotorClose(closePosition); actionLock = true;
                manualOverrideUntil = millis() + 300000UL;
                addLog("Schließvorgang gestartet (MQTT/Toggle)");
            }
            else
            {
                doorPhase = PHASE_OPENING; motorReason = "manuell/MQTT";
                startMotorOpen(openPosition); actionLock = true;
                preLightCloseDone = false; preLightOpenDone = false;
                manualOverrideUntil = millis() + 300000UL;
                addLog("Öffnung gestartet (MQTT/Toggle)");
            }
        }
        mqttPublishStatus(); mqttPublishStates(); return;
    }

    // DOOR2
    if (top == t("cmnd/door2"))
    {
        if (otaInProgress || ioSafeState) { addLog("MQTT: Motor2 gesperrt"); return; }
        if (cmd == "OPEN" && !door2Open && !isAnyMotorRunning())
        {
            door2Phase = PHASE_OPENING; motor2Reason = "manuell/MQTT";
            startMotor2Open(door2OpenPosition); actionLock2 = true;
            addLog("Klappe2 Öffnung (MQTT)");
        }
        else if (cmd == "CLOSE" && door2Open && !isAnyMotorRunning())
        {
            door2Phase = PHASE_CLOSING; motor2Reason = "manuell/MQTT";
            startMotor2Close(door2ClosePosition); actionLock2 = true;
            addLog("Klappe2 Schließvorgang (MQTT)");
        }
        else if (cmd == "STOP" && motor2State != MOTOR_STOPPED)
        {
            motor2Stop(); motor2State = MOTOR_STOPPED;
            motor2Reason = "Stop/MQTT";
            door2Phase   = door2Open ? PHASE_OPEN : PHASE_IDLE;
            addLog("Klappe2 Motor gestoppt (MQTT)");
        }
        else if (cmd == "TOGGLE")
        {
            if (motor2State != MOTOR_STOPPED)
            {
                motor2Stop(); motor2State = MOTOR_STOPPED;
                door2Phase = door2Open ? PHASE_OPEN : PHASE_IDLE;
                addLog("Klappe2 Motor gestoppt (MQTT/Toggle)");
            }
            else if (!isAnyMotorRunning())
            {
                if (door2Open)
                {
                    door2Phase = PHASE_CLOSING; motor2Reason = "manuell/MQTT";
                    startMotor2Close(door2ClosePosition); actionLock2 = true;
                    addLog("Klappe2 Schließvorgang (MQTT/Toggle)");
                }
                else
                {
                    door2Phase = PHASE_OPENING; motor2Reason = "manuell/MQTT";
                    startMotor2Open(door2OpenPosition); actionLock2 = true;
                    addLog("Klappe2 Öffnung (MQTT/Toggle)");
                }
            }
        }
        mqttPublishStatus(); mqttPublishStates(); return;
    }

    // LIGHT
    if (top == t("cmnd/light"))
    {
        if (cmd == "ON")     { manualLightActive = true;  lightOn();  lightActive = true;  addLog("Locklicht AN (MQTT)"); }
        if (cmd == "OFF")    { manualLightActive = false; lightOff(); lightActive = false; addLog("Locklicht AUS (MQTT)"); }
        if (cmd == "TOGGLE")
        {
            if (manualLightActive) { manualLightActive = false; lightOff(); lightActive = false; addLog("Locklicht AUS (MQTT/Toggle)"); }
            else                   { manualLightActive = true;  lightOn();  lightActive = true;  addLog("Locklicht AN (MQTT/Toggle)"); }
        }
        mqttPublishStatus(); mqttPublishStates(); return;
    }

    // STALLLIGHT
    if (top == t("cmnd/stalllight"))
    {
        if (cmd == "ON") stallLightOn();
        else if (cmd == "OFF") stallLightOff();
        else if (cmd == "TOGGLE") { if (stallLightActive) stallLightOff(); else stallLightOn(); }
        mqttPublishStatus(); mqttPublishStates(); return;
    }

    // SETTINGS
    if (top == t("cmnd/settings"))
    {
        JsonDocument d;
        if (deserializeJson(d, pay)) { addLog("MQTT Settings JSON Fehler"); return; }
        String err;
        if (applySettingsFromJson(d, err)) { addLog("MQTT Settings übernommen"); mqttPublishSettings(true); mqttPublishStatus(); }
        else addLog("MQTT Settings FEHLER: " + err);
        return;
    }

    // GET
    if (top == t("cmnd/get"))
    {
        if (cmd == "STATUS")    { mqttPublishStatus(); mqttPublishStates(); }
        else if (cmd == "SETTINGS") mqttPublishSettings(true);
        else if (cmd == "LOG")
        {
            for (int i = 0; i < LOG_SIZE; i++)
            {
                int idx = (logIndex + i) % LOG_SIZE;
                if (logbook[idx].length() > 0) mqttPublishLog(logbook[idx]);
                if (i % 10 == 0) { yield(); esp_task_wdt_reset(); }
            }
        }
        return;
    }

    // REBOOT
    if (top == t("cmnd/reboot") && cmd == "NOW")
    {
        addLog("MQTT: Reboot…");
        mqttPublishAvailability("offline");
        lastRestartSource = RESTART_MQTT_CMD;
        delay(100);
        ESP.restart();
    }
}

// ==================================================
// SETUP + LOOP
// ==================================================
static String climateSubscribed;
static bool climateWildcard = false;
static void mqttSyncClimate(){
    if(!mqttSocketSafe)return;
    String wanted=climateSource==1?climateTopic():String();
    if(climateSubscribed!=wanted){
        if(!climateSubscribed.isEmpty()){if(!mqttClient.unsubscribe(climateSubscribed.c_str()))return;climateSubscribed="";}
        if(!wanted.isEmpty()&&mqttClient.subscribe(wanted.c_str()))climateSubscribed=wanted;
    }
    bool scan=climateScanning();
    if(scan!=climateWildcard){bool ok=scan?mqttClient.subscribe("symcon/shellyblu/#"):mqttClient.unsubscribe("symcon/shellyblu/#");if(ok)climateWildcard=scan;}
}
void mqttSubscribeAll() { mqttClient.subscribe(t("cmnd/#").c_str()); climateSubscribed="";climateWildcard=false;mqttSyncClimate(); }

void mqttSetup()
{
    mqttClient.setServer(mqttSettings.host, mqttSettings.port);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setBufferSize(1024);
    mqttClient.setKeepAlive(30);     // 30s – sendet alle 30s einen Ping. Hält NAT-Tabelle und Broker-Idle-Timer frisch
    mqttClient.setSocketTimeout(3);  // 3s – Kompromiss zwischen Blockade und Zuverlässigkeit

    // WiFi-Event-Handler: wird SOFORT aufgerufen wenn WiFi wegfällt,
    // BEVOR der nächste Loop-Durchlauf PubSubClient anfassen kann.
    WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
        mqttSocketSafe = false;  // Ab jetzt KEINE PubSubClient-Aufrufe mehr!
    }, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
}

static void mqttEnsureConnected()
{
    // Nicht verbinden wenn deaktiviert oder kein gültiger Host
    if (!mqttSettings.enabled) return;
    if (strlen(mqttSettings.host) < 4) return;

    // WiFi muss stabil stehen bevor wir irgendwas machen
    if (!WiFi.isConnected()) return;

    // Wenn Socket safe ist: normaler Connected-Check erlaubt
    if (mqttSocketSafe && mqttClient.connected()) {
        if (!mqttWasConnected) {
            // Nur loggen wenn der Aussetzer lang genug war (kurze sind folgenlos
            // und würden das Log zumüllen).
            if (mqttDisconnectAt > 0 && (millis() - mqttDisconnectAt) >= MQTT_LOG_MIN_DOWN_MS) {
                unsigned long downSec = (millis() - mqttDisconnectAt) / 1000;
                addLog("MQTT war " + String(downSec) + "s weg");
            }
            mqttWasConnected = true;
            mqttDisconnectAt = 0;
            mqttDisconnectLogged = false;
            mqttRetryInterval = 30000UL;
        }
        return;
    }

    // Gerade verloren? Zeitstempel merken (nicht direkt loggen)
    if (mqttWasConnected) {
        mqttWasConnected = false;
        mqttDisconnectAt = millis();
    }

    // Hinweis: Der Verlust wird NICHT mehr sofort geloggt. Erst beim
    // Wiederverbinden wird rückwirkend entschieden, ob der Aussetzer lang
    // genug war (>= MQTT_LOG_MIN_DOWN_MS) um eine Zeile wert zu sein.
    if (mqttSocketSafe && mqttClient.connected()) mqttDisconnectLogged = false;

    // WiFi-Signal zu schwach? Nicht versuchen
    int rssi = WiFi.RSSI();
    if (rssi < -85 && rssi != 0) return;

    unsigned long nowMs = millis();
    if (nowMs - mqttLastConnectAttempt < mqttRetryInterval) return;
    mqttLastConnectAttempt = nowMs;

    // ===== SICHERER RECONNECT =====
    // 1. WiFiClient sauber schließen (fd close, kein Senden auf totem Socket)
    mqttWifi.stop();
    delay(10);  // lwIP Socket-Cleanup Zeit geben

    // 2. Prüfen ob WiFi noch da ist (könnte während stop() verloren gegangen sein)
    if (!WiFi.isConnected()) return;

    wdogFeed();

    // 3. Frischer Connect-Versuch
    String willTopic = t("tele/availability");
    bool ok = (strlen(mqttSettings.user) > 0)
        ? mqttClient.connect(mqttSettings.clientId, mqttSettings.user, mqttSettings.pass, willTopic.c_str(), 0, true, "offline")
        : mqttClient.connect(mqttSettings.clientId, willTopic.c_str(), 0, true, "offline");

    wdogFeed();

    if (ok)
    {
        mqttSocketSafe   = true;   // Socket ist jetzt gültig → PubSubClient-Zugriff erlaubt
        mqttWasConnected = true;
        mqttRetryInterval = 30000UL;
        // Nur loggen wenn der Aussetzer lang genug war (kurze sind folgenlos).
        if (mqttDisconnectAt > 0 && (millis() - mqttDisconnectAt) >= MQTT_LOG_MIN_DOWN_MS) {
            unsigned long downSec = (millis() - mqttDisconnectAt) / 1000;
            addLog("MQTT war " + String(downSec) + "s weg");
        }
        mqttDisconnectAt     = 0;
        mqttDisconnectLogged = false;
        mqttPublishAvailability("online");
        mqttSubscribeAll();
        mqttPublishSettings(true);
        mqttPublishStatus();
        mqttPublishStates();   // retained Zustands-Topics direkt nach Connect frisch setzen
    }
    else
    {
        mqttSocketSafe = false;    // Socket ungültig → kein Zugriff
        mqttWifi.stop();           // Aufräumen
        // Exponentielles Backoff: 30s → 60s → 120s → 300s (max 5 min)
        mqttRetryInterval = min(mqttRetryInterval * 2, 300000UL);
        Serial.printf("[MQTT] Verbindung fehlgeschlagen – nächster Versuch in %lus\n",
                      mqttRetryInterval / 1000);
    }
}

void mqttLoop()
{
    if (!mqttSettings.enabled)              return;
    if (strlen(mqttSettings.host) < 4)      return;

    // WiFi weg oder Socket ungültig? 
    // NICHT mqttClient.disconnect() aufrufen – das sendet auf dem toten Socket → Crash!
    // Nur Flag setzen und warten bis WiFi zurück ist.
    if (!WiFi.isConnected()) {
        if (mqttSocketSafe) {
            mqttSocketSafe = false;
            // mqttWifi.stop() hier NICHT aufrufen – Socket könnte schon vom
            // WiFi-Stack freigegeben sein. Wird in mqttEnsureConnected()
            // sicher aufgeräumt bevor der nächste connect() kommt.
        }
        if (mqttWasConnected) {
            mqttWasConnected = false;
            // Nur Zeitstempel merken – ob es ein Log wert ist, entscheidet sich
            // rückwirkend beim Wiederverbinden (>= MQTT_LOG_MIN_DOWN_MS).
            if (mqttDisconnectAt == 0) mqttDisconnectAt = millis();
        }
        return;
    }

    // Socket nicht sicher? Reconnect-Logik kümmert sich darum
    if (!mqttSocketSafe) {
        mqttEnsureConnected();
        return;
    }

    mqttEnsureConnected();
    if (!mqttSocketSafe || !mqttClient.connected()) return;
    mqttSyncClimate();
    mqttClient.loop();

    // Sofort senden, sobald sich ein Zustand geändert hat (Taster/App/Automatik).
    mqttPublishIfChanged();

    unsigned long nowMs = millis();
    if (nowMs - mqttLastStatus >= MQTT_STATUS_INTERVAL_MS)
    {
        mqttLastStatus = nowMs;
        mqttPublishStatus();
        mqttPublishStates();   // 10s-Heartbeat: hält retained Topics + Lux/Position frisch
    }
}