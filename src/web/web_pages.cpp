#include "web.h"
#include "../storage.h"
#include "../motor.h"
#include "../door.h"
#include "../light.h"
#include "../lux.h"
#include "../system.h"
#include "../logger.h"
#include <RTClib.h>
#include "../mqtt.h"
#include "../telegram.h"
#include "../pins.h"
#include "../bme.h"
#include "../relay.h"
#include <WiFi.h>
#include <Arduino.h>
#include <ArduinoJson.h>

extern const char *FW_VERSION;

// ==================================================
// ERWEITERT
// ==================================================
void handleAdvanced()
{
    sendHTMLStart(200);
    sendHTMLChunk(renderThemeHead("Erweitert"));

    String body = R"rawliteral(
<div class="header"><h3>Einrichten</h3></div>
<div class="card">
  <div class="fp-system"><span class="fp-system-icon"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="5" width="14" height="14" rx="2"/><path d="M9 9h6v6H9zM9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3"/></svg></span><div><div class="fp-system-title">CoopTronic · ESP32-S3</div><div class="fp-version">Firmware %FW_VERSION%</div></div></div>
  <div class="fp-metrics"><div><span>WLAN-Signal</span><strong>%RSSI% dBm</strong></div><div><span>Freier Speicher</span><strong>%FREE_HEAP% KB</strong></div></div>
</div>
<div class="fp-menu-grid">
<section><h4 class="fp-menu-title">Stall &amp; Automatik</h4><div class="card fp-menu">
<a class="fp-menu-row" href="/door2-settings"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M4 21h16M6 21V4h10v17M12 12h.01"/></svg><span class="fp-menu-copy"><strong>Zweite Türe</strong><small>Zeitplan, Kalibrierung und Motorschutz</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/rgb"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"/></svg><span class="fp-menu-copy"><strong>Beleuchtung</strong><small>Farbe, Helligkeit und Dauer</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/climate"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M9 14.8V5a3 3 0 0 1 6 0v9.8a5 5 0 1 1-6 0ZM12 9v8"/></svg><span class="fp-menu-copy"><strong>Stallklima</strong><small>Shelly / BME280</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
</div></section><section><h4 class="fp-menu-title">Verbindungen</h4><div class="card fp-menu">
<a class="fp-menu-row" href="/mqtt"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><rect x="9" y="3" width="6" height="5" rx="1"/><rect x="2" y="16" width="6" height="5" rx="1"/><rect x="16" y="16" width="6" height="5" rx="1"/><path d="M12 8v4M5 16v-4h14v4"/></svg><span class="fp-menu-copy"><strong>MQTT</strong><small>Broker und Verbindung</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/espnow"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="2"/><path d="M8 8a6 6 0 0 0 0 8m8-8a6 6 0 0 1 0 8M5 5a10 10 0 0 0 0 14M19 5a10 10 0 0 1 0 14"/></svg><span class="fp-menu-copy"><strong>ESP-NOW</strong><small>Externe Geräte</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/telegram"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="m3 10 18-7-7 18-3-8-8-3Zm8 3L21 3"/></svg><span class="fp-menu-copy"><strong>Telegram</strong><small>Alarme und Nachrichten</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
</div></section><section><h4 class="fp-menu-title">Wartung &amp; Diagnose</h4><div class="card fp-menu">
<a class="fp-menu-row" href="/calibration"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M5 3v18M12 3v18M19 3v18M2 8h6m1 8h6m1-6h6"/></svg><span class="fp-menu-copy"><strong>Kalibrierung</strong><small>Endpositionen der Hauptklappe</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/blockade"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="m12 3 8 3v6c0 5-8 9-8 9s-8-4-8-9V6l8-3Z"/><path d="m9 12 2 2 4-4"/></svg><span class="fp-menu-copy"><strong>Blockadeerkennung</strong><small>Motorschutz und Messwerte</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/systemtest"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M2 12h5l3-7 4 14 3-7h5"/></svg><span class="fp-menu-copy"><strong>Systemtest</strong><small>Sensoren und Netzwerk</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/simulation"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg><span class="fp-menu-copy"><strong>Simulation</strong><small>Zeit und Helligkeit</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/fw"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3v12m-4-4 4 4 4-4M4 16v5h16v-5"/></svg><span class="fp-menu-copy"><strong>Firmware</strong><small>Version und Update</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
<a class="fp-menu-row" href="/log"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="3" width="14" height="18" rx="2"/><path d="M9 8h6m-6 4h6m-6 4h6"/></svg><span class="fp-menu-copy"><strong>Logbuch</strong><small>Ereignisse ansehen</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></a>
</div></section><section><h4 class="fp-menu-title">Allgemein</h4><div class="card fp-menu">
<button type="button" class="fp-menu-row" onclick="toggleTheme()"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3a9 9 0 1 0 0 18h2a2 2 0 0 0 0-4 2 2 0 0 1 0-4h4a3 3 0 0 0 3-3c0-4-4-7-9-7Z"/><path d="M7 9h.01M11 6h.01M16 7h.01M6 14h.01"/></svg><span class="fp-menu-copy"><strong>Erscheinungsbild</strong><small>Hell / Dunkel umschalten</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></button>
<button type="button" class="fp-menu-row fp-danger" onclick="rebootESP()"><svg class="fp-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M3 11a9 9 0 1 1 2 7M3 4v7h7"/></svg><span class="fp-menu-copy"><strong>Neustart</strong><small>ESP32 neu starten</small></span><svg class="fp-icon fp-chevron" viewBox="0 0 24 24" aria-hidden="true"><path d="m9 6 6 6-6 6"/></svg></button>
</div></section>
</div>
<script>
function rebootESP(){ if(!confirm("ESP wirklich neu starten?")) return; fetch("/reset",{method:"POST"}); setTimeout(()=>location.href="/",4000); }
function toggleTheme(){ fetch("/set-theme",{method:"POST",body:new URLSearchParams({theme:document.documentElement.getAttribute("data-theme")==="dark"?"light":"dark"})}).then(()=>location.reload()); }
</script>
)rawliteral";
    body.replace("%FW_VERSION%", FW_VERSION);
    body.replace("%RSSI%",       String(WiFi.RSSI()));
    body.replace("%FREE_HEAP%",  String(ESP.getFreeHeap() / 1024));
    sendHTMLChunk(body);

    sendHTMLChunk(renderFooter());
    sendHTMLEnd();
}

// ==================================================
// ESP-NOW GERÄTE
// ==================================================
void handleEspNow()
{
    String html = renderThemeHead("ESP-NOW Geräte");

    // Letztes Signal BME formatieren
    String bmeLastSeen = "–";
    String bmeMacStr   = "–";
    if (bmeLastReceived > 0) {
        unsigned long ago = (millis() - bmeLastReceived) / 1000;
        if      (ago < 60)   bmeLastSeen = "vor " + String(ago) + " s";
        else if (ago < 3600) bmeLastSeen = "vor " + String(ago/60) + " min";
        else                 bmeLastSeen = "vor " + String(ago/3600) + " h";
        char mac[18];
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
            bmeLastSenderMac[0], bmeLastSenderMac[1], bmeLastSenderMac[2],
            bmeLastSenderMac[3], bmeLastSenderMac[4], bmeLastSenderMac[5]);
        bmeMacStr = String(mac);
    }

    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>ESP-NOW</h3></div>
<div class="container">

  <!-- Eigene MAC -->
  <div class="card">
    <div class="card-title">Diese Klappe (Empfänger)</div>
    <div class="status-row">
      <span class="label">MAC-Adresse</span>
      <code id="ownMac" style="font-size:14px;letter-spacing:1px;">…</code>
    </div>
    <div style="color:var(--muted);font-size:12px;margin-top:4px;">
      Diese MAC in jeden Sender-Sketch als <code>RECEIVER_MAC</code> eintragen.
    </div>
  </div>

  <!-- Geräteübersicht -->
  <div class="card">
    <div class="card-title">Verbundene Geräte</div>
    <div class="device-row %BME_STATUS_CLASS%">
      <div class="device-icon">🌡</div>
      <div class="device-info">
        <div class="device-name">BME280 Außensensor</div>
        <div class="device-meta"><span id="bmeLastSeen">%BME_LAST_SEEN%</span> · <span id="bmeSenderMac">%BME_SENDER_MAC%</span></div>
      </div>
      <div id="bmeBadge" class="device-badge %BME_BADGE_CLASS%">%BME_BADGE_TEXT%</div>
    </div>
    <div class="device-row">
      <div class="device-icon">🔌</div>
      <div class="device-info">
        <div class="device-name">Relais ESP32</div>
        <div class="device-meta"><span id="relayLastSeen">%RELAY_LAST_SEEN%</span> · <span id="relayMacMeta">%RELAY_MAC_META%</span></div>
      </div>
      <div id="relayBadge" class="device-badge %RELAY_BADGE_CLASS%">%RELAY_BADGE_TEXT%</div>
    </div>
    <!-- Weitere Geräte hier ergänzen -->
  </div>

  <!-- BME280 Einstellungen -->
  <div class="card">
    <div class="card-title">BME280 Außensensor</div>
    <div class="row-toggle">
      <div>
        <div style="font-size:15px;">ESP-NOW Empfang</div>
        <div style="color:var(--muted);font-size:12px;margin-top:2px;">Aus = I²C direkt · Ein = ESP-NOW</div>
      </div>
      <label class="toggle">
        <input type="checkbox" id="bmeEspNow" %BME_ESPNOW_CHECKED% onchange="saveBmeSource()">
        <span class="slider"></span>
      </label>
    </div>
    <div id="bmeInfo" style="display:%BME_INFO_DISPLAY%;margin-top:14px;background:var(--bg);border-radius:12px;padding:14px;font-size:13px;line-height:1.8;">
      <strong>Einrichtung Sender-ESP32:</strong><br>
      1. Sender-Sketch öffnen (<code>bme280_sender/</code>)<br>
      2. WLAN-Zugangsdaten eintragen<br>
      3. Flashen – keine MAC nötig, Klappe erkennt Sender automatisch
    </div>
  </div>

  <!-- Relais ESP -->
  <div class="card">
    <div class="card-title">Relais ESP32</div>
    <div class="row-toggle">
      <div>
        <div style="font-size:15px;">Relais aktivieren</div>
        <div style="color:var(--muted);font-size:12px;margin-top:2px;">Schaltet bei Automatik-Öffnung AN / Schließung AUS</div>
      </div>
      <label class="toggle">
        <input type="checkbox" id="relayEnabled" %RELAY_ENABLED_CHECKED% onchange="saveRelay()">
        <span class="slider"></span>
      </label>
    </div>
    <div id="relayConfig" style="display:%RELAY_CONFIG_DISPLAY%;margin-top:14px;">
      <div style="margin-bottom:8px;font-size:13px;color:var(--muted);">MAC-Adresse des Relais-ESP32:</div>
      <input type="text" id="relayMac" value="%RELAY_MAC_VALUE%"
        placeholder="AA:BB:CC:DD:EE:FF"
        style="width:100%;padding:10px;border-radius:10px;border:1px solid var(--border);background:var(--bg);color:var(--text);font-size:14px;font-family:monospace;letter-spacing:1px;box-sizing:border-box;">
      <button onclick="saveRelay()" style="margin-top:10px;width:100%;padding:10px;background:var(--green);color:#fff;border:none;border-radius:10px;font-size:14px;cursor:pointer;">Speichern</button>
      <div id="relaySaveMsg" style="display:none;color:var(--green);font-size:13px;margin-top:8px;text-align:center;">✅ Gespeichert</div>
      <div style="margin-top:14px;background:var(--bg2,var(--bg));border-radius:10px;padding:12px;font-size:12px;line-height:1.8;color:var(--muted);">
        <strong>Einrichtung:</strong><br>
        1. Relais-Sketch flashen (aus <code>relay_sender/</code>)<br>
        2. Im seriellen Monitor angezeigte MAC hier eintragen<br>
        3. Speichern – Relais schaltet bei nächster Automatik
      </div>
    </div>
  </div>

