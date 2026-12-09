#include "web.h"
#include "../storage.h"

// ==================================================
// ANTWORT-HELPER
// ==================================================
// setNoDelay(true) = Nagle-Algorithmus deaktivieren.
// Nagle puffert kleine TCP-Segmente ~200ms → verursacht
// den sichtbaren "Hänger" im iOS Safari Ladebalken.

void sendHTML(const String &html, int code)
{
    server.client().setNoDelay(true);
    server.sendHeader("Connection", "close");
    server.sendHeader("Cache-Control", "no-cache");
    server.send(code, "text/html; charset=UTF-8", html);
}

void sendJSON(const String &json, int code)
{
    server.client().setNoDelay(true);
    server.sendHeader("Connection", "close");
    server.sendHeader("Cache-Control", "no-cache");
    server.send(code, "application/json", json);
}

void sendPlain(const String &text, int code)
{
    server.client().setNoDelay(true);
    server.sendHeader("Connection", "close");
    server.send(code, "text/plain; charset=UTF-8", text);
}

// --- Chunked Transfer: Seite stückweise senden ---
// Browser bekommt sofort den <head> (CSS, viewport) und kann
// rendern, während der ESP32 den Rest der Seite aufbaut.
void sendHTMLStart(int code)
{
    server.client().setNoDelay(true);
    server.sendHeader("Connection", "close");
    server.sendHeader("Cache-Control", "no-cache");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(code, "text/html; charset=UTF-8", "");
}

void sendHTMLChunk(const String &chunk)
{
    server.sendContent(chunk);
}

void sendHTMLEnd()
{
    server.sendContent("");
}

// ==================================================
// GEMEINSAME HTML-FRAGMENTE
// ==================================================

