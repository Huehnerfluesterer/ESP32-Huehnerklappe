#include "web.h"
#include "../storage.h"
#include "../door.h"
#include "../logic.h"
#include "../motor.h"
#include "../light.h"
#include "../lux.h"
#include "../system.h"
#include "../logger.h"
#include "../bme.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <RTClib.h>

extern const char   *FW_VERSION;

// ==================================================
// STARTSEITE
// ==================================================
void handleRoot()
{
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="de" data-theme="%THEME%">
<head>
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<link rel="apple-touch-icon" href="/icon-192.png">
<link rel="manifest" href="/manifest.json">
<meta name="theme-color" content="#4CAF50">
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>Hühnerklappe</title>
<style>
:root { --bg:#f4f6f9; --card:#ffffff; --text:#1f2937; --muted:#6b7280; --green:#22c55e; --red:#ef4444; --orange:#f59e0b; --accent:#16a34a; --radius:18px; }
@media (prefers-color-scheme: dark) { :root[data-theme="auto"] { --bg:#0f172a; --card:#1e293b; --text:#f1f5f9; --muted:#94a3b8; } }
:root[data-theme="dark"]  { --bg:#0f172a; --card:#1e293b; --text:#f1f5f9; --muted:#94a3b8; }
:root[data-theme="light"] { --bg:#f4f6f9; --card:#ffffff; --text:#1f2937; --muted:#6b7280; }
*,*::before,*::after { touch-action:manipulation; -webkit-tap-highlight-color:rgba(0,0,0,0.1); }
body { margin:0; font-family:system-ui,-apple-system,BlinkMacSystemFont,sans-serif; background:var(--bg); color:var(--text); -webkit-font-smoothing:antialiased; -webkit-text-size-adjust:100%; }
.header { padding:28px 20px 20px; text-align:center; font-size:20px; font-weight:700; }
.datetime { font-size:15px; color:var(--muted); margin-top:6px; }
.weather  { font-size:14px; color:var(--muted); margin-top:4px; letter-spacing:0.3px; }
.container { max-width:430px; margin:auto; padding:10px 16px 110px; }
.card { background:var(--card); border-radius:var(--radius); padding:18px; margin-bottom:16px; box-shadow:0 6px 18px rgba(0,0,0,0.06),0 2px 6px rgba(0,0,0,0.04); }
.card-title { font-size:16px; font-weight:600; margin-bottom:14px; }
.badge { padding:6px 16px; border-radius:999px; font-weight:600; font-size:14px; }
.open   { background:rgba(34,197,94,0.15); color:var(--green); }
.closed { background:rgba(239,68,68,0.15);  color:var(--red); }
.status-row { display:flex; justify-content:space-between; margin-bottom:10px; font-size:15px; }
.status-row .label { color:var(--muted); }
button { border:none; border-radius:14px; padding:14px; font-size:17px; font-weight:600; cursor:pointer; }
button:active { opacity:0.7; transform:scale(0.98); }
a      { touch-action:manipulation; }
.btn-open  { width:100%; background:var(--green);  color:white; }
.btn-close { width:100%; background:var(--red);    color:white; }
.btn-stop  { width:100%; background:var(--orange); color:white; }
.light-row { display:flex; justify-content:space-between; gap:12px; }
.light-btn { flex:1; height:56px; border-radius:16px; font-size:20px; background:var(--card); box-shadow:inset 0 1px 3px rgba(0,0,0,0.05),0 4px 12px rgba(0,0,0,0.08); }
.light-btn.on { background:var(--green); color:white; box-shadow:0 0 10px rgba(34,197,94,0.6); }
.next-section { font-size:14px; color:var(--muted); line-height:1.4; margin-top:6px; padding:10px 12px; background:var(--bg); border-radius:12px; }
.next-section .next-title { font-size:12px; text-transform:uppercase; letter-spacing:0.5px; margin-bottom:4px; }
.next-section .next-value-full { font-size:15px; font-weight:600; color:var(--text); }
.sys-ok, .sys-error { width:30px; height:30px; border-radius:50%; display:inline-flex; align-items:center; justify-content:center; font-size:16px; }
.sys-ok    { background:rgba(34,197,94,0.15); color:var(--green); }
.sys-error { background:rgba(239,68,68,0.15); color:var(--red); }
nav { position:fixed; bottom:18px; left:50%; transform:translateX(-50%); width:100%; max-width:430px; background:var(--card); border-radius:22px; box-shadow:0 10px 25px rgba(0,0,0,0.15); display:flex; padding:0; padding-bottom:env(safe-area-inset-bottom); }
nav a { flex:1; text-align:center; text-decoration:none; color:var(--muted); font-size:13px; font-weight:600; padding:12px 0; -webkit-tap-highlight-color:rgba(0,0,0,0.1); }
.card-header { display:flex; align-items:center; justify-content:space-between; margin-bottom:10px; }
.sys-link { text-decoration:none; }
/* Einfachmodus: blendet "Einstellungen" und "Erweitert" aus. Einstellung lebt im localStorage des Browsers (pro Geraet). */
:root.simple-mode nav a[href="/settings"],
:root.simple-mode nav a[href="/advanced"] { display:none; }
/* iOS-Style Schiebeschalter */
.toggle-row { display:flex; align-items:center; justify-content:space-between; }
.toggle-label { font-size:14px; color:var(--muted); }
.toggle { position:relative; display:inline-block; width:48px; height:28px; }
.toggle input { opacity:0; width:0; height:0; }
.toggle-slider { position:absolute; cursor:pointer; inset:0; background:#ccc; border-radius:28px; transition:0.2s; }
.toggle-slider:before { position:absolute; content:""; height:22px; width:22px; left:3px; top:3px; background:white; border-radius:50%; transition:0.2s; box-shadow:0 1px 3px rgba(0,0,0,0.3); }
.toggle input:checked + .toggle-slider { background:var(--green); }
.toggle input:checked + .toggle-slider:before { transform:translateX(20px); }
</style>
<script>
// Frueh ausfuehren BEVOR <body> rendert, damit der Einfachmodus ohne Flackern wirkt.
(function(){ try { if (localStorage.getItem('simpleMode')==='1') document.documentElement.classList.add('simple-mode'); } catch(e){} })();
let inflight = false;
function tFetch(url,opts){const c=new AbortController();const t=setTimeout(()=>c.abort(),4000);opts=Object.assign({signal:c.signal},opts||{});return fetch(url,opts).finally(()=>clearTimeout(t));}
async function debounceAction(btn,fn){ if(!btn)return; btn.disabled=true; try{await fn();}finally{setTimeout(()=>btn.disabled=false,350);} }
async function toggleLockLight(){ const b=document.getElementById('lockLightBtn'); await debounceAction(b,async()=>{await tFetch('/light',{cache:'no-store'});await update();}); }
async function toggleStallLight(){ const b=document.getElementById('stallLightBtn'); await debounceAction(b,async()=>{await tFetch('/stalllight',{cache:'no-store'});await update();}); }
async function toggleDoor(){ const b=document.getElementById('doorBtn'); await debounceAction(b,async()=>{await tFetch('/door',{cache:'no-store'});await update();}); }
async function toggleDoor2(){ const b=document.getElementById('door2Btn'); await debounceAction(b,async()=>{await tFetch('/door2',{cache:'no-store'});await update();}); }
async function clearOverride(){await tFetch('/clear-override',{method:'POST'});await update();}
async function toggleRGB(){ const b=document.getElementById('rgbBtn'); await debounceAction(b,async()=>{await tFetch('/rgbred',{cache:'no-store'});await update();}); }
async function setRedBright(v){document.getElementById('redBrightVal').innerText=v;const fd=new FormData();fd.append('v',v);await tFetch('/red-brightness',{method:'POST',body:fd});}
// Einfachmodus an/aus: speichert nur im localStorage, kein Server-Roundtrip
function toggleSimpleMode(){
  const t = document.getElementById('simpleModeToggle');
  const on = t && t.checked;
  try { localStorage.setItem('simpleMode', on ? '1' : '0'); } catch(e){}
  document.documentElement.classList.toggle('simple-mode', !!on);
}
function syncSimpleModeToggle(){
  const t = document.getElementById('simpleModeToggle'); if(!t) return;
  try { t.checked = (localStorage.getItem('simpleMode')==='1'); } catch(e){}
}
function setDoorButton(label,cls){ const b=document.getElementById('doorBtn'); if(!b)return; b.textContent=label; b.classList.remove('btn-open','btn-close','btn-stop'); b.classList.add(cls); }
async function update(){
  if(inflight)return; inflight=true;
  try{
    const r=await tFetch('/status',{cache:'no-store'}); const d=await r.json();
    var e;
    e=document.getElementById('date');      if(e) e.innerText=d.date||'-';
    e=document.getElementById('time');      if(e) e.innerText=d.time||'--:--';
    e=document.getElementById('weather');   if(e){if(d.bmeOk){e.textContent='\u{1F321} '+d.bmeTemp+'\u00B0C  \u{1F4A7}'+d.bmeHumidity+'%  \u{1F32C} '+d.bmePressure+' hPa';e.style.display='block';}else{e.style.display='none';}}
    e=document.getElementById('door');      if(e){e.innerText=d.door;e.className='badge '+(d.door==='Offen'?'open':'closed');}
    var moving=(d.moving==='1'),isOpen=(d.door==='Offen');
    var pct=d.doorPct!==undefined?d.doorPct:(isOpen?100:0);
    e=document.getElementById('doorBarWrap'); if(e) e.style.display=moving?'block':'none';
    e=document.getElementById('doorBar');     if(e) e.style.width=pct+'%';
    e=document.getElementById('doorPct');     if(e) e.textContent=pct;
    if(moving)      setDoorButton('Stopp','btn-stop');
    else if(isOpen) setDoorButton('Schließen','btn-close');
    else            setDoorButton('Öffnen','btn-open');
    // Klappe 2
    e=document.getElementById('door2'); if(e){e.innerText=d.door2||'---';e.className='badge '+(d.door2==='Offen'?'open':'closed');}
    var moving2=(d.moving2==='1'),isOpen2=(d.door2==='Offen');
    var b2=document.getElementById('door2Btn');
    if(b2){
      if(moving2){b2.textContent='Türe Stopp';b2.classList.remove('btn-open','btn-close');b2.classList.add('btn-stop');}
      else if(isOpen2){b2.textContent='Türe Schließen';b2.classList.remove('btn-open','btn-stop');b2.classList.add('btn-close');}
      else{b2.textContent='Türe Öffnen';b2.classList.remove('btn-close','btn-stop');b2.classList.add('btn-open');}
    }
    e=document.getElementById('automatik');  if(e) e.innerText=d.automatik||'---';
    e=document.getElementById('closeWindow');
    if(e&&d.closeWindowActive!==undefined){
      if(d.closeWindowActive){e.innerText='\u2705 Aktiv ('+d.closeWindowStart+':00\u2013'+d.closeWindowEnd+':00 Uhr)';e.style.color='var(--green)';}
      else{e.innerText='\u23F3 Gesperrt \u2013 erlaubt ab '+d.closeWindowStart+':00 Uhr';e.style.color='#e67e22';}
    }
    e=document.getElementById('overrideRow');
    if(e){
      if(d.overrideSec&&d.overrideSec>0){e.style.display='flex';var m=Math.floor(d.overrideSec/60),s=d.overrideSec%60;var ou=document.getElementById('overrideUntil');if(ou)ou.innerText='noch '+m+'m '+s+'s';}
      else{e.style.display='none';}
    }
    e=document.getElementById('next');       if(e) e.innerText=d.next||'---';
    e=document.getElementById('light');      if(e) e.innerText=d.light||'---';
    var sr=document.getElementById('statsRow'),st=document.getElementById('statsText');
    if(sr&&st&&d.statOpen!==undefined){st.textContent=d.statOpen+'\u00D7 ge\u00F6ffnet \u00B7 '+d.statClose+'\u00D7 geschlossen \u00B7 offen '+d.statDuration;sr.style.display='flex';}
    e=document.getElementById('sysStatus'); if(e){if(d.sysError==='1'){e.innerHTML='\u2716';e.className='sys-error';}else{e.innerHTML='\u2714';e.className='sys-ok';}}
    e=document.getElementById('lightState'); if(e){e.innerText=d.lightState;e.className=(d.lightState==='An')?'badge open':'badge closed';}
    e=document.getElementById('stallLight'); if(e&&d.stallLight){e.innerText=d.stallLight;e.className='badge '+(d.stallLight==='An'?'open':'closed');}
    e=document.getElementById('rgbred');     if(e&&d.rgbred){e.innerText=d.rgbred;e.className='badge '+(d.rgbred==='An'?'open':'closed');}
    e=document.getElementById('lockLightBtn');  if(e) e.classList.toggle('on',d.lightState==='An');
    e=document.getElementById('stallLightBtn'); if(e) e.classList.toggle('on',d.stallLight==='An');
    e=document.getElementById('rgbBtn');        if(e) e.classList.toggle('on',d.rgbred==='An');
  }catch(ex){}finally{inflight=false;}
}
document.addEventListener('visibilitychange',()=>{if(document.visibilityState==='visible')update();});
// setTimeout(0) = update() läuft NACH dem DOM-Aufbau (auch nach document.write)
setTimeout(function(){syncSimpleModeToggle();update();setInterval(update,5000);},0);
// SPA-Navigation – spaInflight verhindert konkurrierende Fetches.
// Simple-Mode wird NACH document.write() explizit gesetzt/entfernt (kein HTML-Patching).
var spaInflight=false;
function applySimpleModeClass(){
  try{
    var on = localStorage.getItem('simpleMode')==='1';
    if(on) document.documentElement.classList.add('simple-mode');
    else document.documentElement.classList.remove('simple-mode');
    // Schalter setzen, sobald das DOM fertig geparst ist. Direkt nach document.write()
    // existiert das Element evtl. noch nicht -> verzoegert + mehrfach versuchen.
    var tries=0;
    (function setToggle(){
      var t=document.getElementById('simpleModeToggle');
      if(t){ t.checked=on; return; }
      if(tries++<10) setTimeout(setToggle,30);
    })();
  }catch(e){}
}
document.addEventListener('click',function(e){
  var a=e.target.closest('a[href^="/"]');
  if(!a||a.getAttribute('onclick'))return;
  e.preventDefault();
  if(spaInflight)return;
  spaInflight=true;
  var url=a.getAttribute('href');
  var c=document.querySelector('.container');
  if(c)c.style.opacity='0.4';
  fetch(url,{cache:'no-store'}).then(function(r){return r.text();}).then(function(h){
    document.open();document.write(h);document.close();
    applySimpleModeClass();
    if(history.pushState)history.pushState({},'',url);
  }).catch(function(){location.href=url;}).finally(function(){spaInflight=false;});
});
window.addEventListener('popstate',function(){location.reload();});
</script>
</head>
<body>
<div class="header"><h3><img src="/icon192" style="width:32px;height:32px;border-radius:50%;vertical-align:middle;margin-right:8px;"> Hühnerklappe</h3><div class="datetime"><span id="date">---</span> · <span id="time">--:--</span></div><div id="weather" class="weather" style="display:none;"></div></div>
<div class="container">
  <div class="card">
    <div class="card-header">
      <h3 class="card-title">Türstatus</h3>
      <a href="/systemtest" id="sysStatusLink" class="sys-link"><span id="sysStatus" class="sys-ok">✔</span></a>
    </div>
    <div class="status-row"><span class="label">Stallklappe:</span>   <span id="door"       class="badge closed">---</span></div>
    <div id="doorBarWrap" style="margin:4px 0 8px;display:none;">
      <div style="background:var(--border);border-radius:6px;height:8px;overflow:hidden;">
        <div id="doorBar" style="height:8px;background:var(--green);border-radius:6px;width:0%;transition:width 0.5s;"></div>
      </div>
      <div style="font-size:11px;color:var(--muted);text-align:right;margin-top:2px;"><span id="doorPct">0</span>%</div>
    </div>
    <div class="status-row"><span class="label">Türe</span>     <span id="door2"      class="badge closed">---</span></div>
    <div class="status-row"><span class="label">Locklicht:</span>      <span id="lightState" class="badge closed">---</span></div>
    <div class="status-row"><span class="label">Stalllicht:</span>     <span id="stallLight" class="badge closed">---</span></div>
    <div class="status-row"><span class="label">RGB Test:</span>    <span id="rgbred"  class="badge closed">---</span></div>
    <div class="status-row"><span class="label">Betriebsart:</span>    <span id="automatik">---</span></div>
    <div class="status-row"><span class="label">Schließfenster:</span> <span id="closeWindow" style="font-size:13px;">---</span></div>
    <div class="status-row" id="overrideRow" style="display:none;"><span class="label" style="color:#e67e22;">⏸ Automatik pausiert:</span> <span id="overrideUntil" style="color:#e67e22;font-size:13px;">---</span>&nbsp;<button onclick="clearOverride()" style="font-size:11px;padding:2px 8px;border:1px solid #e67e22;border-radius:6px;background:none;color:#e67e22;cursor:pointer;">Freigeben</button></div>
    <div class="status-row"><span class="label">Helligkeit:</span>     <span id="light">---</span></div>
    <div class="status-row" id="statsRow" style="display:none;"><span class="label">Heute:</span><span id="statsText" style="font-size:12px;color:var(--muted);">---</span></div>
    <div class="next-section"><div class="next-title">⏭ Nächste Aktion</div><div id="next" class="next-value-full">---</div></div>
  </div>
  <div class="card">
    <div class="light-row">
      <button type="button" id="lockLightBtn"  class="light-btn" onclick="toggleLockLight()"  title="Locklicht">🔆</button>
      <button type="button" id="stallLightBtn" class="light-btn" onclick="toggleStallLight()" title="Stalllicht">💡</button>
      <button type="button" id="rgbBtn"     class="light-btn" onclick="toggleRGB()"     title="RGB Test">🔴</button>
    </div>
    <hr>
    <button type="button" id="doorBtn" class="btn-open" onclick="toggleDoor()">Öffnen</button>
    <button type="button" id="door2Btn" class="btn-open" onclick="toggleDoor2()" style="margin-top:8px;">Türe Öffnen</button>
  </div>
  <div class="card" style="padding:14px 18px;">
    <div class="toggle-row">
      <span class="toggle-label">Einfachmodus</span>
      <label class="toggle">
        <input type="checkbox" id="simpleModeToggle" onchange="toggleSimpleMode()">
        <span class="toggle-slider"></span>
      </label>
    </div>
  </div>
</div>
<nav>
  <a href="/">🏠<br>Start</a>
  <a href="/settings">⚙️<br>Einstellungen</a>
  <a href="/advanced">🔧<br>Erweitert</a>
</nav>
</body></html>
)rawliteral";

    html.replace("%THEME%", uiTheme);
    sendHTML(html);
}

// ==================================================
// STATUS API
// ==================================================
void handleStatus()
{
    updateSystemHealth();
    DateTime nowDT  = nowRTC();
    bool timeValid  = rtcOk || (nowDT.year() > 2000);
    String dateStr  = timeValid ? (String(nowDT.day()) + "." + String(nowDT.month()) + "." + String(nowDT.year())) : "-";

    String next;
    if (!doorOpen)
        next = (openMode == "time") ? "Öffnet um " + openTime
                                    : "Öffnet automatisch bei zunehmendem Licht (≈ " + String(openLightThreshold) + " lx)";
    else
        next = (closeMode == "time") ? "Schließt um " + closeTime
                                     : "Schließt automatisch bei abnehmendem Licht (≈ " + String(closeLightThreshold) + " lx)";

    String automatik;
    if      (openMode == "light" && closeMode == "light") automatik = "🌞 Lichtautomatik aktiv";
    else if (openMode == "time"  && closeMode == "time")  automatik = "⏰ Zeitautomatik aktiv";
    else                                                   automatik = "🔁 Mischbetrieb";

    JsonDocument doc;
    doc["time"]          = timeValid ? nowDT.timestamp(DateTime::TIMESTAMP_TIME) : "--:--:--";
    doc["date"]          = dateStr;
    doc["door"]          = doorOpen ? "Offen" : "Geschlossen";
    doc["moving"]        = (motorState != MOTOR_STOPPED) ? "1" : "0";
    doc["doorBool"]      = doorOpen ? "1" : "0";

    // Türposition in %
    int doorPct = doorOpen ? 100 : 0;
    if (motorState == MOTOR_OPENING && openPosition > 0) {
        unsigned long elapsed = millis() - motorStartedAt;
        doorPct = (int)constrain((long)elapsed * 100 / openPosition, 0, 99);
    } else if (motorState == MOTOR_CLOSING && closePosition > 0) {
        unsigned long elapsed = millis() - motorStartedAt;
        doorPct = (int)constrain(100 - (long)elapsed * 100 / closePosition, 1, 100);
    }
    doc["doorPct"] = doorPct;
    doc["automatik"]         = automatik;
    doc["closeWindowActive"]  = (nowDT.hour() >= CLOSE_WINDOW_START_H && nowDT.hour() <= CLOSE_WINDOW_END_H);
    doc["closeWindowStart"]   = CLOSE_WINDOW_START_H;
    doc["closeWindowEnd"]     = CLOSE_WINDOW_END_H;
    unsigned long nowMs2 = millis();
    doc["overrideSec"] = (manualOverrideUntil > 0 && (long)(manualOverrideUntil - nowMs2) > 0) ? (int)((manualOverrideUntil - nowMs2) / 1000) : 0;
    doc["next"]          = next;
    doc["light"]         = (isfinite(lux) && lux >= 0.0f) ? String(lux, 1) + " lx" : "n/a";
    doc["lightFallback"] = (!lightAutomationAvailable && (openMode == "light" || closeMode == "light")) ? "1" : "0";
    doc["lightState"]    = lightActive ? "An" : "Aus";
    doc["stallLight"]    = stallLightActive ? "An" : "Aus";
    doc["manualLight"]   = manualLightActive ? "1" : "0";
    doc["learning"]      = learningActive ? "ja" : "nein";
    doc["fw"]            = FW_VERSION;
    doc["sysError"]      = systemError() ? "1" : "0";

    // Tages-Statistik
    doc["statOpen"]      = statOpenCount;
    doc["statClose"]     = statCloseCount;
    unsigned long openMin = statOpenDurationMs / 60000UL;
    doc["statDuration"]  = String(openMin) + " min";
    doc["rgbred"]     = rgbRedActive ? "An" : "Aus";
    // Klappe 2
    doc["door2"]     = door2Open ? "Offen" : "Geschlossen";
    doc["moving2"]   = (motor2State != MOTOR_STOPPED) ? "1" : "0";
    doc["door2Bool"] = door2Open ? "1" : "0";

    doc["bmeOk"]      = bmeOk;
    if (bmeOk) {
        doc["bmeTemp"]     = String(bmeTemp,     1);
        doc["bmeHumidity"] = String(bmeHumidity, 1);
        doc["bmePressure"] = String(bmePressure, 1);
    }

    String out; serializeJson(doc, out);
    sendJSON(out);
}