</div>
<style>
.status-row{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px;font-size:15px;}
.label{color:var(--muted);}
.device-row{display:flex;align-items:center;gap:12px;padding:10px 0;border-bottom:1px solid var(--border);}
.device-row:last-child{border-bottom:none;}
.device-icon{font-size:24px;width:36px;text-align:center;}
.device-info{flex:1;}
.device-name{font-size:15px;font-weight:600;}
.device-meta{font-size:12px;color:var(--muted);margin-top:2px;}
.device-badge{padding:4px 12px;border-radius:999px;font-size:12px;font-weight:600;white-space:nowrap;}
.badge-ok{background:rgba(34,197,94,0.15);color:var(--green);}
.badge-warn{background:rgba(245,158,11,0.15);color:var(--orange);}
.badge-off{background:rgba(107,114,128,0.15);color:var(--muted);}
.row-toggle{display:flex;justify-content:space-between;align-items:center;}
.toggle{position:relative;display:inline-block;width:44px;height:24px;flex-shrink:0;}
.toggle input{opacity:0;width:0;height:0;}
.slider{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:var(--muted);border-radius:24px;transition:.3s;}
.slider:before{position:absolute;content:"";height:18px;width:18px;left:3px;bottom:3px;background:white;border-radius:50%;transition:.3s;}
input:checked+.slider{background:var(--green);}
input:checked+.slider:before{transform:translateX(20px);}
</style>
<script>
fetch("/bme-mac").then(r=>r.text()).then(t=>{
  const parts=t.split("|");
  document.getElementById("ownMac").textContent=parts[0]||t;
});
function refreshStatus(){
  fetch("/espnow-status",{cache:"no-store"}).then(r=>r.json()).then(d=>{
    // Badge
    const badge=document.getElementById("bmeBadge");
    if(badge){
      if(!d.bmeEnabled){badge.className="device-badge badge-off";badge.textContent="Deaktiviert";}
      else if(d.bmeOk) {badge.className="device-badge badge-ok"; badge.textContent="Online";}
      else             {badge.className="device-badge badge-warn";badge.textContent="Kein Signal";}
    }
    // Meta
    const ls=document.getElementById("bmeLastSeen");   if(ls) ls.textContent=d.bmeLastSeen;
    const sm=document.getElementById("bmeSenderMac");  if(sm) sm.textContent=d.bmeSenderMac;
    // Relais Badge
    const rb=document.getElementById("relayBadge");
    if(rb){
      if(!d.relayEnabled)      {rb.className="device-badge badge-off"; rb.textContent="Deaktiviert";}
      else if(!d.relayMac)     {rb.className="device-badge badge-warn";rb.textContent="Keine MAC";}
      else if(d.relayOnline)   {rb.className="device-badge badge-ok";  rb.textContent="Online";}
      else                     {rb.className="device-badge badge-warn";rb.textContent="Kein Signal";}
    }
    const rm=document.getElementById("relayMacMeta"); if(rm) rm.textContent=d.relayMac||"Keine MAC";
    const rl=document.getElementById("relayLastSeen");if(rl) rl.textContent=d.relayLastSeen||"–";
  }).catch(()=>{});
}
refreshStatus();
setInterval(refreshStatus, 5000);
function saveBmeSource(){
  const src=document.getElementById("bmeEspNow").checked?"1":"0";
  fetch("/save-bme-source",{method:"POST",body:new URLSearchParams({source:src})})
    .then(()=>{
      document.getElementById("bmeInfo").style.display=src==="1"?"block":"none";
    });
}
function saveRelay(){
  const enabled=document.getElementById("relayEnabled").checked?"1":"0";
  const mac=document.getElementById("relayMac").value.trim();
  fetch("/save-relay",{method:"POST",body:new URLSearchParams({enabled,mac})})
    .then(()=>{
      document.getElementById("relayConfig").style.display=enabled==="1"?"block":"none";
      const msg=document.getElementById("relaySaveMsg");
      msg.style.display="block";
      setTimeout(()=>msg.style.display="none",2000);
    });
}
</script>
)rawliteral";

    html += renderFooter();
    // Eigene Werte ersetzen
    bool bmeActive = (bmeSource == BME_SOURCE_ESPNOW);
    String badgeClass, badgeText;
    if (!bmeActive)               { badgeClass = "badge-off";  badgeText = "Deaktiviert"; }
    else if (bmeOk)               { badgeClass = "badge-ok";   badgeText = "Online"; }
    else                          { badgeClass = "badge-warn"; badgeText = "Kein Signal"; }

    html.replace("%BME_ESPNOW_CHECKED%", bmeActive ? "checked" : "");
    html.replace("%BME_INFO_DISPLAY%",   bmeActive ? "block" : "none");
    html.replace("%BME_STATUS_CLASS%",   "");
    html.replace("%BME_BADGE_CLASS%",    badgeClass);
    html.replace("%BME_BADGE_TEXT%",     badgeText);
    html.replace("%BME_LAST_SEEN%",      bmeLastSeen);
    html.replace("%BME_SENDER_MAC%",     bmeMacStr);

    // Relais-Platzhalter
    String relayMacStr = "";
    if (relayMacValid()) {
        char rm[18];
        snprintf(rm, sizeof(rm), "%02X:%02X:%02X:%02X:%02X:%02X",
            relayMac[0], relayMac[1], relayMac[2],
            relayMac[3], relayMac[4], relayMac[5]);
        relayMacStr = String(rm);
    }
    String relayBadgeClass, relayBadgeText;
    bool relayOnline = relayEnabled && relayMacValid() &&
                       relayLastHeartbeat > 0 &&
                       (millis() - relayLastHeartbeat < 90000UL);
    if (!relayEnabled)       { relayBadgeClass = "badge-off";  relayBadgeText = "Deaktiviert"; }
    else if (!relayMacValid()){ relayBadgeClass = "badge-warn"; relayBadgeText = "Keine MAC"; }
    else if (relayOnline)    { relayBadgeClass = "badge-ok";   relayBadgeText = "Online"; }
    else                     { relayBadgeClass = "badge-warn"; relayBadgeText = "Kein Signal"; }

    String relayLastSeenStr = "–";
    if (relayLastHeartbeat > 0) {
        unsigned long ago = (millis() - relayLastHeartbeat) / 1000;
        if      (ago < 60)   relayLastSeenStr = "vor " + String(ago) + " s";
        else if (ago < 3600) relayLastSeenStr = "vor " + String(ago/60) + " min";
        else                 relayLastSeenStr = "vor " + String(ago/3600) + " h";
    }

    html.replace("%RELAY_ENABLED_CHECKED%", relayEnabled ? "checked" : "");
    html.replace("%RELAY_CONFIG_DISPLAY%",  relayEnabled ? "block" : "none");
    html.replace("%RELAY_MAC_VALUE%",       relayMacStr);
    html.replace("%RELAY_MAC_META%",        relayMacStr.isEmpty() ? "Keine MAC" : relayMacStr);
    html.replace("%RELAY_LAST_SEEN%",       relayLastSeenStr);
    html.replace("%RELAY_BADGE_CLASS%",     relayBadgeClass);
    html.replace("%RELAY_BADGE_TEXT%",      relayBadgeText);

    sendHTML(html);
}