String renderThemeHead(const String &title)
{
    return String(R"rawliteral(<!DOCTYPE html>
<html lang="de" data-theme=")rawliteral") + uiTheme + R"rawliteral(">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="CoopTronic">
<meta name="theme-color" content="#626e43">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/apple-touch-icon.png">
<link rel="apple-touch-icon-precomposed" href="/apple-touch-icon.png">
<title>)rawliteral" + title + R"rawliteral(</title>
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

button,.btn-link{width:100%;margin-top:10px;display:block;text-align:center;text-decoration:none;}
button.danger,.btn-close{background:var(--red);color:#fff;}
.btn-open{background:var(--brand);color:#fff;}
.status-row{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:10px;font-size:14px;}
.label{color:var(--muted);}
.badge{padding:5px 10px;border-radius:8px;font-size:13px;font-weight:650;}
.badge.open{background:var(--soft);color:var(--green);}.badge.closed{background:var(--surface);color:var(--muted);}
input:not([type=checkbox]):not([type=range]):not([type=radio]),select,textarea{border-color:var(--border)!important;border-radius:10px;max-width:100%;}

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

/* CoopTronic Kompakt – shared settings presentation (scoped to settings pages). */
body.fp-settings .header{padding:6px 0 14px;}
body.fp-settings .header h3,body.fp-settings .header h2{font-size:23px;line-height:1.2;letter-spacing:-.65px;}
body.fp-settings .page-back{display:inline-flex;gap:5px;align-items:center;text-decoration:none;color:var(--muted);font-size:13px;font-weight:650;min-height:36px;margin-bottom:5px;}
body.fp-settings .page-back:hover{color:var(--green);}
body.fp-settings .card{padding:15px;margin-bottom:10px;border-radius:10px;min-width:0;}
body.fp-settings .card-title,body.fp-settings .section-title{font-size:11px;font-weight:750;letter-spacing:1px;text-transform:uppercase;color:var(--muted);margin:0 0 9px;}
body.fp-settings .status-row{display:flex;justify-content:space-between;align-items:baseline;gap:12px;padding:8px 0;margin:0;font-size:14px;border-bottom:1px solid var(--border);}
body.fp-settings .status-row:last-child{border-bottom:0;}
body.fp-settings .status-row>:last-child{text-align:right;min-width:0;overflow-wrap:anywhere;font-weight:650;font-variant-numeric:tabular-nums;}
body.fp-settings .field,body.fp-settings .form-row{min-width:0;margin:0 0 12px;}
body.fp-settings .section{margin:0 0 16px;padding:0 0 14px;border-bottom:1px solid var(--border);}
body.fp-settings .section:last-of-type{margin-bottom:10px;}
body.fp-settings .row{display:flex;gap:10px;min-width:0;}
body.fp-settings .row>.field{min-width:0;flex:1;}
body.fp-settings .row>.field.small{flex:0 1 100px;}
body.fp-settings label:not(.switch):not(.toggle){font-size:13px;font-weight:600;color:var(--muted);margin:0 0 5px;line-height:1.45;}
body.fp-settings form>label:not(.switch):not(.toggle),body.fp-settings form>div>label:not(.switch):not(.toggle){display:block;margin-top:10px;}
body.fp-settings input:not([type=checkbox]):not([type=radio]):not([type=range]):not([type=color]):not([type=file]),body.fp-settings select,body.fp-settings textarea{width:100%;max-width:100%;min-width:0;min-height:40px;height:auto;padding:9px 10px;border:1px solid var(--border);border-radius:7px;background:var(--surface);color:var(--text);font:inherit;font-size:16px;box-sizing:border-box;}
body.fp-settings input[type=file]{max-width:100%;width:100%;font:inherit;font-size:14px;color:var(--text);padding:9px;border:1px dashed var(--border);background:var(--surface);border-radius:7px;}
body.fp-settings input[type=file]::file-selector-button{font:inherit;border:0;background:var(--soft);color:var(--green);padding:8px;border-radius:5px;margin-right:8px;}
body.fp-settings input[type=range],body.fp-settings input[type=checkbox],body.fp-settings input[type=radio]{accent-color:var(--green);}
body.fp-settings .field>label:has(>input[type=checkbox]){display:flex;align-items:center;gap:9px;min-height:38px;margin:0;color:var(--text);}
body.fp-settings .field>label>input[type=checkbox]{flex:none;width:19px;height:19px;margin:0;}
body.fp-settings .password-wrapper{display:flex;gap:6px;align-items:center;}
body.fp-settings .password-wrapper input{flex:1;min-width:0;}
body.fp-settings .eye-btn{flex:none;width:44px;height:42px;min-height:42px;margin:0;border:1px solid var(--border);background:var(--soft);color:var(--green);padding:0;border-radius:7px;}
body.fp-settings .btn-open{background:var(--brand);color:#fff;min-height:42px;border-radius:7px;padding:9px 12px;font-size:14px;}
body.fp-settings .btn-test,body.fp-settings .btn-reset,body.fp-settings .fp-secondary{background:var(--surface);color:var(--text);border:1px solid var(--border);border-radius:7px;width:100%;min-height:42px;margin:8px 0 0;font-size:14px;}
body.fp-settings .btn-close,body.fp-settings button.danger{background:#a83b38;color:#fff;border-radius:7px;font-size:14px;}
body.fp-settings .tabs{display:flex;gap:4px;margin:0;padding:4px;background:var(--surface);border:1px solid var(--border);border-radius:8px;}
body.fp-settings .tab-btn{margin:0;min-height:38px;border-radius:5px;background:transparent;color:var(--muted);font-size:14px;}
body.fp-settings .tab-btn.active{background:var(--brand);color:#fff;}
body.fp-settings .row-toggle,body.fp-settings .switch-row{display:flex;justify-content:space-between;align-items:center;gap:12px;margin:8px 0;padding:4px 0;}
body.fp-settings .switch,body.fp-settings .toggle{flex:none;margin:0;}
body.fp-settings .switch .slider,body.fp-settings .toggle .slider{background:var(--muted);}
body.fp-settings .switch input:checked+.slider,body.fp-settings .toggle input:checked+.slider{background:var(--brand);}
body.fp-settings .switch input:focus-visible+.slider,body.fp-settings .toggle input:focus-visible+.slider{outline:2px solid var(--accent);outline-offset:3px;}
body.fp-settings .device-info{min-width:0;overflow-wrap:anywhere;}
body.fp-settings .device-icon{width:30px;font-size:19px;flex:none;}
body.fp-settings .device-row{gap:8px;}
body.fp-settings .device-badge{padding:4px 7px;font-size:11px;}
body.fp-settings .field-row{gap:8px;}
body.fp-settings p{font-size:13px;line-height:1.55;overflow-wrap:anywhere;}
body.fp-settings code{overflow-wrap:anywhere;}
body.fp-settings .fp-help{border-top:1px solid var(--border);margin-top:14px;padding-top:10px;color:var(--muted);font-size:13px;line-height:1.5;}
body.fp-settings .fp-help summary{cursor:pointer;font-weight:650;color:var(--text);padding:5px 0;}
body.fp-settings .fp-help p{margin:8px 0 0;}
body.fp-settings .fp-icon{width:20px;height:20px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round;flex:none;}
body.fp-settings .fp-system{display:flex;align-items:center;gap:10px;margin-bottom:12px;}
body.fp-settings .fp-system-icon{display:grid;place-items:center;width:40px;height:40px;background:var(--soft);border-radius:8px;color:var(--green);flex:none;}
body.fp-settings .fp-system-icon svg{width:23px;height:23px;}
body.fp-settings .fp-system-title{font-size:15px;font-weight:750;}
body.fp-settings .fp-version{font-size:12px;color:var(--muted);margin-top:2px;}
body.fp-settings .fp-metrics{display:grid;grid-template-columns:1fr 1fr;gap:10px;border-top:1px solid var(--border);padding-top:11px;}
body.fp-settings .fp-metrics div+div{border-left:1px solid var(--border);padding-left:12px;}
body.fp-settings .fp-metrics span{font-size:12px;color:var(--muted);display:block;}
body.fp-settings .fp-metrics strong{font-size:18px;font-variant-numeric:tabular-nums;}
body.fp-settings .fp-menu-title{font-size:11px;letter-spacing:1px;text-transform:uppercase;font-weight:750;color:var(--muted);margin:16px 2px 6px;}
body.fp-settings .fp-menu{padding:0 13px;overflow:hidden;}
body.fp-settings .fp-menu-row{display:flex;align-items:center;gap:11px;text-align:left;width:100%;min-height:54px;padding:8px 0;margin:0;border:0;border-radius:0;background:transparent;color:var(--text);text-decoration:none;font:inherit;}
body.fp-settings .fp-menu-row+.fp-menu-row{border-top:1px solid var(--border);}
body.fp-settings .fp-menu-row:hover{background:var(--surface);}
body.fp-settings .fp-menu-row:active{transform:none;opacity:.75;}
body.fp-settings .fp-menu-row>.fp-icon:first-child{color:var(--green);}
body.fp-settings .fp-menu-copy{flex:1;min-width:0;display:grid;gap:2px;}
body.fp-settings .fp-menu-copy strong{font-size:14px;font-weight:650;}
body.fp-settings .fp-menu-copy small{font-size:12px;font-weight:400;color:var(--muted);line-height:1.35;}
body.fp-settings .fp-menu-row>.fp-chevron{width:15px;height:15px;color:var(--muted);}
body.fp-settings button.fp-menu-row.fp-danger{color:var(--red);}
body.fp-settings button.fp-menu-row.fp-danger>.fp-icon:first-child{color:var(--red);}
body.fp-settings .fp-menu-grid{display:grid;grid-template-columns:1fr;gap:0 16px;}
body.fp-settings #devices button{background:var(--surface);color:var(--text);border:1px solid var(--border);overflow-wrap:anywhere;}
body.fp-settings #preview{min-height:70px;}
body.fp-settings button[onclick^="setColor("]{margin:0;border:1px solid var(--border)!important;min-height:40px;width:40px!important;height:40px!important;}
@media(min-width:620px){body.fp-settings .fp-menu-grid{grid-template-columns:1fr 1fr;align-items:start;}}
@media(max-width:380px){body.fp-settings .card{padding:12px;}body.fp-settings .fp-menu{padding:0 11px;}body.fp-settings .status-row{font-size:13px;}body.fp-settings .device-row{flex-wrap:wrap;}body.fp-settings .device-info{flex:1 1 125px;}}
</style>
<script>
// Frueh ausfuehren, BEVOR <body> rendert, damit der Einfachmodus ohne Flackern wirkt.
(function(){ try { if (localStorage.getItem('simpleMode')==='1') document.documentElement.classList.add('simple-mode'); } catch(e){} })();
function toggleTheme(){
  let c=document.documentElement.getAttribute("data-theme");
  let n=c==="auto"?"dark":c==="dark"?"light":"auto";
  fetch("/set-theme",{method:"POST",headers:{"Content-Type":"application/x-www-form-urlencoded"},body:"theme="+n})
    .then(()=>document.documentElement.setAttribute("data-theme",n));
}
// SPA-Navigation: fetch() nutzt die bestehende TCP-Verbindung (kein iOS WiFi-Stall)
// spaInflight verhindert konkurrierende Fetches. Simple-Mode wird nach document.write() gesetzt.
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
  if(a.getAttribute('href')==='/')return; // Dashboard mit eigenem Polling normal laden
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
<body class=")rawliteral" + String(title == "Logbuch" ? "" : "fp-settings") + R"rawliteral(">
<header class="brand"><div class="brand-inner"><img class="brand-icon" src="/icon192" alt=""><div><div class="brand-name">CoopTronic</div><div class="brand-sub">Intelligente Stallsteuerung</div></div></div></header>
<nav aria-label="Hauptnavigation">
  <a href="/"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 10.5 12 3l9 7.5V21h-6v-7H9v7H3z"/></svg></span>Übersicht</a>
  <a href="/settings"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg></span>Zeitplan</a>
  <a href="/log"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="3" width="14" height="18" rx="2"/><path d="M9 8h6M9 12h6M9 16h6"/></svg></span>Protokoll</a>
  <a href="/advanced"><span class="nav-icon"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m14 6 4 4 3-3a6 6 0 0 1-8 8l-6 6-4-4 6-6a6 6 0 0 1 8-8z"/></svg></span>Einrichten</a>
</nav>
<div class="container">
)rawliteral";
}

String renderFooter()
{
    return R"rawliteral(
</div>

<script>(function(){var t=document.title;var tab=t==='Einstellungen'?'/settings':t==='Logbuch'?'/log':'/advanced';document.querySelectorAll('nav a').forEach(function(a){if(a.getAttribute('href')===tab)a.setAttribute('aria-current','page');});})();</script>
</body>
</html>
)rawliteral";
}

// timeToMinutes() ist in logic.cpp definiert und über web.h deklariert