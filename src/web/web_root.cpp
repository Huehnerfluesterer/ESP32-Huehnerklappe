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
#include "../climate.h"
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
<meta name="theme-color" content="#626e43">
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>CoopTronic</title>
<style>
:root { color-scheme:light; --bg:#eef0eb; --card:#fff; --text:#202b25; --muted:#65716a; --green:#17483c; --red:#b83f3f; --orange:#ac641d; --accent:#17483c; --radius:16px; --border:#dde2dc; --soft:#e3ece5; --surface:#f3f5f0; --brand:#153e34; --on-brand:#fff; --blue:#326b90; }
@media(prefers-color-scheme:dark){:root[data-theme="auto"]{color-scheme:dark;--bg:#14221e;--card:#20332c;--text:#edf4ee;--muted:#b1c1b6;--green:#9ac9af;--red:#ff9696;--orange:#efb775;--accent:#9ac9af;--border:#3b5045;--soft:#304b3e;--surface:#293d34;--brand:#102e25;--on-brand:#fff;}}
:root[data-theme="dark"]{color-scheme:dark;--bg:#14221e;--card:#20332c;--text:#edf4ee;--muted:#b1c1b6;--green:#9ac9af;--red:#ff9696;--orange:#efb775;--accent:#9ac9af;--border:#3b5045;--soft:#304b3e;--surface:#293d34;--brand:#102e25;--on-brand:#fff;}
*,*::before,*::after{box-sizing:border-box;touch-action:manipulation;-webkit-tap-highlight-color:transparent;}
body{margin:0;font-family:system-ui,-apple-system,BlinkMacSystemFont,sans-serif;background:var(--bg);color:var(--text);-webkit-font-smoothing:antialiased;-webkit-text-size-adjust:100%;}
.brand{background:var(--brand);color:white;padding:calc(16px + env(safe-area-inset-top)) 18px 27px;position:relative;}
.brand-inner{max-width:480px;margin:auto;display:flex;align-items:center;gap:11px;}
.brand-icon{width:40px;height:40px;object-fit:cover;border-radius:11px;background:white;}
.brand-name{font-size:20px;font-weight:750;letter-spacing:-.45px;line-height:1.1;}
.brand-sub{font-size:12px;color:#d0e0d6;margin-top:4px;}
.container{max-width:480px;margin:auto;padding:12px 14px calc(94px + env(safe-area-inset-bottom));}
.container .container{max-width:none;padding:0;margin:0;}
.header{padding:5px 2px 15px;text-align:left;}
.header h1,.header h2,.header h3{margin:0;font-size:23px;font-weight:750;letter-spacing:-.5px;}
.card{background:var(--card);padding:16px;border-radius:var(--radius);margin-bottom:12px;border:1px solid var(--border);box-shadow:0 3px 10px #101d1410;min-width:0;}
.card-title{font-size:12px;font-weight:750;text-transform:uppercase;letter-spacing:.8px;margin:0 0 12px;color:var(--muted);}
button,.btn-link{font-family:inherit;cursor:pointer;min-height:44px;border:none;border-radius:11px;padding:11px 13px;font-size:15px;font-weight:650;background:var(--brand);color:white;}
button:active,.btn-link:active{transform:scale(.98);}
button:disabled{opacity:.42;cursor:default;transform:none;}
button:focus-visible,a:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:3px;}
a{color:var(--green);}
nav{position:fixed;z-index:20;bottom:0;left:50%;transform:translateX(-50%);width:100%;max-width:508px;background:var(--card);border:1px solid var(--border);border-bottom:0;border-radius:18px 18px 0 0;box-shadow:0 -3px 18px #14221e12;display:flex;align-items:stretch;padding:5px 5px calc(5px + env(safe-area-inset-bottom));}
nav a{flex:1;min-width:0;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;text-decoration:none;color:var(--muted);font-size:11px;font-weight:600;padding:6px 2px;min-height:51px;}
nav .nav-icon{display:flex;align-items:center;justify-content:center;width:48px;height:28px;border-radius:9px;}
nav svg{width:21px;height:21px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round;}
nav a[aria-current="page"]{color:var(--green);font-weight:750;}
nav a[aria-current="page"] .nav-icon{background:var(--soft);}
:root.simple-mode nav a[href="/settings"],:root.simple-mode nav a[href="/advanced"]{display:none;}
@media(min-width:550px){nav{bottom:12px;border-bottom:1px solid var(--border);border-radius:18px;}}

.dashboard{margin-top:-16px;position:relative;padding-top:0;}
.hero{padding:16px;}
.hero-head{display:flex;align-items:center;gap:12px;margin-bottom:14px;}
.door-icon{display:flex;align-items:center;justify-content:center;width:54px;height:54px;flex:none;border-radius:13px;background:var(--soft);color:var(--green);}
.door-icon svg{width:29px;height:29px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round;}
.hero-label,.metric-label{color:var(--muted);font-size:12px;font-weight:550;}
.hero-value{display:block;font-size:27px;font-weight:780;letter-spacing:-.7px;line-height:1.12;}
.hero-value.closed{color:var(--text);}.hero-value.open{color:var(--text);}
.sys-link{margin-left:auto;text-decoration:none;align-self:flex-start;}
.sys-ok,.sys-error{width:28px;height:28px;display:inline-flex;align-items:center;justify-content:center;border-radius:9px;background:var(--soft);color:var(--green);font-size:14px;}
.sys-error{background:#fbe4e3;color:#a72828;}
.actions{display:grid;grid-template-columns:1fr 1fr;gap:8px;}
.actions button{width:100%;min-height:46px;background:var(--brand);color:white;}
.actions .btn-stop{grid-column:1/-1;min-height:40px;background:var(--surface);color:var(--text);border:1px solid var(--border);}
.actions .btn-stop:not(:disabled){background:var(--red);color:#fff;}
.note{font-size:12px;line-height:1.45;color:var(--muted);margin:10px 0 0;}
#commandMsg:empty{display:none;}
#commandMsg{font-size:12px;margin:8px 0 0;color:var(--red);overflow-wrap:anywhere;}
.metrics{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px;}
.metric{margin:0;padding:12px 13px;}
.metric-value{font-size:16px;font-weight:730;line-height:1.35;margin-top:5px;overflow-wrap:anywhere;}
.metric-wide{grid-column:1/-1;}
#next{font-size:14px;}
.status-row{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:8px 0;border-bottom:1px solid var(--border);font-size:13px;}
.status-row:last-child{border:0;padding-bottom:0;}.status-row .label{color:var(--muted);flex-shrink:0;}.status-row>span:last-child{text-align:right;overflow-wrap:anywhere;min-width:0;}
.badge{padding:4px 9px;border-radius:8px;font-weight:650;font-size:12px;}.badge.open{background:var(--soft);color:var(--green);}.badge.closed{background:var(--surface);color:var(--muted);}
.lighting .light-row{margin-top:0;}
.light-row{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin-top:10px;}
.light-btn{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;background:var(--surface);color:var(--text);min-height:66px;padding:8px 3px;border:1px solid var(--border);font-size:19px;}
.light-btn small{font-size:11px;font-weight:650;}.light-btn.on{background:var(--soft);color:var(--green);border-color:var(--green);}
/* Warmes Lichtsignal: identisch in Light Mode und Dark Mode. */
.light-btn.lamp-btn{position:relative;min-width:0;min-height:80px;padding-top:20px;}
.light-btn.lamp-btn.on{background:linear-gradient(160deg,#ffe08a,#ffc03d);color:#332400;border-color:#bc790e;box-shadow:0 2px 10px rgba(240,173,39,.30);}
.climate-meta{font-size:11px;font-weight:500;color:var(--muted);margin-top:3px;}
.climate-warning{font-size:12px;color:var(--orange);margin-top:3px;}
.lamp-btn .lamp-state{position:absolute;top:5px;right:5px;font-size:9px;line-height:1.2;font-weight:800;padding:3px 5px;border-radius:6px;background:#865000;color:#fff;letter-spacing:.2px;display:block;}
.lamp-btn:not(.on) .lamp-state{background:var(--soft);color:var(--text);}
.lamp-btn.on .lamp-state{display:block;}
.lamp-btn[data-unknown="true"] .lamp-state{display:block;background:var(--muted);color:var(--card);}
.lamp-btn.on:disabled{opacity:.75;}

.secondary-door{width:100%;margin-top:10px;}.secondary-door.btn-stop{background:var(--red);}
.log-heading{display:flex;justify-content:space-between;align-items:center;gap:8px;}.log-heading a{font-size:12px;font-weight:650;text-decoration:none;}.log-heading .card-title{margin:0;}
.log-list{margin-top:8px;}.log-row{display:grid;grid-template-columns:minmax(86px, .8fr) minmax(0,1.5fr);gap:10px;padding:8px 0;border-bottom:1px solid var(--border);font-size:12px;line-height:1.4;}.log-row:last-child{border:0;}.log-time{color:var(--muted);}.log-event{overflow-wrap:anywhere;}
#date{font-size:11px;font-weight:500;color:var(--muted);display:block;margin-top:2px;}

/* CoopTronic – Farm Modern */
:root{--bg:#eee9df;--card:#fffdf8;--text:#383b2d;--muted:#716e60;--green:#536238;--accent:#626e43;--brand:#626e43;--border:#dcd4c4;--soft:#e9ebda;--surface:#f4f0e6;--radius:10px;--blue:#376f91;--orange:#a35d28;}
@media(prefers-color-scheme:dark){:root[data-theme="auto"]{--bg:#22251d;--card:#2d3127;--text:#f2eddf;--muted:#c2bca9;--green:#c0d09a;--accent:#b4c58b;--brand:#606e42;--border:#484b3e;--soft:#3c4530;--surface:#35392e;--orange:#efa96c;--blue:#87bad7;}}
:root[data-theme="dark"]{--bg:#22251d;--card:#2d3127;--text:#f2eddf;--muted:#c2bca9;--green:#c0d09a;--accent:#b4c58b;--brand:#606e42;--border:#484b3e;--soft:#3c4530;--surface:#35392e;--orange:#efa96c;--blue:#87bad7;}
.brand{background:var(--bg);color:var(--text);padding:calc(14px + env(safe-area-inset-top)) 16px 10px;}
.brand-inner{max-width:680px;gap:12px;}.brand-icon{border-radius:8px;width:42px;height:42px;}.brand-name{font-size:24px;letter-spacing:-.7px;}.brand-sub{color:var(--muted);font-size:12px;}
.container{max-width:712px;padding:14px 16px calc(24px + env(safe-area-inset-bottom));}
.card{box-shadow:none;border-radius:var(--radius);padding:16px;}.card-title{letter-spacing:1.2px;font-size:11px;}
button,.btn-link{border-radius:7px;}
nav{position:static;transform:none;width:auto;max-width:680px;margin:0 auto;box-shadow:none;border:0;border-bottom:1px solid var(--border);border-radius:0;background:transparent;padding:0 8px;gap:1px;}
nav a{flex-direction:row;gap:4px;font-size:12px;padding:8px 2px;min-height:44px;border-bottom:3px solid transparent;}
nav .nav-icon{width:20px;height:22px;border-radius:0;}nav svg{width:17px;height:17px;}nav a[aria-current="page"]{border-bottom-color:var(--green);}nav a[aria-current="page"] .nav-icon{background:none;}
@media(max-width:375px){nav a{font-size:11px;gap:2px;}nav svg{width:14px;height:14px;}.container{padding-left:10px;padding-right:10px;}}

.dashboard{margin-top:0;padding-top:14px;}.hero{border-top:4px solid var(--brand);}.hero-head{display:grid;grid-template-columns:minmax(0,1fr) 92px 28px;gap:8px;align-items:center;}.hero-head>div{grid-column:1;grid-row:1;}.door-icon{grid-column:2;grid-row:1;width:92px;height:86px;background:none;border-radius:0;}.door-icon svg{width:84px;height:80px;stroke-width:1.5;}.sys-link{grid-column:3;grid-row:1;}.hero-label{text-transform:uppercase;letter-spacing:1px;font-size:11px;}.hero-value{font-size:26px;}.actions{grid-template-columns:repeat(3,minmax(0,1fr));gap:6px;}.actions button{font-size:13px;padding:10px 3px;}.actions .btn-stop{grid-column:2;grid-row:1;min-height:46px;}.actions #closeBtn{grid-column:3;grid-row:1;}.actions #openBtn{grid-column:1;grid-row:1;}
.light-row{display:flex;flex-direction:column;gap:0;}.light-btn,.light-btn.lamp-btn{position:relative;display:flex;flex-direction:row;justify-content:flex-start;width:100%;min-height:50px;padding:8px 4px;gap:10px;background:none;border:0;border-bottom:1px solid var(--border);border-radius:0;color:var(--text);font-size:20px;}.light-btn small{font-size:14px;}.light-btn:last-child{border-bottom:0;}.light-btn.lamp-btn.on{background:none;box-shadow:none;border-color:var(--border);color:var(--text);}.lamp-btn .lamp-state,.lamp-btn:not(.on) .lamp-state,.lamp-btn[data-unknown="true"] .lamp-state{position:static;margin-left:auto;background:none;color:var(--muted);font-size:11px;padding:0;}.lamp-btn .lamp-state::after{content:'';display:inline-block;vertical-align:middle;margin-left:9px;width:44px;height:24px;border-radius:20px;background:radial-gradient(circle at 12px 12px,#fff 0 8px,transparent 9px),#a5aa9c;}.lamp-btn.on .lamp-state{color:var(--text);}.lamp-btn.on .lamp-state::after{background:radial-gradient(circle at 32px 12px,#fff 0 8px,transparent 9px),#e5a62e;}.lamp-btn[data-unknown="true"] .lamp-state::after{opacity:.45;}.light-btn#rgbBtn{color:var(--muted);}.light-btn#rgbBtn.on{color:var(--green);background:var(--soft);}.light-btn#rgbBtn::after{content:'Test';margin-left:auto;font-size:12px;}
.metrics{display:grid;grid-template-columns:1fr 1fr;gap:0;margin:0 0 12px;background:var(--card);border:1px solid var(--border);border-radius:var(--radius);padding:0 12px;}.metrics .card-title{grid-column:1/-1;margin:14px 1px 3px;}.metrics .metric{border:0;border-radius:0;background:none;padding:12px 4px;}.metrics .metric:nth-of-type(odd){border-right:1px solid var(--border);padding-right:10px;}.metrics .metric:nth-of-type(even){padding-left:12px;}.metrics .metric:nth-of-type(-n+2){border-bottom:1px solid var(--border);}.metric-value{font-size:17px;}.door-panel{transform:translateY(0);transition:transform .5s ease;}.door-icon[data-known="false"] .door-panel{opacity:.25;}@media(prefers-reduced-motion:reduce){.door-panel{transition:none;}}

/* CoopTronic – kompakte Übersicht: Funktionen und Status-API unverändert. */
.dashboard{display:grid;gap:10px;padding-top:12px;}
.dashboard .card,.dashboard .metrics{margin:0;padding:13px 14px;}
.dashboard .card-title{font-size:13px;text-transform:none;letter-spacing:0;font-weight:700;color:var(--text);margin:0;}
.hero{border-top:1px solid var(--border);}
.hero-head{grid-template-columns:minmax(0,1fr) 72px 28px;gap:6px;margin-bottom:10px;}
.door-icon{width:72px;height:65px;}.door-icon svg{width:70px;height:65px;}
.hero-label{text-transform:none;letter-spacing:0;font-size:13px;}.hero-value{font-size:25px;overflow-wrap:anywhere;}
.hero-next{display:flex;align-items:baseline;gap:7px;margin:0 0 12px;font-size:13px;color:var(--muted);}
.hero-next #next{font-size:13px;font-weight:650;color:var(--text);}
.actions{gap:6px;}.actions button{min-height:44px;}.actions .btn-stop{min-height:44px;}
.actions button:disabled{background:var(--surface);color:var(--muted);opacity:.65;border:1px solid var(--border);}
.hero .status-row{margin-top:10px;flex-wrap:wrap;border:0;background:var(--surface);border-radius:6px;padding:8px;}
.hero .status-row .label{white-space:normal;}.hero #overrideRow button{min-height:32px;}
.lighting-title{display:flex;align-items:center;justify-content:space-between;gap:8px;}
.light-row{margin:3px 0 0;}.light-btn,.light-btn.lamp-btn{min-height:44px;padding:6px 0;}
.light-btn small{font-size:14px;}.light-btn.lamp-btn.on small{color:var(--text);}
#rgbBtn.light-btn{width:auto;min-height:44px;padding:4px 8px;gap:6px;border:1px solid var(--border);border-radius:6px;font-size:14px;}
#rgbBtn.light-btn::after{content:none;}#rgbBtn.light-btn small{font-size:12px;}
#rgbBtn.on{background:var(--soft);color:var(--green);border-color:var(--green);}
.light-btn .lamp-state::after{margin-left:8px;}
.lighting .light-info{font-size:12px;color:var(--muted);margin:0;}.lighting .light-info[hidden]{display:none;}
.monitor{display:block;}.monitor-head{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px;}
.monitor-head time{font-size:12px;color:var(--muted);font-variant-numeric:tabular-nums;}#date{display:inline;margin:0;}
.monitor-grid{display:grid;grid-template-columns:minmax(0,2fr) minmax(0,1fr);gap:12px;}
.monitor-grid>div+div{border-left:1px solid var(--border);padding-left:12px;}
.metric-label{font-size:12px;}.metric-value{font-size:17px;margin-top:4px;}
#weather .climate-reading{display:inline-block;font-size:17px;margin-right:10px;white-space:nowrap;}
#weather .climate-meta{font-size:11px;line-height:1.4;}#weather .climate-warning{font-size:12px;font-weight:650;}
.secondary{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);align-items:center;gap:10px;}
.secondary .badge{display:inline-block;margin-top:4px;padding:2px 0;background:none;}
.secondary-door{margin:0;min-height:44px;font-size:13px;padding:8px 4px;}
.more summary{cursor:pointer;display:flex;align-items:center;justify-content:space-between;gap:8px;min-height:44px;font-size:13px;font-weight:650;list-style:none;}
.more summary::-webkit-details-marker{display:none;}.more summary::after{content:'+';font-size:19px;color:var(--muted);}.more[open] summary::after{content:'−';}
.dashboard .more{padding:0 14px;}.more[open]{padding-bottom:10px;}.more .log-heading{margin:4px 0;justify-content:flex-end;}
@media(max-width:360px){.dashboard .card{padding:11px 10px;}.hero-value{font-size:21px;}.hero-head{grid-template-columns:minmax(0,1fr) 56px 28px;}.door-icon,.door-icon svg{width:56px;height:56px;}.monitor-grid{gap:8px;}.monitor-grid>div+div{padding-left:8px;}.actions button{font-size:12px;}}
</style>
<script>
let inflight = false, actionBusy = false, statusFresh = false;
try{if(localStorage.getItem('simpleMode')==='1')document.documentElement.classList.add('simple-mode');}catch(e){}
function renderClimate(d){
  const e=document.getElementById('weather');e.replaceChildren();
  const line=(txt,cls)=>{const n=document.createElement('div');n.className=cls;n.textContent=txt;e.appendChild(n);};
  const fmt=v=>Number(v).toFixed(1).replace('.',',');
  if(d.climateSource===2){line('Deaktiviert','climate-meta');return;}
  if(d.climateSource!==1){if(d.bmeOk){line('🌡 '+fmt(d.bmeTemp)+' °C','climate-reading');line('💧 '+fmt(d.bmeHumidity)+' %','climate-reading');line(d.bmePressure+' hPa · BME280','climate-meta');}else line('Keine Sensordaten','');return;}
  if(!d.climateSeen){line(d.climateMqtt?'Warte auf Shelly':'MQTT nicht verbunden','climate-warning');return;}
  line('🌡 '+fmt(d.climateTemp)+' °C','climate-reading');line('💧 '+fmt(d.climateHumidity)+' %','climate-reading');
  let extra=[];if(d.climateBattery!=null)extra.push('🔋 '+d.climateBattery+' %');if(d.climateRssi!=null)extra.push(d.climateRssi+' dBm');if(extra.length)line(extra.join(' · '),'climate-meta');
  line('Shelly · vor '+(d.climateAge<60?d.climateAge+' s':Math.floor(d.climateAge/60)+' min'),'climate-meta');
  if(!d.climateFresh||!d.climateMqtt)line(!d.climateFresh?'Messwerte veraltet':'MQTT getrennt','climate-warning');
  if(d.climateBattery!=null&&d.climateBattery<=20)line('Batterie schwach','climate-warning');
}
function renderLamp(id,state){
  const b=document.getElementById(id); if(!b)return;
  const on=state==='An', known=on||state==='Aus';
  b.classList.toggle('on',on);
  b.dataset.unknown=String(!known);
  b.querySelector('.lamp-state').textContent=known?(on?'AN':'AUS'):'?';
  if(known)b.setAttribute('aria-pressed',String(on));else b.removeAttribute('aria-pressed');
}
function setMainButtons(d){
  document.getElementById('openBtn').disabled=!d||actionBusy||d.moving==='1'||d.moving2==='1'||d.door!=='Geschlossen';
  document.getElementById('closeBtn').disabled=!d||actionBusy||d.moving==='1'||d.moving2==='1'||d.door!=='Offen';
  document.getElementById('stopBtn').disabled=!d||actionBusy||d.moving!=='1';
}
function renderLogs(rows){
  const list=document.getElementById('recentLogs'); if(!list||!Array.isArray(rows))return;
  list.replaceChildren();
  if(!rows.length){list.textContent='Noch keine Einträge vorhanden.';return;}
  rows.forEach(line=>{const sep=line.indexOf(' – ');const row=document.createElement('div');row.className='log-row';const time=document.createElement('span');time.className='log-time';time.textContent=sep<0?'':line.slice(0,sep);const event=document.createElement('span');event.className='log-event';event.textContent=sep<0?line:line.slice(sep+3);row.append(time,event);list.append(row);});
}
function tFetch(url,opts){const c=new AbortController();const t=setTimeout(()=>c.abort(),4000);opts=Object.assign({signal:c.signal},opts||{});return fetch(url,opts).finally(()=>clearTimeout(t));}
async function debounceAction(btn,fn){ if(!btn)return; btn.disabled=true; try{await fn();}finally{setTimeout(()=>btn.disabled=false,350);} }
async function toggleLockLight(){ const b=document.getElementById('lockLightBtn'); await debounceAction(b,async()=>{await tFetch('/light',{cache:'no-store'});await update();}); }
async function toggleStallLight(){ const b=document.getElementById('stallLightBtn'); await debounceAction(b,async()=>{await tFetch('/stalllight',{cache:'no-store'});await update();}); }
async function doorAction(action){
  if(actionBusy||!statusFresh)return;
  actionBusy=true;setMainButtons(null);
  const msg=document.getElementById('commandMsg');msg.textContent='';
  try{const res=await tFetch('/door?action='+encodeURIComponent(action),{cache:'no-store'});if(!res.ok)throw new Error(await res.text());}
  catch(err){msg.textContent='Aktion nicht bestätigt: '+(err.message||'Verbindung prüfen');}
  finally{actionBusy=false;statusFresh=false;while(inflight)await new Promise(resolve=>setTimeout(resolve,50));await update();}
}
async function toggleDoor2(){ const b=document.getElementById('door2Btn'); await debounceAction(b,async()=>{await tFetch('/door2',{cache:'no-store'});await update();}); }
async function clearOverride(){await tFetch('/clear-override',{method:'POST'});await update();}
async function toggleRGB(){ const b=document.getElementById('rgbBtn'); await debounceAction(b,async()=>{await tFetch('/rgbred',{cache:'no-store'});await update();}); }
async function setRedBright(v){document.getElementById('redBrightVal').innerText=v;const fd=new FormData();fd.append('v',v);await tFetch('/red-brightness',{method:'POST',body:fd});}
async function update(){
  if(inflight)return; inflight=true;
  try{
    const r=await tFetch('/status',{cache:'no-store'}); if(!r.ok)throw new Error("Status"); const d=await r.json();
    var e;
    e=document.getElementById('date');      if(e) e.innerText=d.date||'-';
    e=document.getElementById('time');      if(e) e.innerText=d.time||'--:--';
    e=document.getElementById('weather');if(e){renderClimate(d);}
    e=document.getElementById('door');      if(e){e.innerText=d.moving==='1'?'In Bewegung':d.door;e.className='hero-value '+(d.door==='Offen'?'open':'closed');}
    var moving=(d.moving==='1'),isOpen=(d.door==='Offen');
    var pct=d.doorPct!==undefined?d.doorPct:(isOpen?100:0);
    document.getElementById('doorGraphic').dataset.known='true';document.getElementById('doorPanel').style.transform='translateY(-'+(Math.max(0,Math.min(100,Number(pct)||0))*.37)+'px)';
    e=document.getElementById('doorBarWrap'); if(e) e.style.display=moving?'block':'none';
    e=document.getElementById('doorBar');     if(e) e.style.width=pct+'%';
    e=document.getElementById('doorPct');     if(e) e.textContent=pct;
    statusFresh=true;setMainButtons(d);renderLogs(d.recentLogs);
    // Klappe 2
    e=document.getElementById('door2'); if(e){e.innerText=d.moving2==='1'?'In Bewegung':(d.door2||'---');e.className='badge '+(d.door2==='Offen'?'open':'closed');}
    var moving2=(d.moving2==='1'),isOpen2=(d.door2==='Offen');
    var b2=document.getElementById('door2Btn');
    if(b2){
      b2.disabled=false;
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
    e=document.getElementById('lightState'); if(e){
        let txt=d.lightState;
        if(d.lightState==='An' && d.lightRemainSec>0){
            const m=Math.floor(d.lightRemainSec/60), s=d.lightRemainSec%60;
            const rest = m>0 ? (m+' min') : (s+' s');
            txt += d.lightPhase ? (' ('+d.lightPhase+', noch '+rest+')') : (' (noch '+rest+')');
        }
        e.textContent=txt;
        e.hidden=!(d.lightState==='An' && d.lightRemainSec>0);
    }
    e=document.getElementById('stallLight'); if(e&&d.stallLight){e.innerText=d.stallLight;e.className='badge '+(d.stallLight==='An'?'open':'closed');}
    e=document.getElementById('rgbred');     if(e&&d.rgbred){e.innerText=d.rgbred;e.className='badge '+(d.rgbred==='An'?'open':'closed');}
    renderLamp('lockLightBtn',d.lightState);
    renderLamp('stallLightBtn',d.stallLight);
    e=document.getElementById('rgbBtn');        if(e){e.classList.toggle('on',d.rgbred==='An');e.setAttribute('aria-pressed',String(d.rgbred==='An'));}
  }catch(ex){document.getElementById("weather").textContent="Keine Verbindung";renderLamp('lockLightBtn',null);renderLamp('stallLightBtn',null);statusFresh=false;setMainButtons(null);document.getElementById('lightState').hidden=true;document.getElementById('rgbred').textContent='?';document.getElementById('rgbBtn').classList.remove('on');document.getElementById('rgbBtn').removeAttribute('aria-pressed');document.getElementById('door2').textContent='Unbekannt';document.getElementById('next').textContent='---';document.getElementById("doorGraphic").dataset.known="false";document.getElementById("door").textContent="Keine Verbindung";document.getElementById("door2Btn").disabled=true;}finally{inflight=false;}
}
document.addEventListener('visibilitychange',()=>{if(document.visibilityState==='visible')update();});
// setTimeout(0) = update() läuft NACH dem DOM-Aufbau (auch nach document.write)
setTimeout(function(){update();setInterval(update,5000);},0);
</script>
</head>
<body>
<header class="brand"><div class="brand-inner"><img class="brand-icon" src="/icon192" alt=""><div><div class="brand-name">CoopTronic</div><div class="brand-sub">Intelligente Stallsteuerung</div></div></div></header>
<nav aria-label="Hauptnavigation">
  <a href="/" aria-current="page"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 10.5 12 3l9 7.5V21h-6v-7H9v7H3z"/></svg></span>Übersicht</a>
  <a href="/settings"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg></span>Zeitplan</a>
  <a href="/log"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="3" width="14" height="18" rx="2"/><path d="M9 8h6M9 12h6M9 16h6"/></svg></span>Protokoll</a>
  <a href="/advanced"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m14 6 4 4 3-3a6 6 0 0 1-8 8l-6 6-4-4 6-6a6 6 0 0 1 8-8z"/></svg></span>Einrichten</a>
</nav>
<main class="container dashboard">
  <section class="card hero">
    <div class="hero-head">
      <span class="door-icon" id="doorGraphic" data-known="false"><svg viewBox="0 0 84 80" aria-hidden="true"><path d="M5 31 42 7 79 31 M11 27V73H73V27"/><path d="M32 24h20M37 19v10M47 19v10"/><rect x="25" y="36" width="34" height="37" rx="2" fill="var(--surface)"/><defs><clipPath id="doorClip"><rect x="25" y="36" width="34" height="37"/></clipPath></defs><g clip-path="url(#doorClip)"><g id="doorPanel" class="door-panel"><rect x="26" y="36" width="32" height="37" rx="1" fill="var(--soft)"/><path d="M27 43h30M27 50h30M27 57h30M27 64h30"/></g></g><path d="M5 73h74"/></svg></span>
      <div><div class="hero-label">Hauptklappe</div><span id="door" class="hero-value" role="status">Lädt …</span></div>
      <a href="/systemtest" id="sysStatusLink" class="sys-link" aria-label="Systemstatus"><span id="sysStatus" class="sys-ok">–</span></a>
    </div>
    <div id="doorBarWrap" style="margin:4px 0 8px;display:none;">
      <div style="background:var(--border);border-radius:6px;height:8px;overflow:hidden;">
        <div id="doorBar" style="height:8px;background:var(--green);border-radius:6px;width:0%;transition:width 0.5s;"></div>
      </div>
      <div style="font-size:11px;color:var(--muted);text-align:right;margin-top:2px;"><span id="doorPct">0</span>%</div>
    </div>
    <div class="hero-next"><span>Nächste Aktion:</span><span id="next">---</span></div>
    <div class="actions">
      <button type="button" id="openBtn" disabled onclick="doorAction('open')">▲ Öffnen</button>
      <button type="button" id="stopBtn" class="btn-stop" disabled onclick="doorAction('stop')">■ Stopp</button>
      <button type="button" id="closeBtn" disabled onclick="doorAction('close')">▼ Schließen</button>
    </div>
    <div class="status-row" id="overrideRow" style="display:none;"><span class="label" style="color:#e67e22;">⏸ Automatik pausiert:</span> <span id="overrideUntil" style="color:#e67e22;font-size:13px;">---</span>&nbsp;<button onclick="clearOverride()" style="font-size:11px;padding:2px 8px;border:1px solid #e67e22;border-radius:6px;background:none;color:#e67e22;cursor:pointer;">Freigeben</button></div>
    <div id="commandMsg" role="status"></div>
  </section>
  <section class="card lighting">
    <div class="lighting-title"><h2 class="card-title">Beleuchtung</h2><button type="button" id="rgbBtn" class="light-btn" onclick="toggleRGB()" title="RGB Test" aria-pressed="false">◉ <small>RGB-Test</small><span id="rgbred" class="badge closed">?</span></button></div>
    <div class="light-row">
      <button type="button" id="lockLightBtn" class="light-btn lamp-btn" data-unknown="true" onclick="toggleLockLight()" title="Locklicht">☀<small>Locklicht</small><span class="lamp-state" aria-hidden="true">?</span></button>
      <p id="lightState" class="light-info" hidden></p>
      <button type="button" id="stallLightBtn" class="light-btn lamp-btn" data-unknown="true" onclick="toggleStallLight()" title="Stalllicht">💡<small>Stalllicht</small><span class="lamp-state" aria-hidden="true">?</span></button>
    </div>
  </section>
  <section class="card monitor">
    <div class="monitor-head"><h2 class="card-title">Stallmonitor</h2><time id="time" title="Uhr der Klappe">--:--</time></div>
    <div class="monitor-grid">
      <div><div class="metric-label">Stallklima</div><div id="weather" class="metric-value">---</div></div>
      <div><div class="metric-label">Helligkeit</div><div id="light" class="metric-value">---</div></div>
    </div>
  </section>
  <section class="card secondary">
    <div><h2 class="card-title">Zweite Türe</h2><span id="door2" class="badge closed">---</span></div>
    <button type="button" id="door2Btn" disabled class="secondary-door btn-open" onclick="toggleDoor2()">Türe Öffnen</button>
  </section>
  <details class="card more"><summary>Protokoll</summary><div class="log-heading"><a href="/log">Alle ansehen</a></div><div id="recentLogs" class="log-list" aria-live="off">Lädt …</div></details>
  <details class="card more"><summary>Betriebsdetails</summary>
    <div class="status-row"><span class="label">Betriebsart</span><span id="automatik">---</span></div>
    <div class="status-row"><span class="label">Schließfenster</span><span id="closeWindow" style="font-size:13px;">---</span></div>
    <div class="status-row"><span class="label">Datum der Klappe</span><span id="date">---</span></div>
    <div class="status-row" id="statsRow" style="display:none;"><span class="label">Heute</span><span id="statsText" style="font-size:12px;color:var(--muted);">---</span></div>
    <p class="note">Manuelle Automatikpause: Öffnen 15 Min. · Schließen 5 Min.</p>
  </details>
</main>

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

    // NEU: Restlaufzeit + Phasenbezeichnung des Locklichts für die WebUI.
    // lightStateUntil ist der millis()-Zeitpunkt an dem die aktuelle Phase endet.
    // Manuelles Licht (manualLightActive) hat keinen Timer → keine Restzeit.
    {
        long lightRemainSec = 0;
        if (lightActive && !manualLightActive && lightStateUntil > nowMs2)
            lightRemainSec = (long)((lightStateUntil - nowMs2) / 1000UL);
        doc["lightRemainSec"] = lightRemainSec;

        const char *phase = "";
        switch (lightState) {
            case LIGHT_PRE_OPEN:   phase = "vor Öffnung";   break;
            case LIGHT_POST_OPEN:  phase = "nach Öffnung";  break;
            case LIGHT_PRE_CLOSE:  phase = "vor Schließen"; break;
            case LIGHT_POST_CLOSE: phase = "nach Schließen";break;
            default:               phase = "";              break;
        }
        doc["lightPhase"] = phase;
    }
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

    climateStatus(doc);
    doc["bmeOk"]      = bmeOk;
    if (bmeOk) {
        doc["bmeTemp"]     = String(bmeTemp,     1);
        doc["bmeHumidity"] = String(bmeHumidity, 1);
        doc["bmePressure"] = String(bmePressure, 1);
    }

    JsonArray recent = doc["recentLogs"].to<JsonArray>();
    for (int i = 0; i < 4; ++i) {
        int idx = (logIndex + LOG_SIZE - 1 - i) % LOG_SIZE;
        if (logbook[idx].length() == 0) break;
        recent.add(logbook[idx]);
    }

    String out; serializeJson(doc, out);
    sendJSON(out);
}