// ==================================================
// BLOCKADEERKENNUNG
// ==================================================
void handleBlockade()
{
    // Aktuellen Strom live messen (nur wenn Motor steht – Leerlaufwert zeigen)
    float liveCurrent = 0.0f;
    if (motorState == MOTOR_STOPPED)
    {
        const int S = 20; long sum = 0;
        for (int i = 0; i < S; i++) { sum += analogRead(ACS712_PIN); delay(1); }
        float vMeas   = (sum / S) * (3.3f / 4095.0f);
        float vSensor = vMeas / (20.0f / 30.0f);
        liveCurrent   = fabsf((vSensor - ACS712_ZERO_V) / (ACS712_MV_PER_A / 1000.0f));
    }

    String html = renderThemeHead("Blockadeerkennung");
    html += R"rawliteral(
<div class="header" style="position:relative;">
  <a class="page-back" href="/advanced">← Einrichten</a><h3>Blockadeerkennung</h3>
  <button onclick="toggleHelp()" style="position:absolute;top:43px;right:2px;width:36px;height:36px;min-height:36px;margin:0;border-radius:50%;background:var(--bg);color:var(--muted);font-size:16px;font-weight:700;padding:0;border:1px solid var(--border);">?</button>
</div>

<!-- HILFE MODAL -->
<div id="helpOverlay" onclick="toggleHelp()" style="display:none;position:fixed;inset:0;background:rgba(0,0,0,0.5);z-index:100;padding:20px;box-sizing:border-box;overflow-y:auto;">
  <div onclick="event.stopPropagation()" style="background:var(--card);border-radius:20px;padding:22px;max-width:400px;margin:auto;margin-top:40px;">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:16px;">
      <span style="font-weight:700;font-size:17px;">⚡ Was ist Blockadeerkennung?</span>
      <button onclick="toggleHelp()" style="width:28px;height:28px;border-radius:50%;background:var(--bg);color:var(--muted);font-size:14px;padding:0;border:none;">✕</button>
    </div>

    <p style="font-size:14px;line-height:1.6;color:var(--text);">
      Der Motor der Klappe zieht normalerweise nur wenig Strom wenn er frei läuft.
      Klemmt etwas – zum Beispiel ein Huhn oder ein Ast – steigt der Strom stark an.
      Die Blockadeerkennung misst das und stoppt den Motor bevor etwas kaputtgeht.
    </p>

    <div style="background:var(--bg);border-radius:14px;padding:14px;margin:14px 0;font-size:14px;line-height:1.8;">
      <div><span style="color:var(--muted);">🔋 Baseline</span><br>
      Normaler Strom beim freien Lauf – wird automatisch beim Motorstart gemessen.</div>
      <hr style="border:none;border-top:1px solid var(--border);margin:10px 0;">
      <div><span style="color:var(--muted);">📈 Höchster Strom</span><br>
      Der höchste gemessene Wert seit dem letzten Reset – nützlich zur Einstellung.</div>
      <hr style="border:none;border-top:1px solid var(--border);margin:10px 0;">
      <div><span style="color:var(--muted);">⚙️ Einstellung</span><br>
      Wie viel mehr Strom als normal erlaubt ist bevor der Motor stoppt.</div>
      <hr style="border:none;border-top:1px solid var(--border);margin:10px 0;">
      <div><span style="color:var(--muted);">🚨 Aktiver Schwellwert</span><br>
      Baseline + Einstellung = Auslösepunkt. Wird dieser Wert überschritten stoppt der Motor sofort.</div>
    </div>

    <div style="background:rgba(34,197,94,0.1);border-radius:14px;padding:14px;font-size:14px;line-height:1.6;">
      <strong>💡 So richtest du es ein:</strong><br>
      1. Motor einmal normal laufen lassen<br>
      2. <em>Höchster Strom</em> ablesen → das ist dein Normalwert<br>
      3. Klappe kurz von Hand blockieren<br>
      4. <em>Höchster Strom</em> ablesen → das ist der Blockade-Wert<br>
      5. Einstellung = Mitte zwischen beiden Werten<br><br>
      <strong>Beispiel:</strong> Normal 0.8 A, Blockade 3.5 A<br>
      → Einstellung: (3.5 − 0.8) ÷ 2 = <strong>1.4 A</strong><br>
      → Auslösung bei: 0.8 + 1.4 = <strong>2.2 A</strong>
    </div>

    <button onclick="toggleHelp()" style="margin-top:16px;width:100%;padding:12px;border:none;border-radius:12px;font-size:15px;font-weight:600;background:var(--green);color:white;cursor:pointer;">
      Verstanden ✓
    </button>
  </div>
</div>

<div class="container">

  <div class="card">
    <div class="card-title">Live-Messung (Motor gestoppt)</div>
    <div class="status-row">
      <span class="label">Aktueller Strom</span>
      <span id="live">%LIVE_A% A</span>
    </div>
    <div class="status-row">
      <span class="label">Eingemessene Baseline</span>
      <span id="baseline">%BASELINE_A% A</span>
    </div>
    <div class="status-row">
      <span class="label">Höchster gemessener Strom</span>
      <span id="peak" style="font-weight:600;color:var(--red);">%PEAK_A% A</span>
    </div>
    <div class="status-row">
      <span class="label">Aktiver Schwellwert</span>
      <span>%TRIGGER_A% A <span style="color:var(--muted);font-size:12px;">(Baseline + Einstellung)</span></span>
    </div>
    <button onclick="resetPeak()" class="btn-reset" style="margin-top:8px;">↺ Peak zurücksetzen</button>
  </div>

  <div class="card">
    <div class="card-title">Einstellungen</div>
    <form id="frm">
      <div class="row-toggle">
        <span>Blockadeerkennung aktiv</span>
        <label class="toggle"><input type="checkbox" id="en" name="enabled" %CHECKED%><span class="slider"></span></label>
      </div>
      <div class="field-row" style="margin-top:16px;">
        <label>Schwellwert über Baseline (A)</label>
        <input type="number" id="thr" name="threshold" value="%THRESHOLD%" min="0.5" max="10" step="0.1" style="width:80px;text-align:right;">
      </div>
      <div style="color:var(--muted);font-size:12px;margin-top:6px;">
        Empfehlung: Leerlaufstrom × 4 bis 5.<br>
        Bei zu vielen Fehlauslösungen erhöhen, bei träger Reaktion verringern.
      </div>
      <button type="button" onclick="save()" class="btn-open" style="margin-top:16px;">Speichern</button>
    </form>
    <div id="msg" style="margin-top:10px;font-size:14px;color:var(--green);display:none;">✅ Gespeichert</div>
  </div>

</div>
<style>
.status-row{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;font-size:15px;}
.label{color:var(--muted);}
.row-toggle{display:flex;justify-content:space-between;align-items:center;margin-bottom:4px;}
.field-row{display:flex;justify-content:space-between;align-items:center;}
.field-row label{color:var(--muted);font-size:14px;}
.field-row input{background:var(--bg);color:var(--text);border:1px solid var(--border);border-radius:8px;padding:6px 10px;font-size:15px;}
.toggle{position:relative;display:inline-block;width:44px;height:24px;}
.toggle input{opacity:0;width:0;height:0;}
.slider{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:var(--muted);border-radius:24px;transition:.3s;}
.slider:before{position:absolute;content:"";height:18px;width:18px;left:3px;bottom:3px;background:white;border-radius:50%;transition:.3s;}
input:checked+.slider{background:var(--green);}
input:checked+.slider:before{transform:translateX(20px);}
.btn-open{width:100%;padding:12px;border:none;border-radius:12px;font-size:15px;font-weight:600;cursor:pointer;background:var(--green);color:white;}
.btn-reset{width:100%;padding:10px;border:none;border-radius:12px;font-size:14px;font-weight:600;cursor:pointer;background:var(--bg);color:var(--muted);border:1px solid var(--border);}
</style>
<script>
function toggleHelp(){
  const o=document.getElementById("helpOverlay");
  o.style.display = o.style.display==="none" ? "block" : "none";
}
function save(){
  const body=new URLSearchParams();
  body.append("enabled", document.getElementById("en").checked?"1":"0");
  body.append("threshold", document.getElementById("thr").value);
  fetch("/save-blockade",{method:"POST",body})
    .then(r=>{if(r.ok){const m=document.getElementById("msg");m.style.display="block";setTimeout(()=>m.style.display="none",2000);}});
}
function refreshLive(){
  fetch("/blockade-all",{cache:"no-store"}).then(r=>r.json()).then(d=>{
    document.getElementById("live").textContent=d.live==="--"?"-- (kein Sensor?)":d.live+" A";
    document.getElementById("peak").textContent=d.peak+" A";
    document.getElementById("baseline").textContent=d.base==="--"?"-- (Motor läuft noch nicht)":d.base+" A";
  }).catch(()=>{});
}
function resetPeak(){
  fetch("/blockade-peak-reset",{method:"POST"}).then(()=>{
    document.getElementById("peak").textContent="0.00 A";
  });
}
setInterval(refreshLive, 3000);
refreshLive();
</script>
)rawliteral";
    html += renderFooter();
    html.replace("%LIVE_A%",     String(liveCurrent,  2));
    html.replace("%BASELINE_A%", String(currentBaseline, 2));
    html.replace("%PEAK_A%",     String(peakCurrentA, 2));
    html.replace("%TRIGGER_A%",  String(currentBaseline + blockadeThresholdA, 2));
    html.replace("%CHECKED%",    blockadeEnabled ? "checked" : "");
    html.replace("%THRESHOLD%",  String(blockadeThresholdA, 1));
    sendHTML(html);
}

// ==================================================
// FIRMWARE UPDATE
// ==================================================
void handleFw()
{
    String html = renderThemeHead("Firmware Update");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h2>Firmware</h2></div>
<div class="container">
  <div class="card">
    <div style="margin-bottom:12px;font-size:14px;color:var(--muted);">Aktuelle Version: <strong>%FW_VERSION%</strong></div>
    <div style="background:rgba(239,68,68,0.08);padding:10px 12px;border-radius:10px;margin-top:10px;">
      <span style="color:var(--red);font-weight:700;">⚠ Während des Updates:</span><br>
      • Gerät nicht ausschalten<br>• WLAN nicht trennen<br>• Nach Update startet das Gerät neu!
    </div><br>
    <div class="card-title">Neue Firmware hochladen <i>(*.bin)</i></div>
    <form id="uploadForm">
      <input type="file" id="file" name="update" accept=".bin" required>
      <button type="submit" class="btn-open">Update starten</button>
    </form>
    <div id="progressContainer" style="margin-top:15px;display:none;">
      <div style="height:10px;background:var(--bg);border-radius:10px;"><div id="progressBar" style="height:10px;width:0%;background:var(--green);border-radius:10px;"></div></div>
      <div id="progressText" style="margin-top:8px;font-size:13px;color:var(--muted);">0 %</div>
    </div>
    <div id="statusMsg" style="margin-top:15px;font-weight:600;"></div>
  </div>
</div>
<script>
document.getElementById("uploadForm").addEventListener("submit",function(e){
  e.preventDefault();
  const f=document.getElementById("file"); if(!f.files.length){alert("Bitte Datei wählen.");return;}
  const fd=new FormData(); fd.append("update",f.files[0]);
  const xhr=new XMLHttpRequest(); xhr.open("POST","/update",true);
  xhr.upload.onprogress=function(e){if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);document.getElementById("progressContainer").style.display="block";document.getElementById("progressBar").style.width=p+"%";document.getElementById("progressText").innerText=p+" %";}};
  xhr.onload=function(){if(xhr.status==200){document.getElementById("statusMsg").innerHTML="✅ Update erfolgreich. Neustart...";setTimeout(()=>location.href="/",5000);}else document.getElementById("statusMsg").innerHTML="❌ Update fehlgeschlagen.";};
  xhr.send(fd);
});
</script>
)rawliteral";
    html += renderFooter();
    html.replace("%FW_VERSION%", FW_VERSION);
    sendHTML(html);
}

// ==================================================
// SYSTEMTEST
// ==================================================
void handleSelftest()
{
    String html = renderThemeHead("Systemtest");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>Systemtest</h3></div>
<div class="container">
  <div class="card">
    <div class="card-title">System</div>
    <div class="status-row"><span class="label">Freier Speicher</span><span id="heapStatus">%FREE_HEAP% KB</span></div>
    <div class="status-row"><span class="label">Firmware</span>       <span>%FW_VERSION%</span></div>
  </div>
  <div class="card">
    <div class="card-title">Sensoren</div>
    <div class="status-row"><span class="label">Lichtsensor</span> <span id="luxStatus">–</span></div>
    <div class="status-row"><span class="label">RTC (DS3231)</span><span id="rtcStatus">–</span></div>
    <div class="status-row"><span class="label">BME280</span>      <span id="bmeStatus">–</span></div>
    <div class="status-row"><span class="label">Türposition</span> <span>%DOOR_STATE%</span></div>
  </div>
  <div class="card">
    <div class="card-title">Netzwerk</div>
    <div class="status-row"><span class="label">MQTT</span>       <span id="mqttStatus">%MQTT_STATUS%</span></div>
    <div class="status-row"><span class="label">WLAN Signal</span><span id="rssiStatus">%RSSI% dBm</span></div>
    <div class="status-row"><span class="label">IP-Adresse</span> <span>%IP%</span></div>
  </div>
  <div class="card"><button onclick="location.reload()" class="btn-open">Erneut prüfen</button></div>
</div>
<style>
.status-row{display:flex;justify-content:space-between;margin-bottom:12px;font-size:15px;}
.label{color:var(--muted);}
.ok{color:var(--green);font-weight:600;}.warn{color:var(--orange);font-weight:600;}.error{color:var(--red);font-weight:600;}
.btn-open{margin-top:10px;background:var(--green);color:white;}
</style>
<script>
function setClass(el,cls){el.classList.remove("ok","warn","error");el.classList.add(cls);}
function evaluateHeap(){const h=parseInt("%FREE_HEAP%"),el=document.getElementById("heapStatus");if(!el||isNaN(h))return;setClass(el,h>100?"ok":h>50?"warn":"error");}
function evaluateRSSI(){const r=parseInt("%RSSI%"),el=document.getElementById("rssiStatus");if(!el||isNaN(r))return;setClass(el,r>-65?"ok":r>-80?"warn":"error");}
function evaluateMQTT(){const el=document.getElementById("mqttStatus"),s="%MQTT_STATUS%";if(!el)return;setClass(el,s==="Verbunden"?"ok":s==="Deaktiviert"?"warn":"error");}
function evaluateRTC(ok,text){const el=document.getElementById("rtcStatus");if(!el)return;el.textContent=text||(ok?"OK":"Nicht gefunden");setClass(el,ok?"ok":"error");}
function setLuxStatus(isOk,value){const el=document.getElementById("luxStatus");if(!el)return;if(!isOk||!Number.isFinite(value)||value<0){el.textContent="Nicht gefunden / Fehler";setClass(el,"error");}else{el.textContent=value.toFixed(1)+" lx";setClass(el,"ok");}}
function setBmeStatus(isOk,t,h,p){const el=document.getElementById("bmeStatus");if(!el)return;if(!isOk){el.textContent="n/a (kein Sensor)";setClass(el,"warn");}else{el.textContent=t+"°C · "+h+"% · "+p+" hPa";setClass(el,"ok");}}
evaluateHeap();evaluateRSSI();evaluateMQTT();
fetch("/systemtest-status",{cache:"no-store"}).then(r=>r.json()).then(d=>{evaluateRTC(d.rtcOk===1||d.rtcOk===true,d.rtcStatus);setLuxStatus(!!d.bhOk,Number(d.lux));setBmeStatus(!!d.bmeOk,d.bmeTemp,d.bmeHumidity,d.bmePressure);}).catch(()=>{});
</script>
)rawliteral";
    html += renderFooter();
    html.replace("%FREE_HEAP%",   String(ESP.getFreeHeap() / 1024));
    html.replace("%FW_VERSION%",  FW_VERSION);
    html.replace("%DOOR_STATE%",  doorOpen ? "Offen" : "Geschlossen");
    html.replace("%RSSI%",        String(WiFi.RSSI()));
    html.replace("%IP%",          WiFi.localIP().toString());
    bool mc = mqttSettings.enabled && mqttClientConnected();
    html.replace("%MQTT_STATUS%", !mqttSettings.enabled ? "Deaktiviert" : mc ? "Verbunden" : "Nicht verbunden");
    sendHTML(html);
}

