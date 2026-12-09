#include "web.h"
#include "../climate.h"
#include "../storage.h"
#include "../mqtt.h"
void handleClimate(){
    String html=renderThemeHead("Stallklima");
    html+=R"rawliteral(<div class="header"><a class="page-back" href="/advanced">← Einrichten</a><h3>Stallklima</h3></div><div class="card"><div class="card-title">Sensor und Verbindung</div><form method="POST" action="/save-climate">
<div class="field"><label>Sensorquelle</label><select name="source" id="source"><option value="0" %BME%>BME280 (lokal / ESP-NOW)</option><option value="1" %SHELLY%>Shelly BLU H&amp;T (MQTT)</option><option value="2" %OFF%>Deaktiviert</option></select></div>
<div class="field"><label>Bluetooth-MAC</label><input name="mac" id="mac" value="%MAC%" maxlength="17" required></div>
<div class="field"><label>Messwerte veraltet nach (Sekunden)</label><input name="timeout" type="number" min="180" max="900" value="%TIMEOUT%" required></div>
<div class="status-row"><span>MQTT</span><span id="link">%LINK%</span></div><p>Verwendet die vorhandenen <a href="/mqtt">MQTT-Einstellungen</a>. Broker: 192.168.0.20:1883 (falls noch nicht eingerichtet).</p>
<button type="button" class="fp-secondary" onclick="scan()">Sensoren suchen (90 s)</button><p id="scanStatus" aria-live="polite"></p><div id="devices"></div>
<button type="submit" class="btn-open">Speichern</button></form></div>
<script>
let timer;async function poll(){try{let r=await fetch('/climate-scan',{cache:'no-store'});if(!r.ok)throw Error();let d=await r.json();document.getElementById('link').textContent=d.mqtt?'Verbunden':'Nicht verbunden';document.getElementById('scanStatus').textContent=!d.mqtt?'MQTT nicht verbunden':d.scanning?'Suche läuft …':'Suche beendet';let e=document.getElementById('devices');e.replaceChildren();for(let v of d.devices){let b=document.createElement('button');b.type='button';b.className='btn-open';b.textContent=v.mac+' · '+Number(v.temp).toFixed(1)+' °C · '+Number(v.humidity).toFixed(1)+' %';b.onclick=()=>{document.getElementById('mac').value=v.mac;document.getElementById('source').value='1';};e.appendChild(b);}if(d.scanning)timer=setTimeout(poll,2000);}catch(e){document.getElementById('scanStatus').textContent='Keine Verbindung';}}
async function scan(){clearTimeout(timer);try{let r=await fetch('/climate-scan',{method:'POST'});if(!r.ok)throw Error();poll();}catch(e){document.getElementById('scanStatus').textContent='Suche fehlgeschlagen';}}
</script>)rawliteral";
    html.replace("%BME%",climateSource==0?"selected":"");html.replace("%SHELLY%",climateSource==1?"selected":"");html.replace("%OFF%",climateSource==2?"selected":"");html.replace("%MAC%",climateMac);html.replace("%TIMEOUT%",String(climateTimeout));html.replace("%LINK%",mqttClientConnected()?"Verbunden":"Nicht verbunden");html+=renderFooter();sendHTML(html);
}
void handleSaveClimate(){
    String s=server.arg("source"),t=server.arg("timeout");
    if((s!="0"&&s!="1"&&s!="2")||!climateSave((uint8_t)s.toInt(),server.arg("mac"),t.toInt())){sendPlain("Ungültige Einstellungen oder Speicherfehler",400);return;}
    server.sendHeader("Location","/climate");server.sendHeader("Connection","close");server.send(303);
}
