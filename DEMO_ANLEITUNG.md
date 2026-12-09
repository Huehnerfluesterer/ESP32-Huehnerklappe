# CoopTronic 5.1.3 – Interaktive Demo

Die Demo zeigt die **echte Weboberfläche** der Firmware 5.1.3 im Browser. Ein ESP32, Sensoren oder ein Netzwerk sind dafür nicht nötig.

**Online:** <https://huehnerfluesterer.github.io/ESP32-Huehnerklappe/demo.html>
**Offline:** `demo.html` herunterladen und per Doppelklick öffnen.

## Bedienung

1. **Links** ist die Smartphone-Ansicht der Klappe. Alle Seiten lassen sich anklicken: Übersicht, Zeitplan, Protokoll, Einrichten und alle Unterseiten. Einstellungen lassen sich speichern und bleiben erhalten, bis die Seite neu geladen wird.
2. **Szenarien** setzen Uhrzeit, Licht und Zustand passend:
   - *Tag, alles normal*: Klappe offen, Echtzeit.
   - *Morgendämmerung*: Es wird hell. Das Vorlicht geht an, dann öffnet die Klappe.
   - *Abenddämmerung*: Es wird dunkel. Erst Vorlicht, dann die Schließverzögerung, dann schließt die Klappe.
   - *Nacht*: Klappe zu, Nacht-Sperre aktiv.
   - *Blockade beim Schließen*: Die Klappe erkennt beim Zufahren ein Hindernis, stoppt und fährt zurück.
   - *Lichtsensor ausgefallen*: Rotes Kreuz in der Übersicht. Die Klappe nutzt die eingestellten Uhrzeiten.
   - *Frostnacht, Shelly-Batterie schwach*: Minusgrade und die Warnung „Batterie schwach“.
   - *Klappe nicht erreichbar*: Die Oberfläche zeigt „Keine Verbindung“.
3. **Uhrzeit und Tempo:** Uhrzeit mit dem Schieberegler setzen. Im Zeitraffer (60× oder 300×) läuft ein ganzer Morgen in Sekunden ab.
4. **Helligkeit:** folgt automatisch dem Tagesverlauf (sonnig, bewölkt, trüb) oder wird von Hand eingestellt.
5. **Stallklima:** Temperatur, Luftfeuchte und Shelly-Batterie verstellen. Die Werte erscheinen im Stallmonitor.
6. **Taster am Gehäuse:** Klappen-, Stalllicht- und Rot-Taster, jeweils kurz oder lang, wie an der echten Steuerung.
7. **Störungen:** Blockade, Lichtsensor, MQTT, Shelly und WLAN einzeln ein- und ausschalten.
8. **Demo zurücksetzen** stellt den Ausgangszustand wieder her.

## Was ist echt, was ist nachgebildet?

- **Echt:** Alle 16 Seiten stammen unverändert aus der Firmware. Das Werkzeug `tools/demo/build_demo.py` übersetzt die Web-Dateien aus `src/web/` für den PC und speichert genau das HTML, das der ESP32 ausliefern würde.
- **Nachgebildet:** Die Antworten auf die Anfragen der Seiten (`/status`, Speichern, Schalten …) und die Automatik dahinter. Sie folgen der Logik in `logic.cpp`, `motor.cpp` und `door.cpp`, aber vereinfacht. Die Prognose für das Vorlicht ist durch feste Schwellen ersetzt. Die Motorfahrt dauert in der Demo immer etwa 6 Sekunden.
- **Erfunden:** Alle Messwerte, MAC-Adressen, IP-Adressen und Zugangsdaten. Die Demo sendet nichts an MQTT, Telegram oder ein Gerät.

## Demo nach Änderungen an der Weboberfläche neu erzeugen

Voraussetzung: Python 3, ein C++-Compiler (`g++` oder `clang++`) und `git`.

```bash
python tools/demo/build_demo.py
```

Das Skript holt beim ersten Lauf ArduinoJson (fest Version 7.4.2), übersetzt die Web-Seiten mit kleinen Ersatz-Headern aus `tools/demo/stubs/`, rendert alle Seiten mit den Demo-Werten aus `tools/demo/demo_state.cpp` und schreibt `demo.html` neu. Bei neuen Seiten oder Endpunkten müssen `demo_state.cpp` (Seitenliste) und `simulator.js` (Antworten) ergänzt werden.

## Online veröffentlichen (GitHub Pages)

Einmalig auf GitHub: **Settings → Pages → Source: Deploy from a branch → Branch `main`, Ordner `/ (root)` → Save.** Nach ein bis zwei Minuten sind `index.html` und `demo.html` unter `https://huehnerfluesterer.github.io/ESP32-Huehnerklappe/` erreichbar.