// ==================================================
// MQTT EINSTELLUNGEN
// ==================================================
void handleMqtt()
{
    String html = renderThemeHead("MQTT Einstellungen");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>MQTT</h3></div>
<div class="container">
  <div class="card">
    <form method="POST" action="/save-mqtt">
      <div class="section">
        <div class="section-title">Verbindung</div>
        <div class="field"><label><input type="checkbox" name="enabled" %MQTT_ENABLED%> MQTT aktivieren</label></div>
        <div class="row">
          <div class="field"><label>Broker Host</label><input name="host" value="%HOST%"></div>
          <div class="field small"><label>Port</label><input name="port" type="number" value="%PORT%"></div>
        </div>
      </div>
      <div class="section">
        <div class="section-title">Identität</div>
        <div class="field"><label>Client ID</label><input name="clientId" value="%CLIENTID%"></div>
        <div class="field"><label>Base Topic</label><input name="base" value="%BASE%"></div>
        <div class="field"><label>User</label><input name="user" value="%USER%"></div>
        <div class="field">
          <label>Passwort</label>
          <div class="password-wrapper">
            <input id="mqttPass" name="pass" type="password" value="%PASS%">
            <button type="button" onclick="togglePass()" class="eye-btn">👁</button>
          </div>
        </div>
        <button type="button" onclick="testMqtt()" class="btn-test">Verbindung testen</button>
        <div id="mqttTestResult" style="margin-top:8px;font-size:13px;font-weight:600;text-align:center;"></div>
      </div>
      <div class="status-box %MQTT_STATUS_CLASS%">%MQTT_STATUS%</div>
      <button type="submit" class="btn-open">Speichern</button>
    </form>
  </div>
</div>
<style>
.section{margin-bottom:20px;}.password-wrapper{display:flex;align-items:center;gap:8px;}.password-wrapper input{flex:1;}
.eye-btn{width:38px;height:38px;border-radius:12px;padding:0;margin:0;background:var(--green);color:white;font-size:16px;}
.btn-test{background:var(--orange);width:60%;margin:14px auto 0 auto;display:block;padding:8px 12px;font-size:14px;border-radius:12px;color:white;}
.section-title{font-size:13px;font-weight:600;text-transform:uppercase;margin-bottom:12px;color:var(--muted);}
.row{display:flex;gap:12px;}.field{flex:1;display:flex;flex-direction:column;}.field.small{flex:0 0 100px;}
label{font-size:13px;margin-bottom:6px;color:var(--muted);}
.status-box{margin:18px 0;padding:10px;border-radius:10px;font-size:14px;font-weight:600;text-align:center;}
.status-ok{background:rgba(34,197,94,0.1);color:var(--green);}.status-error{background:rgba(239,68,68,0.1);color:var(--red);}.status-warn{background:rgba(245,158,11,0.1);color:var(--orange);}
</style>
<script>
function testMqtt(){
  const result=document.getElementById("mqttTestResult");result.innerHTML="⏳ Teste...";
  fetch("/mqtt-test",{method:"POST",body:new FormData(document.querySelector("form"))}).then(r=>r.text()).then(t=>{
    if(t==="OK"){result.innerHTML="✅ Verbindung erfolgreich";result.style.color="var(--green)";}
    else{result.innerHTML="❌ Verbindung fehlgeschlagen";result.style.color="var(--red)";}
  }).catch(()=>{result.innerHTML="❌ Fehler";result.style.color="var(--red)";});
}
function togglePass(){const p=document.getElementById("mqttPass");p.type=(p.type==="password")?"text":"password";}
</script>
)rawliteral";

    html += renderFooter();
    bool connected = mqttSettings.enabled && mqttClientConnected();
    html.replace("%HOST%",             mqttSettings.host);
    html.replace("%PORT%",             String(mqttSettings.port == 0 || mqttSettings.port == 65535 ? 1883 : mqttSettings.port));
    html.replace("%USER%",             mqttSettings.user);
    html.replace("%PASS%",             mqttSettings.pass);
    html.replace("%CLIENTID%",         mqttSettings.clientId);
    html.replace("%BASE%",             mqttSettings.base);
    html.replace("%MQTT_ENABLED%",     mqttSettings.enabled ? "checked" : "");
    html.replace("%MQTT_STATUS%",      !mqttSettings.enabled ? "Deaktiviert" : connected ? "Verbunden" : "Nicht verbunden");
    html.replace("%MQTT_STATUS_CLASS%",!mqttSettings.enabled ? "status-warn" : connected ? "status-ok" : "status-error");
    sendHTML(html);
}

void handleSaveMqtt()
{
    mqttSettings.enabled = server.hasArg("enabled");
    if (!mqttSettings.enabled) mqttSafeDisconnect();
    strncpy(mqttSettings.host,     server.arg("host").c_str(),     39); mqttSettings.host[39]     = '\0';
    mqttSettings.port = server.arg("port").toInt();
    strncpy(mqttSettings.user,     server.arg("user").c_str(),     31); mqttSettings.user[31]     = '\0';
    strncpy(mqttSettings.pass,     server.arg("pass").c_str(),     31); mqttSettings.pass[31]     = '\0';
    strncpy(mqttSettings.clientId, server.arg("clientId").c_str(), 31); mqttSettings.clientId[31] = '\0';
    strncpy(mqttSettings.base,     server.arg("base").c_str(),     31); mqttSettings.base[31]     = '\0';
    saveMqttSettings();
    mqttSafeDisconnect();
    mqttSetup();
    server.sendHeader("Location", "/mqtt");
    server.client().setNoDelay(true); server.sendHeader("Connection", "close"); server.send(303);
}

// ==================================================
// TELEGRAM EINSTELLUNGEN
// ==================================================
static void readTelegramForm()
{
    telegramSettings.enabled     = server.hasArg("enabled");
    telegramSettings.notifyOpen  = server.hasArg("nOpen");
    telegramSettings.notifyClose = server.hasArg("nClose");
    strncpy(telegramSettings.token,  server.arg("token").c_str(),  sizeof(telegramSettings.token)  - 1);
    telegramSettings.token[sizeof(telegramSettings.token)  - 1] = '\0';
    strncpy(telegramSettings.chatId, server.arg("chatId").c_str(), sizeof(telegramSettings.chatId) - 1);
    telegramSettings.chatId[sizeof(telegramSettings.chatId) - 1] = '\0';
    int h = server.arg("dh").toInt(), m = server.arg("dm").toInt();
    telegramSettings.deadlineH = (uint8_t)constrain(h, 0, 23);
    telegramSettings.deadlineM = (uint8_t)constrain(m, 0, 59);
    // Nacht-Alarm
    nightAlarmEnabled = server.hasArg("nNight");
    nightAlarmH = (uint8_t)constrain(server.arg("nh").toInt(), 0, 23);
    nightAlarmM = (uint8_t)constrain(server.arg("nm").toInt(), 0, 59);
}

