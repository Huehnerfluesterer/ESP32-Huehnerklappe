# CoopTronic 5.1.3 – Installations- und Bedienungsanleitung

Automatische Hühnerklappe mit ESP32-S3: Licht- und Zeitsteuerung, Locklicht, Stalllicht, zweite Türe, Stallklima, Blockadeerkennung, MQTT, Telegram und ESP-NOW. Bedient wird alles über eine Weboberfläche im Browser, die sich auch als App auf dem Handy-Startbildschirm ablegen lässt.

[**Interaktive Demo**](https://huehnerfluesterer.github.io/ESP32-Huehnerklappe/demo.html) · [**Kurzanleitung (1 Seite, PDF)**](KURZANLEITUNG.pdf) · [**Diese Anleitung als PDF**](ANLEITUNG.pdf) · [Projektseite auf GitHub](https://github.com/Huehnerfluesterer/ESP32-Huehnerklappe)

> **Stand:** Firmware **5.1.3**. Die Bildschirmfotos in dieser Anleitung stammen aus der Browser-Demo. Sie zeigen die echte Weboberfläche dieser Firmware mit erfundenen Beispielwerten.

---

## Inhalt

1. [Was wird benötigt?](#1-was-wird-benötigt)
2. [Die Weboberfläche](#2-die-weboberfläche)
3. [Ohne Hardware ausprobieren](#3-ohne-hardware-ausprobieren)
4. [Firmware installieren](#4-firmware-installieren)
5. [Erste Einrichtung](#5-erste-einrichtung)
6. [So arbeitet die Automatik](#6-so-arbeitet-die-automatik)
7. [Taster am Gehäuse](#7-taster-am-gehäuse)
8. [Zweite Türe](#8-zweite-türe)
9. [Beleuchtung](#9-beleuchtung)
10. [Stallklima](#10-stallklima)
11. [Blockadeerkennung](#11-blockadeerkennung)
12. [Telegram, MQTT und ESP-NOW](#12-telegram-mqtt-und-esp-now)
13. [Protokoll, Systemtest und Simulation](#13-protokoll-systemtest-und-simulation)
14. [Firmware-Update über WLAN](#14-firmware-update-über-wlan)
15. [Fehlerbehebung](#15-fehlerbehebung)
16. [Sicherheit und Datenschutz](#16-sicherheit-und-datenschutz)
17. [Weitere Dokumente](#17-weitere-dokumente)

---

## 1. Was wird benötigt?

**Pflicht**

| Bauteil | Zweck |
|---|---|
| ESP32-S3-DevKitC-1-N16R8 (16 MB Flash, 8 MB PSRAM) | Steuerung, WLAN, Weboberfläche |
| L298N-Motortreiber und 12-V-Getriebemotor | Klappe auf und zu |
| VEML7700-Lichtsensor (I²C) | Helligkeit für die Lichtautomatik |
| 2-Kanal-Relaismodul 5 V (Jumper auf **Active HIGH**) | Locklicht und Stalllicht |
| 12-V-Netzteil (mind. 2 A) und LM2596-Abwärtswandler auf 5 V | Stromversorgung |
| 3 Taster (Schließer) | Klappe, Stalllicht, Rot-Taster |

**Optional**

| Bauteil | Zweck |
|---|---|
| DS3231-Echtzeituhr | Uhrzeit auch ohne Internet |
| RGBW-LED-Streifen 12 V mit 4 × IRLZ44N | farbiges Locklicht und Rotlicht |
| ACS712-5A-Stromsensor | Blockadeerkennung |
| Endschalter oben/unten | exakte Endlagen statt Laufzeit |
| Zweiter Motor und Treiber | zweite Türe |
| Shelly BLU H&T (über MQTT) oder BME280 | Temperatur und Luftfeuchte im Stall |
| ESP32 mit BME280 als ESP-NOW-Sender, ESP32-C3 als Relais-Knoten | Außensensor und Fernrelais |

Verkabelung, Pinbelegung und gesperrte GPIOs: [HW.de.md](HW.de.md).

**Software:** Visual Studio Code mit der Erweiterung **PlatformIO IDE**. Der ESP32-S3 wird über native USB-Schnittstelle programmiert, ein Treiber ist nicht nötig.

---

## 2. Die Weboberfläche

Die Oberfläche hat vier Bereiche, die oben immer erreichbar sind: **Übersicht**, **Zeitplan**, **Protokoll** und **Einrichten**. Auf Unterseiten führt „← Einrichten“ zurück.

| Übersicht | Klappe fährt | Dunkles Erscheinungsbild |
|:--:|:--:|:--:|
| ![Übersicht mit offener Klappe und Locklicht nach Öffnung](../assets/vorschau/uebersicht.png) | ![Klappe in Bewegung mit Fortschrittsbalken und Automatikpause](../assets/vorschau/uebersicht-faehrt.png) | ![Übersicht im dunklen Erscheinungsbild](../assets/vorschau/uebersicht-dunkel.png) |

### Übersicht

- **Hauptklappe:** Zustand (Offen, Geschlossen, In Bewegung mit Fortschrittsbalken), die nächste geplante Aktion und die Tasten **Öffnen**, **Stopp** und **Schließen**. Gesperrte Tasten sind ausgegraut, z. B. „Öffnen“ bei offener Klappe.
- **Häkchen oben rechts:** Systemstatus. Ein rotes Kreuz bedeutet, dass WLAN, MQTT (falls eingeschaltet) oder der Lichtsensor gestört ist. Tippen öffnet den Systemtest.
- **Automatik pausiert:** Nach einem Öffnen von Hand ruht die Automatik 15 Minuten, nach einem Schließen 5 Minuten. Mit **Freigeben** endet die Pause sofort.
- **Beleuchtung:** Locklicht und Stalllicht mit Schaltern, darunter die Restlaufzeit (z. B. „An (nach Öffnung, noch 8 min)“). **RGB-Test** schaltet das Rotlicht.
- **Stallmonitor:** Uhrzeit der Klappe, Stallklima (Temperatur, Luftfeuchte, bei Shelly auch Batterie und Funkpegel) und die gemessene Helligkeit.
- **Zweite Türe:** Zustand und eine Taste zum Öffnen, Schließen oder Stoppen.
- **Protokoll** und **Betriebsdetails** klappen auf: die letzten vier Ereignisse, die Betriebsart, das Schließfenster und die Tagesstatistik.

Die Seite fragt den Zustand alle 5 Sekunden ab und muss nie neu geladen werden. Ist die Klappe nicht erreichbar, steht dort „Keine Verbindung“ und die Tasten sind gesperrt.

| Zeitplan | Protokoll | Einrichten |
|:--:|:--:|:--:|
| ![Zeitplan mit Öffnungs-Einstellungen](../assets/vorschau/zeitplan.png) | ![Logbuch mit Suche und Filter](../assets/vorschau/protokoll.png) | ![Einrichten-Menü](../assets/vorschau/einrichten.png) |

### Zeitplan

Zwei Reiter, **Öffnen** und **Schließen**, jeweils mit eigenem Modus:

| Feld | Bedeutung |
|---|---|
| Modus | **Helligkeit** (Lichtsensor) oder **Zeit** (feste Uhrzeit) |
| Licht-Schwelle (Lux) | Ab dieser Helligkeit öffnen bzw. unter dieser schließen |
| Öffnungs-/Schließzeit | nur im Modus Zeit |
| Licht vorher / nachher (Min) | Locklicht vor und nach der Fahrt |
| Schließverzögerung (Min) | 0–45 min, nur Helligkeit: so lange muss es dunkel bleiben |
| Endschalter verwenden | Endlagen über Schalter statt über die eingelernte Laufzeit |

Jeder Reiter wird mit seiner eigenen Taste gespeichert. Stehen beide Modi auf Helligkeit, muss die Öffnungsschwelle größer als die Schließschwelle sein, sonst lehnt die Klappe das Speichern ab.

### Protokoll

Alle Ereignisse, neueste zuerst und nach Tagen gruppiert: Fahrten mit Grund und Helligkeit, Licht, Warnungen und Fehler. Oben stehen die Zähler für Ereignisse, Warnungen und Fehler, darunter Suche und Filter. **Download** speichert das Logbuch als Textdatei, **Löschen** leert es nach Rückfrage.

### Einrichten

Hier liegen alle selteneren Einstellungen, gruppiert in **Stall & Automatik** (Zweite Türe, Beleuchtung, Stallklima), **Verbindungen** (MQTT, ESP-NOW, Telegram), **Wartung & Diagnose** (Kalibrierung, Blockadeerkennung, Systemtest, Simulation, Firmware, Logbuch) und **Allgemein** (Erscheinungsbild hell/dunkel, Neustart).

---

## 3. Ohne Hardware ausprobieren

Die [**interaktive Demo**](https://huehnerfluesterer.github.io/ESP32-Huehnerklappe/demo.html) zeigt die echte Weboberfläche der Firmware im Browser. Uhrzeit, Helligkeit und Stallklima lassen sich einstellen, die Taster am Gehäuse drücken und Szenarien wie Morgendämmerung, Abenddämmerung, Blockade oder Sensorausfall durchspielen. Details: [DEMO_ANLEITUNG.md](../DEMO_ANLEITUNG.md).

![Browser-Demo mit Smartphone-Ansicht und Bedienfeld](../assets/vorschau/demo-browser.png)

Die Demo nutzt nur erfundene Werte und verbindet sich mit keinem Gerät.

---

## 4. Firmware installieren

### 4.1 Projekt holen und öffnen

```bash
git clone https://github.com/Huehnerfluesterer/ESP32-Huehnerklappe.git
```

Alternativ auf GitHub **Code → Download ZIP** und entpacken. Den Ordner in VS Code öffnen (**Datei → Ordner öffnen**). PlatformIO erkennt das Projekt an der `platformio.ini` und lädt beim ersten Mal alle Bibliotheken.

### 4.2 Zugangsdaten eintragen

Lege die Datei **`src/config.h`** an. Sie ist in `.gitignore` ausgeschlossen und gelangt so nicht auf GitHub:

```cpp
#pragma once
#define WIFI_SSID        "Dein_WLAN"
#define WIFI_PASSWORD    "Dein_WLAN_Passwort"
#define DEVICE_HOSTNAME  "klappe"      // Adresse im Heimnetz: http://klappe.local
```

Die Firmware benötigt genau diese drei Einträge. MQTT, Telegram und alle übrigen Einstellungen werden später in der Weboberfläche gesetzt.

### 4.3 Flashen

1. ESP32-S3 per USB verbinden.
2. In VS Code unten auf **→ (PlatformIO: Upload)** klicken.
3. Warten bis `[SUCCESS]` erscheint. Den seriellen Monitor mit **115200 Baud** öffnen.

Klappt der Upload nicht: **BOOT** gedrückt halten, **RESET** kurz drücken, **BOOT** loslassen und den Upload neu starten.

### 4.4 Weboberfläche öffnen

Im seriellen Monitor erscheint nach dem Start die Adresse, im Protokoll der Eintrag „Erreichbar unter http://klappe.local oder http://192.168.…“. Diese Adresse im Browser öffnen. Auf dem Handy über **Zum Startbildschirm hinzufügen** wird daraus eine App mit Hühner-Symbol.

---

## 5. Erste Einrichtung

1. **Laufzeiten einlernen:** *Einrichten → Kalibrierung → Einlernmodus starten.* Der Motor fährt nach oben. In der Endlage den Klappen-Taster drücken, dann fährt er nach unten und wird ebenfalls per Taster gestoppt. Die Laufzeiten werden dauerhaft gespeichert. Mit den Tasten **Hoch**, **Stop** und **Runter** lässt sich der Motor auch direkt fahren.
2. **Zeitplan wählen:** *Zeitplan* öffnen, Modus für Öffnen und Schließen wählen und die Schwellen anpassen. Richtwerte: Öffnen bei 100–500 lx, Schließen bei 10–50 lx. Beide Reiter einzeln speichern.
3. **Beleuchtung:** *Einrichten → Beleuchtung*: Farbe und Helligkeit des Locklichts, Auto-Aus des Stalllichts.
4. **Optional:** Zweite Türe, Stallklima, Blockadeerkennung, MQTT, Telegram und ESP-NOW einrichten (Kapitel 8 bis 12).
5. **Testen:** Klappe in der Übersicht einmal öffnen und schließen. Mit *Einrichten → Simulation* lässt sich die Automatik prüfen, ohne auf die Dämmerung zu warten.

| Kalibrierung | Beleuchtung | Stallklima |
|:--:|:--:|:--:|
| ![Kalibrierung mit Einlernmodus und Endpositionen](../assets/vorschau/kalibrierung.png) | ![Locklicht-Farbe, Helligkeit und Stalllicht](../assets/vorschau/beleuchtung.png) | ![Stallklima mit Shelly-Zuordnung](../assets/vorschau/stallklima.png) |

---

## 6. So arbeitet die Automatik

### Lichtautomatik (Modus Helligkeit)

- **Öffnen:** Ist es zwischen 04:00 und 14:59 Uhr 30 Sekunden lang heller als die Öffnungsschwelle, fährt die Klappe auf.
- **Schließen:** Ist es zwischen 15:00 und 23:59 Uhr dunkler als die Schließschwelle, wartet die Klappe 30 Sekunden plus die eingestellte Schließverzögerung. Wird es zwischendurch deutlich heller (Schwelle + 10 lx, mindestens 30 s lang), beginnt die Wartezeit neu. So lösen Autoscheinwerfer oder eine Taschenlampe nichts aus.
- **Nacht-Sperre:** Stehen Öffnen und Schließen auf Helligkeit, setzt jedes Schließen eine Nacht-Sperre, auch ein Schließen von Hand. Die Klappe bleibt dann zu, auch wenn Licht auf den Sensor fällt. Die Sperre wird einmal pro Tag am Morgen aufgehoben (ab 04:00 Uhr). Wer die Klappe tagsüber von Hand schließt, muss sie deshalb auch von Hand wieder öffnen, sonst bleibt sie bis zum nächsten Morgen zu. Öffnen von Hand hebt die Sperre auf.

### Zeitautomatik (Modus Zeit)

Die Klappe öffnet bzw. schließt zur eingestellten Uhrzeit. Öffnen und Schließen dürfen unterschiedliche Modi haben (Mischbetrieb, z. B. morgens nach Uhrzeit, abends nach Helligkeit).

### Locklicht vor und nach der Fahrt

- **Zeitmodus:** Das Licht geht die eingestellten Minuten vor der Fahrt an.
- **Helligkeit, morgens:** Eine Prognose aus dem Helligkeitsverlauf schaltet das Licht vor dem Öffnen ein (höchstens 45 Minuten).
- **Helligkeit, abends:** Das Vorlicht startet über die Prognose, spätestens aber, wenn die Helligkeit 20 lx über der Schließschwelle liegt. Es bleibt an, solange es dämmrig ist, und endet mit dem Schließen.
- **Nach der Fahrt** läuft das Licht die eingestellten Minuten weiter. In der Übersicht steht die Restzeit.

### Sicherheitsnetze

| Situation | Verhalten |
|---|---|
| Klappe nach 23 Uhr noch offen | **Notschluss**: wird einmal pro Nacht zwangsweise geschlossen, unabhängig von der Helligkeit |
| Lichtsensor ausgefallen | **Zeit-Fallback**: Die Klappe nutzt die eingestellten Uhrzeiten. In der Übersicht erscheint das rote Kreuz |
| Lichtsensor 15 min ohne gültigen Wert | kontrollierter Neustart, damit sich der I²C-Bus erholt |
| Neustart während einer fälligen Fahrt | **Catch-up**: In den ersten Minuten nach dem Start holt die Klappe verpasste Fahrten nach, im Zeitmodus bis zu 10 Minuten verspätet, im Lichtmodus anhand der aktuellen Helligkeit |
| Fahrt von Hand (Web, Taster, MQTT) | Automatik pausiert: 15 min nach Öffnen über Web oder MQTT, 5 min nach Taster oder Schließen |
| Beide Motoren gleichzeitig | nicht möglich. Die zweite Fahrt wird abgelehnt und protokolliert |

---

## 7. Taster am Gehäuse

| Taster | Kurz drücken | Lang drücken (ab 0,7 s) |
|---|---|---|
| Klappen-Taster | Öffnen, Schließen oder Stopp (Automatik 5 min pausiert) | zweite Türe öffnen, schließen oder stoppen |
| Stalllicht-Taster | Stalllicht an oder aus | – |
| Rot-Taster | Rotlicht aus, sonst Locklicht an oder aus | Rotlicht an (wenn das Stalllicht aus ist) |

---

## 8. Zweite Türe

*Einrichten → Zweite Türe.* Die zweite Türe hat einen eigenen Zeitplan (Helligkeit oder Zeit), aber kein Locklicht. Zusätzlich:

- **Endschalter** für die zweite Türe ein- oder ausschalten.
- **Kalibrierung per Stoppuhr:** „Öffnen messen“ bzw. „Schließen messen“ startet den Motor, „Stopp“ in der Endlage speichert die gemessene Laufzeit. Alternativ die Laufzeiten in Millisekunden direkt eintragen (500–60 000 ms).
- **Eigene Blockade-Schwelle** (0,5–10 A).
- **Notschluss** nach 23 Uhr wie bei der Hauptklappe.

![Einstellungen der zweiten Türe](../assets/vorschau/zweite-tuere.png)

---

## 9. Beleuchtung

- **Locklicht** (RGBW-Streifen): Farbe per Farbwähler, als R/G/B/W-Werte oder Schnellfarbe, Helligkeit 1–100 %. Änderungen sind sofort sichtbar, **Speichern** übernimmt sie dauerhaft.
- **Stalllicht** (Relais): **Auto-Aus nach Zeit** (1–120 min) oder Dauerbetrieb.
- **Rotlicht:** eigener Helligkeitsregler. Es wird über „RGB-Test“ in der Übersicht oder mit langem Druck auf den Rot-Taster eingeschaltet.

---

## 10. Stallklima

*Einrichten → Stallklima.* Drei Quellen stehen zur Wahl:

| Quelle | Woher kommen die Werte? |
|---|---|
| **Shelly BLU H&T (MQTT)** | Ein Gateway (z. B. IP-Symcon) veröffentlicht die Bluetooth-Werte des Shelly unter `symcon/shellyblu/<MAC>`. Die Klappe liest sie über den eingerichteten MQTT-Broker. |
| **BME280 (lokal / ESP-NOW)** | Sensor direkt am I²C-Bus oder ein separater ESP32 als Funksender ([espnow.de.md](espnow.de.md)) |
| **Deaktiviert** | keine Klimaanzeige |

**Sensoren suchen (90 s)** listet alle Shelly-Sensoren, die in dieser Zeit Werte senden. Ein Tipp übernimmt die MAC. Unter **Messwerte veraltet nach** (180–900 s) wird festgelegt, ab wann die Übersicht „Messwerte veraltet“ anzeigt. Bei 20 % Batterie oder weniger erscheint „Batterie schwach“. Verschlüsselte Shelly-Daten werden nicht ausgewertet.

---

## 11. Blockadeerkennung

*Einrichten → Blockadeerkennung.* Der ACS712 misst den Motorstrom. Steigt er beim Fahren um mehr als den eingestellten Schwellwert über den Leerlaufstrom, stoppt der Motor, fährt kurz zurück nach oben und protokolliert „Blockade erkannt“. Die Klappe gilt danach als offen.

- **Live-Messung:** aktueller Strom, eingemessener Leerlaufstrom (Baseline) und höchster gemessener Strom.
- **Schwellwert** 0,5–10 A. Empfehlung: Leerlaufstrom × 4 bis 5.
- Schritt-für-Schritt-Kalibrierung: [blockade.de.md](blockade.de.md).

![Blockadeerkennung mit Live-Messung](../assets/vorschau/blockade.png)

---

## 12. Telegram, MQTT und ESP-NOW

- **Telegram** (*Einrichten → Telegram*): Bot-Token und Chat-ID eintragen. Nachrichten beim Öffnen und Schließen, **Alarm-Deadline** (Klappe zu dieser Uhrzeit noch nicht offen) und **Nacht-Alarm** (Klappe nachts noch offen). **Testnachricht senden** prüft die Einstellungen vor dem Speichern. Details: [telegram.de.md](telegram.de.md).
- **MQTT** (*Einrichten → MQTT*): Broker, Port, Client-ID, Base-Topic, Benutzer und Passwort. **Verbindung testen** prüft die Daten. Status unter `<base>/tele/…`, Befehle unter `<base>/cmnd/…`, z. B. für Home Assistant. Details: [mqtt.de.md](mqtt.de.md).
- **ESP-NOW** (*Einrichten → ESP-NOW*): eigene MAC-Adresse für den Sender-Sketch, BME280-Außensensor und Relais-Knoten mit Online-Status. Details: [espnow.de.md](espnow.de.md).

| Telegram | MQTT | ESP-NOW |
|:--:|:--:|:--:|
| ![Telegram-Einstellungen](../assets/vorschau/telegram.png) | ![MQTT-Einstellungen](../assets/vorschau/mqtt.png) | ![ESP-NOW-Geräte](../assets/vorschau/esp-now.png) |

---

## 13. Protokoll, Systemtest und Simulation

- **Systemtest:** freier Speicher, Firmware, Lichtsensor, Echtzeituhr, BME280, Türposition, MQTT, WLAN-Signal und IP-Adresse, jeweils grün, gelb oder rot.
- **Simulation:** Uhrzeit verschieben (Zeitoffset, Schnellauswahl 06:00 bis 19:00), Helligkeit fest vorgeben oder eine Helligkeitskurve über mehrere Minuten abspielen. Die Automatik reagiert wie im Normalbetrieb. Solange eine Simulation läuft, steht oben ein Warnhinweis. **Echtzeit** setzt die Uhrzeit zurück, **Alles zurücksetzen** beendet jede Simulation.

| Systemtest | Simulation |
|:--:|:--:|
| ![Systemtest](../assets/vorschau/systemtest.png) | ![Simulation von Zeit und Helligkeit](../assets/vorschau/simulation.png) |

---

## 14. Firmware-Update über WLAN

1. In PlatformIO **Build** ausführen. Die Datei liegt unter `.pio/build/esp32-s3-devkitc-1/firmware.bin`.
2. *Einrichten → Firmware*, Datei wählen, **Update starten**.
3. Während des Updates stehen Motor und Licht still. Nach dem Hochladen startet die Klappe neu.

Während des Updates das Gerät nicht ausschalten und das WLAN nicht trennen.

---

## 15. Fehlerbehebung

| Problem | Lösung |
|---|---|
| Build-Fehler `DEVICE_HOSTNAME was not declared` | `src/config.h` wie in Abschnitt 4.2 anlegen |
| Upload schlägt fehl | BOOT halten, RESET drücken, BOOT loslassen, Upload neu starten |
| Weboberfläche nicht erreichbar | IP im seriellen Monitor oder im Router nachsehen. Bei IP `0.0.0.0` einmal neu starten |
| Lichtsensor „Nicht gefunden“ | SDA = GPIO 8, SCL = GPIO 9, 3,3 V, Adresse `0x10` prüfen |
| Uhrzeit falsch nach Neustart | ohne DS3231 nur über NTP. Echtzeituhr nachrüsten oder Internetzugang prüfen |
| Motor dreht nicht | ENA-Jumper am L298N entfernt? 12 V am Treiber? Blockade-Schwelle zu niedrig? |
| Motor stoppt ohne Hindernis | Blockade-Schwelle erhöhen (siehe Kapitel 11) |
| Relais schalten verkehrt | Jumper auf Active HIGH, `RELAY_ON HIGH` in `src/pins.h` |
| Klappe bleibt nach Schließen von Hand den Tag über zu | gewollt bei reiner Lichtautomatik (Nacht-Sperre, Kapitel 6). Von Hand öffnen hebt sie auf |
| Stallklima „Warte auf Shelly“ | MQTT verbunden? MAC richtig? Sendet das Gateway unter `symcon/shellyblu/<MAC>`? |

Weitere Hinweise: [installation.de.md](installation.de.md).

---

## 16. Sicherheit und Datenschutz

- `src/config.h` enthält WLAN-Zugangsdaten. **Nie auf GitHub hochladen.** Die Datei steht in `.gitignore`.
- MQTT- und Telegram-Zugangsdaten liegen nur im Speicher des ESP32, nicht im Quellcode.
- Die Weboberfläche hat keine Anmeldung. Sie gehört ins Heimnetz und darf nicht per Portweiterleitung ins Internet. Für den Zugriff von unterwegs eignen sich ein VPN oder MQTT.
- Keine Cloud nötig. Telegram wird nur genutzt, wenn es eingerichtet ist.

---

## 17. Weitere Dokumente

| Dokument | Inhalt |
|---|---|
| [HW.de.md](HW.de.md) | Bauteile, Pinbelegung, Verkabelung, Schaltplan |
| [installation.de.md](installation.de.md) | Ausführliche Installation und Fehlersuche |
| [architecture.de.md](architecture.de.md) | Aufbau der Software, Lux-Auswertung, Zustandsmaschinen |
| [webinterface.de.md](webinterface.de.md) | Alle Seiten und HTTP-Endpunkte |
| [mqtt.de.md](mqtt.de.md) | MQTT-Topics und Beispiele |
| [telegram.de.md](telegram.de.md) | Telegram-Bot einrichten |
| [espnow.de.md](espnow.de.md) | Außensensor und Relais-Knoten |
| [blockade.de.md](blockade.de.md) | Blockadeerkennung kalibrieren |
| [../CHANGELOG.md](../CHANGELOG.md) | Änderungen je Version |