void handleTelegram()
{
    String html = renderThemeHead("Telegram");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>Telegram</h3></div>
<div class="container">
  <div class="card">
    <form method="POST" action="/save-telegram">
      <div class="section">
        <div class="section-title">Verbindung</div>
        <div class="field"><label><input type="checkbox" name="enabled" %TG_ENABLED%> Telegram aktivieren</label></div>
        <div class="field"><label>Bot-Token</label>
          <div class="password-wrapper">
            <input id="tgToken" name="token" type="password" value="%TG_TOKEN%" placeholder="123456789:ABC...">
            <button type="button" onclick="togglePass()" class="eye-btn">👁</button>
          </div>
        </div>
        <div class="field"><label>Chat-ID</label><input name="chatId" value="%TG_CHAT%" placeholder="z.B. 12345678 oder -100..."></div>
      </div>
      <div class="section">
        <div class="section-title">Alarm-Deadline</div>
        <div class="row">
          <div class="field"><label>Stunde</label><input name="dh" type="number" min="0" max="23" value="%TG_DH%"></div>
          <div class="field"><label>Minute</label><input name="dm" type="number" min="0" max="59" value="%TG_DM%"></div>
        </div>
        <div style="font-size:12px;color:var(--muted);margin-top:6px;">Ist die Klappe zu dieser Uhrzeit noch geschlossen, wird ein Alarm gesendet.</div>
      </div>
      <div class="section">
        <div class="section-title">Nacht-Alarm (Tür offen)</div>
        <div class="field"><label><input type="checkbox" name="nNight" %TG_NN%> Alarm wenn Klappe nachts noch offen</label></div>
        <div class="row">
          <div class="field"><label>Stunde</label><input name="nh" type="number" min="0" max="23" value="%TG_NH%"></div>
          <div class="field"><label>Minute</label><input name="nm" type="number" min="0" max="59" value="%TG_NM%"></div>
        </div>
        <div style="font-size:12px;color:var(--muted);margin-top:6px;">Ist die Klappe zu dieser Uhrzeit noch offen, wird ein Alarm gesendet (Raubtier-Schutz).</div>
      </div>
      <div class="section">
        <div class="section-title">Benachrichtigungen</div>
        <div class="field"><label><input type="checkbox" name="nOpen"  %TG_NO%> Nachricht beim Öffnen</label></div>
        <div class="field"><label><input type="checkbox" name="nClose" %TG_NC%> Nachricht beim Schließen</label></div>
      </div>
      <button type="button" onclick="tgTest()" class="btn-test">Testnachricht senden</button>
      <div id="tgRes" style="margin-top:8px;font-size:13px;font-weight:600;text-align:center;"></div>
      <button type="submit" class="btn-open">Speichern</button>
    </form>
    <details class="fp-help"><summary>Einrichtung des Telegram-Bots</summary><p>

      1. In Telegram <b>@BotFather</b> anschreiben → <code>/newbot</code> → Token kopieren<br>
      2. Den neuen Bot selbst anschreiben (mindestens eine Nachricht)<br>
      3. <b>@userinfobot</b> anschreiben → eigene Chat-ID kopieren<br>
      4. Token + Chat-ID hier eintragen, aktivieren und testen
    </p></details>
  </div>
</div>
<style>
.section{margin-bottom:20px;}
.password-wrapper{display:flex;align-items:center;gap:8px;}
.password-wrapper input{flex:1;}
.eye-btn{width:38px;height:38px;border-radius:12px;padding:0;margin:0;background:var(--green);color:white;font-size:16px;border:none;}
.btn-test{background:var(--orange);width:60%;margin:14px auto 0 auto;display:block;padding:8px 12px;font-size:14px;border-radius:12px;color:white;border:none;}
.section-title{font-size:13px;font-weight:600;text-transform:uppercase;margin-bottom:12px;color:var(--muted);}
.row{display:flex;gap:12px;}
.field{display:flex;flex-direction:column;margin-top:10px;}
.row .field{flex:1;}
label{font-size:13px;margin-bottom:6px;color:var(--muted);}
input[type=text],input[type=password],input[type=number]{width:100%;padding:8px 10px;border-radius:10px;border:1px solid #e5e7eb;background:var(--card);color:var(--text);height:38px;box-sizing:border-box;}
code{background:rgba(0,0,0,0.08);padding:1px 5px;border-radius:4px;font-size:11px;}
</style>
<script>
function togglePass(){const p=document.getElementById("tgToken");p.type=(p.type==="password")?"text":"password";}
function tgTest(){
  const r=document.getElementById("tgRes");r.innerHTML="⏳ Sende...";r.style.color="var(--muted)";
  fetch("/telegram-test",{method:"POST",body:new FormData(document.querySelector("form"))})
    .then(x=>x.text()).then(t=>{
      if(t==="OK"){r.innerHTML="✅ Nachricht gesendet";r.style.color="var(--green)";}
      else{r.innerHTML="❌ "+t;r.style.color="var(--red)";}
    }).catch(()=>{r.innerHTML="❌ Fehler";r.style.color="var(--red)";});
}
</script>
)rawliteral";

    html += renderFooter();
    html.replace("%TG_ENABLED%", telegramSettings.enabled     ? "checked" : "");
    html.replace("%TG_NO%",      telegramSettings.notifyOpen  ? "checked" : "");
    html.replace("%TG_NC%",      telegramSettings.notifyClose ? "checked" : "");
    html.replace("%TG_TOKEN%",   String(telegramSettings.token));
    html.replace("%TG_CHAT%",    String(telegramSettings.chatId));
    html.replace("%TG_DH%",      String(telegramSettings.deadlineH));
    html.replace("%TG_DM%",      String(telegramSettings.deadlineM));
    html.replace("%TG_NN%",      nightAlarmEnabled ? "checked" : "");
    html.replace("%TG_NH%",      String(nightAlarmH));
    html.replace("%TG_NM%",      String(nightAlarmM));
    sendHTML(html);
}

void handleSaveTelegram()
{
    readTelegramForm();
    saveTelegramSettings();
    saveNightAlarm();
    addLog(String("Telegram ") + (telegramSettings.enabled ? "aktiviert" : "deaktiviert"));
    if (nightAlarmEnabled)
        addLog("Nacht-Alarm aktiv um " + String(nightAlarmH) + ":" + (nightAlarmM < 10 ? "0" : "") + String(nightAlarmM));
    server.sendHeader("Location", "/telegram");
    server.client().setNoDelay(true); server.sendHeader("Connection", "close"); server.send(303);
}

void handleTelegramTest()
{
    // Formular-Werte temporär anwenden (ohne zu speichern) und Test senden.
    // So kann der User die Konfiguration prüfen, bevor er sie persistiert.
    TelegramSettings backup = telegramSettings;
    readTelegramForm();
    telegramSettings.enabled = true;   // Test auch dann, wenn Haken noch nicht gesetzt
    bool ok = telegramSendRaw("🧪 Testnachricht von der Hühnerklappe");
    telegramSettings = backup;         // Originalzustand wiederherstellen
    sendPlain(ok ? "OK" : "Senden fehlgeschlagen");
}


// ==================================================
// KALIBRIERUNG
// ==================================================
void handleCalibration()
{
    String html = renderThemeHead("Kalibrierung");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>Kalibrierung</h3></div>
<div class="container">
  <div class="card">
    <div class="card-title">Einlernen</div>
    <p style="font-size:14px;color:var(--muted);">Fahre die Klappe in die gewünschte Endposition und starte den Einlernmodus.</p>
    <button class="btn-open" onclick="startLearn()">Einlernmodus starten</button>
    <div id="learnStatus" style="margin-top:12px;font-size:14px;"></div>
  </div>
  <div class="card">
    <div class="card-title">Manuelle Steuerung</div>
    <div style="display:flex;gap:10px;">
      <button class="btn-open"  style="flex:1;" onclick="motorUp()">⬆ Hoch</button>
      <button style="flex:1;background:var(--orange);color:white;border:none;border-radius:14px;padding:14px;font-weight:600;cursor:pointer;" onclick="motorStopBtn()">⏹ Stop</button>
      <button class="btn-close" style="flex:1;" onclick="motorDown()">⬇ Runter</button>
    </div>
    <div id="motorStatus" style="margin-top:12px;font-size:14px;"></div>
  </div>
  <div class="card">
    <div class="card-title">Endpositionen</div>
    <div style="display:flex;gap:16px;margin-top:10px;">
      <div style="flex:1;background:var(--bg);padding:14px;border-radius:12px;text-align:center;"><div style="font-size:13px;color:var(--muted);">Offen</div><div id="posOpen" style="font-weight:bold;font-size:18px;">--</div></div>
      <div style="flex:1;background:var(--bg);padding:14px;border-radius:12px;text-align:center;"><div style="font-size:13px;color:var(--muted);">Geschlossen</div><div id="posClose" style="font-weight:bold;font-size:18px;">--</div></div>
    </div>
  </div>
</div>
<script>
function motorUp()     { fetch("/motor/up");   document.getElementById("motorStatus").innerHTML="⬆ Motor läuft hoch..."; }
function motorDown()   { fetch("/motor/down"); document.getElementById("motorStatus").innerHTML="⬇ Motor läuft runter..."; }
function motorStopBtn(){ fetch("/motor/stop"); document.getElementById("motorStatus").innerHTML="⏹ Motor gestoppt."; }
function startLearn()  { document.getElementById("learnStatus").innerHTML="⏳ Wird gestartet..."; fetch("/learn-start",{method:"POST"}).then(r=>{document.getElementById("learnStatus").innerHTML=r.ok?"✅ Einlernmodus aktiv.":"❌ Fehler.";}); }
function updatePositions(){ fetch("/calib-status").then(r=>r.json()).then(d=>{document.getElementById("posOpen").innerHTML=d.open;document.getElementById("posClose").innerHTML=d.close;}).catch(()=>{}); }
setInterval(updatePositions,5000); updatePositions();
</script>
)rawliteral";
    html += renderFooter();
    sendHTML(html);
}

void handleLearn()
{
    if (learningActive)            { sendPlain("Learning already active"); return; }
    if (motorState != MOTOR_STOPPED){ sendPlain("Motor running", 409); return; }
    learningActive   = true;
    learningOpenDone = false;
    learnStartTime   = millis();
    motorReason      = "Einlernen";
    startMotorOpen(30000);  // 30s Timeout – Taster drücken wenn oben
    addLog("Einlernen gestartet – fahre Richtung OPEN");
    sendPlain("Learning started");
}

void handleLearnPage()
{
    String html = renderThemeHead("Einlernen");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/calibration">← Kalibrierung</a><h3>Einlernen</h3></div>
<div class="card">
  <div class="card-title">Endpositionen</div>
  <p>Die Klappe wird geöffnet.<br>Drücke den Taster, um die Endlagen zu speichern.</p>
  <button class="btn-open" onclick="fetch('/learn').then(()=>location.href='/')">Ja, Einlernen starten</button>
  <a class="btn-link fp-secondary" href="/">Abbrechen</a>
</div>
)rawliteral";
    html += renderFooter();
    sendHTML(html);
}

// ==================================================
// LOGBUCH
// ==================================================
// Escape log text before embedding it in HTML (messages may contain user input).
static String logEscape(const String &value)
{
    String safe;
    safe.reserve(value.length() + 16);
    for (unsigned int i = 0; i < value.length(); ++i) {
        switch (value[i]) {
            case '&': safe += "&amp;"; break;
            case '<': safe += "&lt;"; break;
            case '>': safe += "&gt;"; break;
            case '"': safe += "&quot;"; break;
            case '\'': safe += "&#39;"; break;
            default: safe += value[i]; break;
        }
    }
    return safe;
}

// Keep the classification local to the UI: older log lines have no level field.
static const char *logLevel(const String &message)
{
    String lower = message;
    lower.toLowerCase();
    if (message.indexOf("❌") >= 0 || lower.indexOf("blockade erkannt (") >= 0 ||
        lower.indexOf("blockade klappe2 (") >= 0) return "error";
    if (message.indexOf("⚠") >= 0 || lower.indexOf("warn") >= 0 ||
        lower.indexOf("bme280 esp-now timeout") >= 0) return "warn";
    if (lower.indexOf("error") >= 0 || lower.indexOf("fehler") >= 0) return "error";
    return "info";
}

void handleLogbook()
{
    sendHTMLStart(200);
    sendHTMLChunk(renderThemeHead("Logbuch"));
    sendHTMLChunk(R"rawliteral(
<style>
.log-page{display:grid;gap:12px;min-width:0;}
.log-page [hidden]{display:none!important;}
.log-page .log-heading{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap;}
.log-heading h1{font-size:24px;letter-spacing:-.6px;margin:0;line-height:1.2;}
.log-actions{display:flex;gap:6px;}
.log-page button{width:auto;margin:0;min-width:0;}
.log-actions button{display:inline-flex;align-items:center;justify-content:center;gap:6px;min-height:40px;padding:8px 10px;background:var(--card);color:var(--text);border:1px solid var(--border);font-size:13px;}
.log-actions svg{width:17px;height:17px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round;}
.log-actions .log-delete{color:var(--red);}
.log-stats{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;}
.log-stat{background:var(--card);border:1px solid var(--border);border-radius:var(--radius);padding:10px 12px;min-width:0;}
.log-stat span{display:block;color:var(--muted);font-size:12px;}
.log-stat strong{font-size:24px;line-height:1.3;font-variant-numeric:tabular-nums;}
.log-stat .has-warn{color:var(--orange);}.log-stat .has-error{color:var(--red);}
.log-tools{display:grid;gap:8px;}
.log-search{display:flex;align-items:center;gap:8px;background:var(--card);border:1px solid var(--border);border-radius:8px;padding:0 10px;}
.log-search svg{width:18px;height:18px;flex:none;fill:none;stroke:var(--muted);stroke-width:1.8;stroke-linecap:round;}
.log-search input{width:100%;min-width:0;background:transparent;color:var(--text);border:0!important;padding:11px 0;font:inherit;font-size:16px;}
.log-search input:focus{outline:0;}.log-search:focus-within{outline:2px solid var(--accent);outline-offset:2px;}
.log-filters{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));padding:3px;gap:3px;border:1px solid var(--border);border-radius:8px;background:var(--surface);}
.log-filters button{padding:7px 2px;min-height:38px;font-size:13px;background:transparent;color:var(--muted);border:1px solid transparent;}
.log-filters button[aria-pressed="true"]{background:var(--card);color:var(--green);border-color:var(--border);}
.log-page .log-list{padding:0;margin:0;overflow:hidden;}
.log-day{margin:0;padding:10px 14px 6px;color:var(--muted);font-size:11px;font-weight:750;letter-spacing:.065em;text-transform:uppercase;background:var(--surface);border-bottom:1px solid var(--border);}
.log-item{display:grid;grid-template-columns:46px 9px minmax(0,1fr);align-items:baseline;gap:9px;padding:10px 14px;border-bottom:1px solid var(--border);font-size:14px;line-height:1.45;}
.log-item:last-child{border-bottom:0;}
.log-item time{color:var(--muted);font-size:12px;font-variant-numeric:tabular-nums;overflow-wrap:anywhere;}
.log-dot{width:7px;height:7px;border-radius:50%;background:var(--green);align-self:start;margin-top:7px;}
.log-item[data-level="warn"] .log-dot{background:var(--orange);}.log-item[data-level="error"] .log-dot{background:var(--red);}
.log-message{white-space:pre-wrap;overflow-wrap:anywhere;min-width:0;}
.log-kind{display:block;font-size:11px;font-weight:700;margin-bottom:2px;}
.log-item[data-level="warn"] .log-kind{color:var(--orange);}.log-item[data-level="error"] .log-kind{color:var(--red);}
.log-empty{color:var(--muted);text-align:center;font-size:14px;padding:24px 12px;}
.log-meta{font-size:12px;color:var(--muted);display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;}
#logFeedback{font-size:13px;color:var(--red);margin:0;}
@media(max-width:430px){.log-stat{padding:9px 8px;}.log-stat span{font-size:11px;}.log-stat strong{font-size:22px;}.log-item{padding:10px;gap:6px;grid-template-columns:42px 8px minmax(0,1fr);}.log-heading h1{font-size:23px;}}
</style>
<section class="log-page" aria-label="Logbuch">
  <header class="log-heading"><h1>Logbuch</h1><div class="log-actions">
    <button id="logDownload" type="button"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3v12m-5-5 5 5 5-5M4 16v4h16v-4"/></svg>Download</button>
    <button id="logDelete" class="log-delete" type="button"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 6h18M9 6V3h6v3M6 6l1 15h10l1-15M10 10v7m4-7v7"/></svg>Löschen</button>
  </div></header>
  <div class="log-stats" aria-label="Alle gespeicherten Ereignisse">
    <div class="log-stat"><span>Ereignisse</span><strong id="logTotal">–</strong></div>
    <div class="log-stat"><span>Warnungen</span><strong id="logWarn">–</strong></div>
    <div class="log-stat"><span>Fehler</span><strong id="logError">–</strong></div>
  </div>
  <div class="log-tools">
    <label class="log-search"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="10.5" cy="10.5" r="6.5"/><path d="m16 16 5 5"/></svg><input id="logSearch" type="search" aria-label="Ereignisse durchsuchen" placeholder="Ereignisse durchsuchen …" autocomplete="off"></label>
    <div class="log-filters" role="group" aria-label="Ereignisse filtern">
      <button type="button" data-filter="all" aria-pressed="true">Alle</button><button type="button" data-filter="info" aria-pressed="false">Info</button><button type="button" data-filter="warn" aria-pressed="false">Warnung</button><button type="button" data-filter="error" aria-pressed="false">Fehler</button>
    </div>
  </div>
  <div class="log-meta"><span id="logResult" role="status"></span><span>Neueste zuerst</span></div>
  <p id="logFeedback" role="alert" hidden></p>
  <div class="card log-list" id="logList">
)rawliteral");

    // Read the ring buffer newest-first, stream small batches to limit heap use.
    String batch;
    batch.reserve(2300);
    for (int i = 0; i < LOG_SIZE; ++i) {
        const int idx = (logIndex + LOG_SIZE - 1 - i) % LOG_SIZE;
        const String entry = logbook[idx];
        if (!entry.length()) continue;
        const String separator = " – "; // UTF-8: use byte length, not character count.
        const int sep = entry.indexOf(separator);
        String stamp = sep > 0 ? entry.substring(0, sep) : String("");
        String message = sep > 0 ? entry.substring(sep + separator.length()) : entry;
        const char *level = logLevel(message);
        batch += "<div class='log-item' data-level='";
        batch += level;
        batch += "'><time>";
        batch += logEscape(stamp);
        batch += "</time><span class='log-dot' aria-hidden='true'></span><div>";
        if (strcmp(level, "warn") == 0) batch += "<span class='log-kind'>Warnung</span>";
        else if (strcmp(level, "error") == 0) batch += "<span class='log-kind'>Fehler</span>";
        batch += "<div class='log-message'>";
        batch += logEscape(message);
        batch += "</div></div></div>";
        if (batch.length() >= 1600) { sendHTMLChunk(batch); batch = ""; }
    }
    if (batch.length()) sendHTMLChunk(batch);
    sendHTMLChunk(R"rawliteral(
    <div class="log-empty" id="logEmpty" hidden></div>
  </div>
</section>
<script>
(function(){
  var list=document.getElementById('logList'), input=document.getElementById('logSearch');
  var rows=Array.from(list.querySelectorAll('.log-item')), buttons=Array.from(document.querySelectorAll('.log-filters button'));
  var filter='all', groups=[], previous=null, group=null;
  var total=rows.length,warn=0,error=0;
  rows.forEach(function(row){
    var time=row.querySelector('time'), stamp=time.textContent;
    var match=stamp.match(/^(\d{2}\.\d{2}\.\d{4}) (\d{2}:\d{2})$/);
    var day=match?match[1]:'Ohne Datumsangabe';
    if(day!==previous){
      var heading=document.createElement('h2');heading.className='log-day';heading.textContent=day;
      list.insertBefore(heading,row);group={heading:heading,visible:0};groups.push(group);previous=day;
    }
    row.logGroup=group;
    row.logSearch=(stamp+' '+row.textContent).toLocaleLowerCase('de');
    time.textContent=match?match[2]:(stamp||'–');time.title=stamp;
    if(row.dataset.level==='warn')warn++;
    if(row.dataset.level==='error')error++;
  });
  document.getElementById('logTotal').textContent=total;
  var w=document.getElementById('logWarn'),e=document.getElementById('logError');
  w.textContent=warn;e.textContent=error;
  if(warn)w.classList.add('has-warn');if(error)e.classList.add('has-error');
  function apply(){
    var query=input.value.trim().toLocaleLowerCase('de'),visible=0;
    groups.forEach(function(g){g.visible=0;});
    rows.forEach(function(row){
      var show=(filter==='all'||filter===row.dataset.level)&&row.logSearch.indexOf(query)!==-1;
      row.hidden=!show;if(show){visible++;row.logGroup.visible++;}
    });
    groups.forEach(function(g){g.heading.hidden=!g.visible;});
    var empty=document.getElementById('logEmpty');empty.hidden=visible!==0;
    empty.textContent=total?'Keine passenden Ereignisse.':'Noch keine Einträge vorhanden.';
    document.getElementById('logResult').textContent=visible+' von '+total+' Ereignissen';
  }
  buttons.forEach(function(button){button.addEventListener('click',function(){
    filter=button.dataset.filter;buttons.forEach(function(b){b.setAttribute('aria-pressed',String(b===button));});apply();
  });});
  input.addEventListener('input',apply);apply();
  document.getElementById('logDownload').addEventListener('click',function(){location.href='/log/download';});
  var del=document.getElementById('logDelete'),feedback=document.getElementById('logFeedback');
  del.addEventListener('click',function(){
    if(!confirm('Alle Logeinträge wirklich löschen?'))return;
    del.disabled=true;feedback.hidden=true;
    fetch('/log/clear',{method:'POST'}).then(function(r){
      if(!r.ok)throw new Error('HTTP '+r.status);location.reload();
    }).catch(function(){feedback.textContent='Logbuch konnte nicht gelöscht werden. Bitte erneut versuchen.';feedback.hidden=false;del.disabled=false;});
  });
})();
</script>
)rawliteral");
    sendHTMLChunk(renderFooter());
    sendHTMLEnd();
}

// ==================================================
// RGB FARBE & HELLIGKEIT
// ==================================================
void handleRgb()
{
    String html = renderThemeHead("Lichtfarbe");
    html += R"rawliteral(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>Beleuchtung</h3></div>
<div class="container">
  <div class="card">
    <div class="card-title">Locklicht Farbe</div>

    <!-- Vorschau -->
    <div id="preview" style="width:100%;height:60px;border-radius:12px;margin-bottom:18px;
      background:rgb(%PREV_R%,%PREV_G%,%PREV_B%);transition:background .2s;
      border:1px solid var(--border);"></div>

    <!-- Colorpicker -->
    <div class="form-row">
      <label>Farbe wählen</label>
      <input type="color" id="colorPicker" value="%HEX_COLOR%"
        style="width:100%;height:44px;border:none;border-radius:10px;cursor:pointer;background:none;"
        oninput="onColorPick()">
    </div>

    <!-- Manuelle RGB Eingabe -->
    <div style="display:flex;gap:10px;margin-bottom:14px;">
      <div style="flex:1;">
        <label style="font-size:12px;color:var(--muted);display:block;margin-bottom:4px;">R</label>
        <input type="number" id="rVal" min="0" max="255" value="%R%"
          style="width:100%;padding:8px;background:var(--bg);border:1px solid var(--border);
          border-radius:8px;color:var(--text);font-size:14px;" oninput="onRgbInput()">
      </div>
      <div style="flex:1;">
        <label style="font-size:12px;color:var(--muted);display:block;margin-bottom:4px;">G</label>
        <input type="number" id="gVal" min="0" max="255" value="%G%"
          style="width:100%;padding:8px;background:var(--bg);border:1px solid var(--border);
          border-radius:8px;color:var(--text);font-size:14px;" oninput="onRgbInput()">
      </div>
      <div style="flex:1;">
        <label style="font-size:12px;color:var(--muted);display:block;margin-bottom:4px;">B</label>
        <input type="number" id="bVal" min="0" max="255" value="%B%"
          style="width:100%;padding:8px;background:var(--bg);border:1px solid var(--border);
          border-radius:8px;color:var(--text);font-size:14px;" oninput="onRgbInput()">
      </div>
      <div style="flex:1;">
        <label style="font-size:12px;color:var(--muted);display:block;margin-bottom:4px;">W</label>
        <input type="number" id="wVal" min="0" max="255" value="%W%"
          style="width:100%;padding:8px;background:var(--bg);border:1px solid var(--border);
          border-radius:8px;color:var(--text);font-size:14px;" oninput="onRgbInput()">
      </div>
    </div>

    <!-- Helligkeit -->
    <div class="form-row">
      <label style="display:flex;justify-content:space-between;">
        <span>Helligkeit</span>
        <span id="brLabel">%BR_PCT%%</span>
      </label>
      <input type="range" id="brightness" min="1" max="255" value="%BR%"
        style="width:100%;accent-color:var(--green);margin-top:6px;"
        oninput="onBrInput()">
    </div>

    <!-- Schnellfarben -->
    <div style="margin-top:6px;margin-bottom:16px;">
      <div style="font-size:12px;color:var(--muted);margin-bottom:8px;">Schnellfarben</div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;">
        <button onclick="setColor(255,197,143)" style="width:36px;height:36px;border-radius:8px;border:none;cursor:pointer;background:rgb(255,197,143);" title="Warm-Weiß 2700K"></button>
        <button onclick="setColor(255,255,220)" style="width:36px;height:36px;border-radius:8px;border:none;cursor:pointer;background:rgb(255,255,220);" title="Kalt-Weiß 5000K"></button>
        <button onclick="setColor(255,80,0)"    style="width:36px;height:36px;border-radius:8px;border:none;cursor:pointer;background:rgb(255,80,0);"   title="Orange"></button>
        <button onclick="setColor(255,0,0)"     style="width:36px;height:36px;border-radius:8px;border:none;cursor:pointer;background:rgb(255,0,0);"     title="Rot"></button>
        <button onclick="setColor(0,255,0)"     style="width:36px;height:36px;border-radius:8px;border:none;cursor:pointer;background:rgb(0,255,0);"     title="Grün"></button>
        <button onclick="setColor(0,80,255)"    style="width:36px;height:36px;border-radius:8px;border:none;cursor:pointer;background:rgb(0,80,255);"    title="Blau"></button>
      </div>
    </div>

    <button onclick="saveRgb()" style="width:100%;padding:12px;background:var(--green);
      color:#fff;border:none;border-radius:12px;font-size:15px;font-weight:600;cursor:pointer;">
      💾 Speichern
    </button>
    <div id="saveMsg" style="display:none;color:var(--green);font-size:13px;
      text-align:center;margin-top:10px;">✅ Gespeichert – aktiv beim nächsten Locklicht</div>

    <div style="margin-top:14px;padding:12px;background:var(--bg);border-radius:10px;
      font-size:12px;color:var(--muted);line-height:1.7;">
      💡 Die Farbe gilt für das <strong>Locklicht</strong> (vor Öffnung/Schließung).<br>
      Der Rot-Testmodus bleibt immer rot.
    </div>
    <div class="card" style="margin-top:16px;">
  <div class="card-title">Stalllicht</div>

  <div class="form-row" style="margin-top:10px;">
    <label style="display:flex;align-items:center;gap:10px;font-size:14px;">
      <input type="checkbox" id="stallAutoOff" %STALL_AUTOOFF_CHECKED%
        style="width:18px;height:18px;accent-color:var(--green);">
      Auto-Aus nach Zeit
    </label>
  </div>

  <div id="stallTimerRow" class="form-row" style="%STALL_TIMER_DISPLAY%">
    <label style="display:flex;justify-content:space-between;">
      <span>Dauer</span>
      <span id="stallMinLabel">%STALL_MIN% min</span>
    </label>
    <input type="range" id="stallMinSlider" min="1" max="120" value="%STALL_MIN%"
      style="width:100%;accent-color:var(--green);margin-top:6px;"
      oninput="onStallMin(this.value)">
    <div style="display:flex;justify-content:space-between;font-size:11px;
      color:var(--muted);margin-top:2px;"><span>1 min</span><span>120 min</span></div>
  </div>

  <button onclick="saveStallLight()" style="width:100%;padding:12px;
    background:var(--green);color:#fff;border:none;border-radius:12px;
    font-size:15px;font-weight:600;cursor:pointer;margin-top:8px;">
    💾 Speichern
  </button>
  <div id="stallSaveMsg" style="display:none;color:var(--green);font-size:13px;
    text-align:center;margin-top:10px;">✅ Gespeichert</div>
</div>
  </div>

  <div class="card" style="margin-top:16px;">
    <div class="card-title">Rotlicht Helligkeit</div>
    <div style="display:flex;align-items:center;gap:10px;margin-top:8px;">
      <span style="font-size:13px;color:var(--muted)">Dunkel</span>
      <input type="range" id="redBrightSlider" min="1" max="255" value="%RED_BR%"
        style="flex:1;accent-color:#ef4444;"
        oninput="onRedBrInput(this.value)">
      <span style="font-size:13px;color:var(--muted)">Hell</span>
      <span id="redBrightVal" style="min-width:36px;text-align:right;font-size:13px;">%RED_BR_PCT%%</span>
    </div>
    <div style="font-size:12px;color:var(--muted);margin-top:8px;">
      Wirkt sofort – auch wenn Rotlicht gerade aktiv ist.
    </div>
  </div>
</div>
<style>
.form-row{margin-bottom:14px;}
.form-row label{display:block;font-size:13px;color:var(--muted);margin-bottom:6px;}
.form-row input[type=text],.form-row input[type=number]{
  width:100%;padding:10px 12px;background:var(--bg);border:1px solid var(--border);
  border-radius:10px;color:var(--text);font-size:14px;}
</style>
<script>
function toHex(v){return v.toString(16).padStart(2,'0');}
function fromHex(h){return parseInt(h,16);}
function clamp(v){return Math.max(0,Math.min(255,parseInt(v)||0));}

function updatePreview(){
  const r=clamp(document.getElementById('rVal').value);
  const g=clamp(document.getElementById('gVal').value);
  const b=clamp(document.getElementById('bVal').value);
  document.getElementById('preview').style.background=`rgb(${r},${g},${b})`;
  document.getElementById('colorPicker').value='#'+toHex(r)+toHex(g)+toHex(b);
}
function onColorPick(){
  const hex=document.getElementById('colorPicker').value;
  document.getElementById('rVal').value=fromHex(hex.slice(1,3));
  document.getElementById('gVal').value=fromHex(hex.slice(3,5));
  document.getElementById('bVal').value=fromHex(hex.slice(5,7));
  updatePreview();
  liveSend();
}
function onRgbInput(){updatePreview();liveSend();}
function onBrInput(){
  const v=document.getElementById('brightness').value;
  document.getElementById('brLabel').textContent=Math.round(v/255*100)+'%';
  liveSend();
}
let liveTimer=null;
function liveSend(){
  clearTimeout(liveTimer);
  liveTimer=setTimeout(()=>{
    const r=clamp(document.getElementById('rVal').value);
    const g=clamp(document.getElementById('gVal').value);
    const b=clamp(document.getElementById('bVal').value);
    const br=document.getElementById('brightness').value;
    const w=clamp(document.getElementById('wVal').value);
    fetch('/live-rgb',{method:'POST',body:new URLSearchParams({r,g,b,w,br})});
  },80);
}
function setColor(r,g,b,w=0){
  document.getElementById('rVal').value=r;
  document.getElementById('gVal').value=g;
  document.getElementById('bVal').value=b;
  document.getElementById('wVal').value=w;
  updatePreview();
  liveSend();
}
function saveRgb(){
  const r=clamp(document.getElementById('rVal').value);
  const g=clamp(document.getElementById('gVal').value);
  const b=clamp(document.getElementById('bVal').value);
  const br=document.getElementById('brightness').value;
  const w=clamp(document.getElementById('wVal').value);
  fetch('/save-rgb',{method:'POST',body:new URLSearchParams({r,g,b,w,br})})
    .then(()=>{
      const m=document.getElementById('saveMsg');
      m.style.display='block';
      setTimeout(()=>m.style.display='none',3000);
    });
}
function onRedBrInput(v){
  document.getElementById('redBrightVal').textContent=Math.round(v/255*100)+'%';
  const fd=new FormData();fd.append('v',v);
  fetch('/red-brightness',{method:'POST',body:fd});
}
// Helligkeit Label initial setzen
document.getElementById('brLabel').textContent=
  Math.round(document.getElementById('brightness').value/255*100)+'%';
  function onStallMin(v){
  document.getElementById('stallMinLabel').textContent = v + ' min';
}
document.getElementById('stallAutoOff').addEventListener('change', function(){
  document.getElementById('stallTimerRow').style.display = this.checked ? 'block' : 'none';
});
function saveStallLight(){
  const autooff = document.getElementById('stallAutoOff').checked ? '1' : '0';
  const minutes = document.getElementById('stallMinSlider').value;
  fetch('/save-stalllight',{method:'POST',
    body:new URLSearchParams({autooff, minutes})})
  .then(()=>{
    const m=document.getElementById('stallSaveMsg');
    m.style.display='block';
    setTimeout(()=>m.style.display='none',3000);
  });
}
</script>
)rawliteral";

    html += renderFooter();

    // Hex-Farbe berechnen
    char hex[8];
    snprintf(hex, sizeof(hex), "#%02x%02x%02x", rgbColorR, rgbColorG, rgbColorB);

    html.replace("%R%",       String(rgbColorR));
    html.replace("%W%",       String(rgbColorW));
    html.replace("%G%",       String(rgbColorG));
    html.replace("%B%",       String(rgbColorB));
    html.replace("%BR%",      String(rgbBrightness));
    html.replace("%BR_PCT%",  String((int)(rgbBrightness / 2.55f)));
    html.replace("%HEX_COLOR%", String(hex));
    html.replace("%PREV_R%",  String(rgbColorR));
    html.replace("%RED_BR%",    String(rgbRedBrightness));
    html.replace("%RED_BR_PCT%", String((int)(rgbRedBrightness / 2.55f)));
    html.replace("%PREV_G%",  String(rgbColorG));
    html.replace("%PREV_B%",  String(rgbColorB));
    html.replace("%STALL_AUTOOFF_CHECKED%", stallLightAutoOff ? "checked" : "");
html.replace("%STALL_TIMER_DISPLAY%",   stallLightAutoOff ? "" : "display:none;");
html.replace("%STALL_MIN%",             String(stallLightMinutes));

    sendHTML(html);
}

// ==================================================
// SIMULATION
// ==================================================
void handleSimulation()
{
    String html = renderThemeHead("Simulation");
    html += R"HTML(
<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>Simulation</h3></div>
<div class="container">

  <div class="card" id="simWarning" style="background:#7c2d12;color:white;display:none;">
    ⚠️ Simulation aktiv – bitte nach dem Test zurücksetzen!
  </div>

  <!-- STATUS CARD -->
  <div class="card">
    <div class="card-title">Simulationsstatus</div>
    <div id="simTime" style="font-size:2em;font-weight:700;text-align:center;padding:8px 0;">--:--</div>
    <div id="simDate" style="text-align:center;color:var(--muted);font-size:13px;">--.--.----</div>
    <div id="simBadge" style="text-align:center;margin-top:8px;"></div>
    <div style="margin-top:12px;display:grid;grid-template-columns:1fr 1fr;gap:8px;font-size:13px;">
      <div style="background:var(--bg);padding:8px;border-radius:10px;">
        💡 Lux: <b id="simLuxVal">--</b>
      </div>
      <div style="background:var(--bg);padding:8px;border-radius:10px;">
        🚪 Klappe: <b id="simDoor">--</b>
      </div>
      <div style="background:var(--bg);padding:8px;border-radius:10px;">
        🔆 Locklicht: <b id="simLight">--</b>
      </div>
      <div style="background:var(--bg);padding:8px;border-radius:10px;">
        ⚙️ Automatik: <b id="simAuto">--</b>
      </div>
    </div>
  </div>

  <!-- ZEIT OFFSET -->
  <div class="card">
    <div class="card-title">Zeitoffset</div>
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">
      <div><label>Stunden</label><input type="number" id="offHours" min="-23" max="23" value="0"></div>
      <div><label>Minuten</label><input type="number" id="offMinutes" min="-59" max="59" value="0"></div>
    </div>
    <button class="btn-open" onclick="applyOffset()" style="margin-top:10px;">✅ Anwenden</button>
    <button onclick="resetOffset()" style="background:var(--muted);margin-top:6px;">🔄 Echtzeit</button>
    <div class="card-title" style="margin-top:14px;">Schnellauswahl</div>
    <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;margin-top:6px;">
      <button class="btn-open"  style="padding:8px;font-size:13px;" onclick="setTime(6,0)">06:00</button>
      <button class="btn-open"  style="padding:8px;font-size:13px;" onclick="setTime(7,45)">07:45</button>
      <button class="btn-open"  style="padding:8px;font-size:13px;" onclick="setTime(8,0)">08:00</button>
      <button class="btn-close" style="padding:8px;font-size:13px;" onclick="setTime(17,0)">17:00</button>
      <button class="btn-close" style="padding:8px;font-size:13px;" onclick="setTime(18,0)">18:00</button>
      <button class="btn-close" style="padding:8px;font-size:13px;" onclick="setTime(19,0)">19:00</button>
    </div>
  </div>

  <!-- LUX SIMULATION -->
  <div class="card">
    <div class="card-title">Helligkeits-Simulation</div>
    <label>Fixer Lux-Wert (Override)</label>
    <div style="display:flex;gap:8px;">
      <input type="number" id="luxFixed" min="0" max="120000" placeholder="z.B. 50" style="flex:1;">
      <button class="btn-open" style="width:auto;padding:8px 14px;" onclick="setLux()">Setzen</button>
    </div>
    <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;margin-top:10px;">
      <button style="background:#1e3a5f;color:white;padding:8px;font-size:12px;border-radius:10px;border:none;" onclick="setLuxVal(0)">0 lx<br><span style="opacity:.7">Nacht</span></button>
      <button style="background:#2d4a1e;color:white;padding:8px;font-size:12px;border-radius:10px;border:none;" onclick="setLuxVal(5)">5 lx<br><span style="opacity:.7">Dämmerung</span></button>
      <button style="background:#4a3a1e;color:white;padding:8px;font-size:12px;border-radius:10px;border:none;" onclick="setLuxVal(15)">15 lx<br><span style="opacity:.7">Schwelle</span></button>
      <button style="background:#4a4a1e;color:white;padding:8px;font-size:12px;border-radius:10px;border:none;" onclick="setLuxVal(50)">50 lx<br><span style="opacity:.7">Morgen</span></button>
      <button style="background:#3a4a1e;color:white;padding:8px;font-size:12px;border-radius:10px;border:none;" onclick="setLuxVal(200)">200 lx<br><span style="opacity:.7">Hell</span></button>
      <button style="background:#1e4a2d;color:white;padding:8px;font-size:12px;border-radius:10px;border:none;" onclick="setLuxVal(1000)">1000 lx<br><span style="opacity:.7">Sonne</span></button>
    </div>
    <button onclick="clearLux()" style="background:var(--muted);margin-top:10px;">❌ Lux-Override deaktivieren</button>

    <div class="card-title" style="margin-top:16px;">Lux-Kurve simulieren</div>
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:6px;">
      <div><label>Start (lx)</label><input type="number" id="luxStart" value="300" min="0" max="120000"></div>
      <div><label>Ende (lx)</label><input type="number" id="luxEnd" value="0" min="0" max="120000"></div>
      <div><label>Dauer (Min)</label><input type="number" id="luxDur" value="20" min="1" max="120"></div>
    </div>
    <button class="btn-close" onclick="startCurve()" style="margin-top:10px;">▶️ Kurve starten</button>
    <button onclick="stopCurve()" style="background:var(--muted);margin-top:6px;">⏹ Kurve stoppen</button>
    <div id="curveStatus" style="font-size:12px;color:var(--muted);margin-top:6px;"></div>
  </div>

  <!-- ALLES ZURÜCKSETZEN -->
  <div class="card">
    <button class="danger" onclick="resetAll()">🔄 Alles zurücksetzen (Echtzeit + echter Sensor)</button>
  </div>


</div>

<script>
var realHour = 0, realMin = 0;

async function loadStatus(){
  const d = await fetch('/simulation-status',{cache:'no-store'}).then(r=>r.json());
  document.getElementById('simTime').textContent = d.simTime;
  document.getElementById('simDate').textContent = d.simDate;
  realHour = d.realHour; realMin = d.realMin;
  const anyActive = d.simActive || d.luxOverride || d.curveActive;
  document.getElementById('simWarning').style.display = anyActive ? 'block' : 'none';
  const badge = document.getElementById('simBadge');
  let parts = [];
  if(d.simActive)    parts.push('⏱ Zeit +'+d.offsetH+'h'+d.offsetM+'m');
  if(d.luxOverride)  parts.push('💡 Lux-Override: '+d.luxOverrideVal+' lx');
  if(d.curveActive)  parts.push('📉 Kurve läuft: '+d.curveLux+' lx');
  badge.innerHTML = parts.length
    ? parts.map(p=>"<span class='badge open' style='margin:2px;display:inline-block;'>"+p+"</span>").join('')
    : "<span class='badge closed'>Echtzeit / echter Sensor</span>";
  document.getElementById('simLuxVal').textContent = isFinite(d.lux) ? d.lux.toFixed(1)+' lx' : 'n/a';
  document.getElementById('simDoor').textContent   = d.door;
  document.getElementById('simLight').textContent  = d.lightState;
  document.getElementById('simAuto').textContent   = d.automatik;
  if(d.curveActive){
    const pct = Math.round((d.curveElapsed/d.curveDuration)*100);
    document.getElementById('curveStatus').textContent = '⏱ '+pct+'% ('+Math.round(d.curveElapsed/60)+' / '+Math.round(d.curveDuration/60)+' min)';
  } else {
    document.getElementById('curveStatus').textContent = '';
  }
}

async function applyOffset(){
  const h=parseInt(document.getElementById('offHours').value)||0;
  const m=parseInt(document.getElementById('offMinutes').value)||0;
  await fetch('/simulation-set?h='+h+'&m='+m);
  loadStatus();
}
async function resetOffset(){
  document.getElementById('offHours').value=0; document.getElementById('offMinutes').value=0;
  await fetch('/simulation-set?h=0&m=0'); loadStatus();
}
function setTime(th,tm){
  const diff=(th*60+tm)-(realHour*60+realMin);
  document.getElementById('offHours').value=Math.trunc(diff/60);
  document.getElementById('offMinutes').value=diff%60;
  applyOffset();
}
function setLuxVal(v){ document.getElementById('luxFixed').value=v; setLux(); }
async function setLux(){
  const v=parseFloat(document.getElementById('luxFixed').value)||0;
  await fetch('/simulation-lux?action=set&lux='+v); loadStatus();
}
async function clearLux(){ await fetch('/simulation-lux?action=clear'); loadStatus(); }
async function startCurve(){
  const s=parseFloat(document.getElementById('luxStart').value)||300;
  const e=parseFloat(document.getElementById('luxEnd').value)||0;
  const d=parseInt(document.getElementById('luxDur').value)||20;
  await fetch('/test/forecast/start?start='+s+'&end='+e+'&dur='+d); loadStatus();
}
async function stopCurve(){ await fetch('/test/forecast/stop'); clearLux(); loadStatus(); }
async function resetAll(){
  await fetch('/simulation-set?h=0&m=0');
  await fetch('/simulation-lux?action=clear');
  await fetch('/test/forecast/stop');
  loadStatus();
}

loadStatus();
setInterval(loadStatus, 4000);
</script>
)HTML";
    html += renderFooter();
    sendHTML(html);
}


void handleSimulationStatus()
{
    DateTime sim  = nowRTC();
    DateTime real = rtcOk ? rtc.now() : DateTime(2000,1,1,8,0,0);

    char simTimeBuf[6], simDateBuf[12];
    snprintf(simTimeBuf, sizeof(simTimeBuf), "%02d:%02d", sim.hour(), sim.minute());
    snprintf(simDateBuf, sizeof(simDateBuf), "%02d.%02d.%04d", sim.day(), sim.month(), sim.year());

    long off  = simGetOffsetSeconds();
    int  offH = (int)(off / 3600L);
    int  offM = (int)((off % 3600L) / 60L);

    // Kurven-Fortschritt
    bool  curveActive   = forecastTestMode;
    float curveLux      = 0;
    float curveElapsed  = 0;
    float curveDuration = testDurationMin * 60.0f;
    if (curveActive) {
        curveElapsed = (millis() - testStartMillis) / 1000.0f;
        float progress = constrain(curveElapsed / curveDuration, 0.0f, 1.0f);
        curveLux = testLuxStart + (testLuxEnd - testLuxStart) * progress;
    }

    String autoStr;
    if      (openMode == "light" && closeMode == "light") autoStr = "Lichtautomatik";
    else if (openMode == "time"  && closeMode == "time")  autoStr = "Zeitautomatik";
    else                                                   autoStr = "Mischbetrieb";

    JsonDocument doc;
    doc["simTime"]       = simTimeBuf;
    doc["simDate"]       = simDateBuf;
    doc["simActive"]     = simIsActive();
    doc["offsetH"]       = offH;
    doc["offsetM"]       = offM;
    doc["realHour"]      = real.hour();
    doc["realMin"]       = real.minute();
    doc["lux"]           = isfinite(lux) ? lux : -1;
    doc["luxOverride"]   = simLuxIsActive();
    doc["luxOverrideVal"]= simLuxIsActive() ? simLuxGetValue() : 0;
    doc["curveActive"]   = curveActive;
    doc["curveLux"]      = curveActive ? curveLux : 0;
    doc["curveElapsed"]  = curveElapsed;
    doc["curveDuration"] = curveDuration;
    doc["door"]          = doorOpen ? "Offen" : "Geschlossen";
    doc["lightState"]    = lightActive ? "An" : "Aus";
    doc["automatik"]     = autoStr;
    String out; serializeJson(doc, out);
    sendJSON(out);
}

void handleSimulationSet()
{
    int h = server.arg("h").toInt();
    int m = server.arg("m").toInt();
    simSetOffset(h, m);
    if (h == 0 && m == 0)
        addLog("🕐 Simulations-Offset zurückgesetzt");
    else
        addLog("🕐 Simulations-Offset: " + String(h) + "h " + String(m) + "min");
    sendPlain("OK");
}
