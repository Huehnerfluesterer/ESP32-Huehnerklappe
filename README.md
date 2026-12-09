# CoopTronic – automatische Hühnerklappe 5.1.3

[![Build](https://github.com/Huehnerfluesterer/ESP32-Huehnerklappe/actions/workflows/build.yml/badge.svg)](https://github.com/Huehnerfluesterer/ESP32-Huehnerklappe/actions/workflows/build.yml)

<img src="assets/branding/cooptronic-icon-192.png" alt="CoopTronic-Logo: Huhn auf gelbem Kreis" width="96" align="right">

Automatische Hühnerklappe mit **ESP32-S3**: öffnet und schließt nach Helligkeit oder Uhrzeit, lockt die Hühner mit Licht in den Stall, steuert eine zweite Türe, zeigt das Stallklima und meldet sich per Telegram. Bedient wird alles über eine Weboberfläche im Browser, die sich als App auf dem Handy ablegen lässt.

[**Interaktive Demo**](https://huehnerfluesterer.github.io/ESP32-Huehnerklappe/demo.html) · [**Kurzanleitung (1 Seite)**](docs/KURZANLEITUNG.pdf) · [**Anleitung (PDF)**](docs/ANLEITUNG.pdf) · [**Anleitung als Markdown**](docs/ANLEITUNG.md) · [Änderungen](CHANGELOG.md)

> **Status:** Firmware **5.1.3** (`src/main.cpp`). Die Bildschirmfotos stammen aus der Browser-Demo und zeigen die echte Weboberfläche mit erfundenen Beispielwerten.

## Ohne Hardware ausprobieren

![Browser-Demo: Smartphone-Ansicht der Klappe und Bedienfeld mit Szenarien](assets/vorschau/demo-browser.png)

[**CoopTronic direkt im Browser testen**](https://huehnerfluesterer.github.io/ESP32-Huehnerklappe/demo.html)

Die Demo zeigt die **echte Weboberfläche** aus der Firmware, alle 16 Seiten anklickbar. Rechts stellst du Uhrzeit, Helligkeit und Stallklima ein, drückst die Taster am Gehäuse oder spielst ein Szenario durch: **Morgendämmerung**, **Abenddämmerung**, **Blockade beim Schließen**, **Lichtsensor ausgefallen**, **Frostnacht** oder **Klappe nicht erreichbar**. Im Zeitraffer siehst du in wenigen Sekunden, wie das Vorlicht angeht, die Schließverzögerung läuft und die Klappe fährt.

**Hinweis:** Die Demo nutzt nur erfundene Werte und verbindet sich mit keinem Gerät. Die Seiten kommen unverändert aus `src/web/`, die Automatik dahinter ist für den Browser vereinfacht nachgebildet. Mehr dazu in der [Demo-Anleitung](DEMO_ANLEITUNG.md).

## Die Weboberfläche

| Übersicht | Klappe fährt | Dunkles Erscheinungsbild |
|:--:|:--:|:--:|
| ![Übersicht mit offener Klappe, Locklicht und Stallmonitor](assets/vorschau/uebersicht.png) | ![Klappe in Bewegung mit Fortschrittsbalken und Automatikpause](assets/vorschau/uebersicht-faehrt.png) | ![Übersicht im dunklen Erscheinungsbild](assets/vorschau/uebersicht-dunkel.png) |

Vier Bereiche sind immer oben erreichbar: **Übersicht**, **Zeitplan**, **Protokoll** und **Einrichten**. Die Übersicht zeigt die Hauptklappe mit Fortschrittsbalken und nächster Aktion, Locklicht und Stalllicht mit Restlaufzeit, das Stallklima, die Helligkeit und die zweite Türe. Sie aktualisiert sich alle 5 Sekunden von selbst.

## Funktionen

### 🌅 Licht- und Zeitautomatik

![Zeitplan mit Öffnungs-Einstellungen](assets/vorschau/zeitplan.png)

Öffnen und Schließen haben je einen eigenen Modus: **Helligkeit** (Lichtsensor VEML7700) oder **Zeit**. Dazu kommen eine Schließverzögerung (0–45 min), damit die Hühner abends sicher drin sind, und eine **Nacht-Sperre**, die nach dem Schließen bis zum Morgen gilt. Sicherheitsnetze: **Notschluss** nach 23 Uhr, **Zeit-Fallback** bei Sensorausfall, **Catch-up** verpasster Fahrten nach einem Neustart. Nach einer Fahrt von Hand pausiert die Automatik 5 bzw. 15 Minuten.

### 💡 Locklicht, Stalllicht, Rotlicht

![Beleuchtung: Farbe, Helligkeit und Stalllicht](assets/vorschau/beleuchtung.png)

Das **Locklicht** (RGBW-Streifen) geht vor dem Öffnen und Schließen an und läuft danach nach. Abends startet es per Prognose oder spätestens kurz über der Schließschwelle. Farbe und Helligkeit sind live einstellbar. Das **Stalllicht** (Relais) schaltet sich auf Wunsch nach 1–120 Minuten ab, das **Rotlicht** hat einen eigenen Helligkeitsregler.

### 🌡 Stallklima

![Stallklima mit Shelly-Zuordnung](assets/vorschau/stallklima.png)

Temperatur und Luftfeuchte kommen von einem **Shelly BLU H&T** (über MQTT, mit Batterie und Funkpegel), von einem **BME280** direkt am ESP32 oder per **ESP-NOW** von einem Außensensor. Die Sensorsuche findet Shelly-Sensoren in 90 Sekunden. Veraltete Werte und schwache Batterien werden angezeigt.

### 🚪 Zweite Türe

![Einstellungen der zweiten Türe](assets/vorschau/zweite-tuere.png)

Eigener Zeitplan, eigene Endschalter, Kalibrierung per Stoppuhr und eigene Blockade-Schwelle. Beide Motoren fahren nie gleichzeitig.

### ⚡ Blockadeerkennung

![Blockadeerkennung mit Live-Messung](assets/vorschau/blockade.png)

Ein ACS712 misst den Motorstrom. Klemmt etwas, stoppt die Klappe, fährt zurück und protokolliert die Blockade. Live-Strom, Leerlaufstrom und Spitzenwert stehen auf der Seite.

### 📋 Protokoll und Diagnose

| Protokoll | Systemtest | Simulation |
|:--:|:--:|:--:|
| ![Logbuch mit Suche und Filter](assets/vorschau/protokoll.png) | ![Systemtest mit Sensoren und Netzwerk](assets/vorschau/systemtest.png) | ![Simulation von Uhrzeit und Helligkeit](assets/vorschau/simulation.png) |

Jede Fahrt steht mit Grund und Helligkeit im **Protokoll**, mit Suche, Filter nach Warnungen und Fehlern und Download. Der **Systemtest** prüft Sensoren, Uhr und Netzwerk. Mit der **Simulation** lassen sich Uhrzeit und Helligkeit vorgeben, um die Automatik ohne Warten auf die Dämmerung zu testen.

### 📡 Anbindung

| Telegram | MQTT | ESP-NOW |
|:--:|:--:|:--:|
| ![Telegram-Einstellungen](assets/vorschau/telegram.png) | ![MQTT-Einstellungen](assets/vorschau/mqtt.png) | ![ESP-NOW-Geräte](assets/vorschau/esp-now.png) |

- **Telegram:** Nachricht beim Öffnen und Schließen, Alarm, wenn die Klappe morgens nicht offen ist oder nachts noch offen steht.
- **MQTT:** vollständiger Status, einzelne Zustände (retained) und Befehle, z. B. für Home Assistant oder IP-Symcon.
- **ESP-NOW:** BME280-Außensensor und ein Relais-Knoten, der mit der Klappe mitschaltet.
- **Update über WLAN** auf der Seite *Firmware*.

## Installation in vier Schritten

1. **Hardware verkabeln** nach [docs/HW.de.md](docs/HW.de.md): ESP32-S3-DevKitC-1-N16R8, L298N mit 12-V-Getriebemotor, VEML7700, Relaismodul, Taster, optional DS3231, RGBW-Streifen, ACS712, Endschalter, zweiter Motor.
2. **`src/config.h` anlegen** mit WLAN-Zugang und Gerätenamen:
   ```cpp
   #pragma once
   #define WIFI_SSID        "Dein_WLAN"
   #define WIFI_PASSWORD    "Dein_WLAN_Passwort"
   #define DEVICE_HOSTNAME  "klappe"
   ```
3. **Flashen** mit VS Code und PlatformIO (**Upload**), danach `http://klappe.local` öffnen.
4. **Einrichten:** Laufzeit einlernen (*Einrichten → Kalibrierung*), Zeitplan wählen, Beleuchtung und optional Stallklima, Telegram und MQTT einstellen.

Ausführlich mit Fehlersuche: [**Anleitung**](docs/ANLEITUNG.md) · [PDF](docs/ANLEITUNG.pdf) · [installation.de.md](docs/installation.de.md)

**Sicherheit:** `src/config.h` enthält WLAN-Zugangsdaten und steht in `.gitignore`. **Niemals nach GitHub hochladen**, auch nicht in Screenshots oder Logdateien. Die Weboberfläche hat keine Anmeldung und gehört ins Heimnetz, nicht per Portweiterleitung ins Internet.

## Dokumentation

| Dokument | Inhalt |
|---|---|
| [docs/ANLEITUNG.md](docs/ANLEITUNG.md) | Installation und Bedienung mit Bildern ([PDF](docs/ANLEITUNG.pdf), [Kurzanleitung](docs/KURZANLEITUNG.pdf)) |
| [docs/HW.de.md](docs/HW.de.md) | Bauteile, Pinbelegung, Verkabelung, [Schaltplan](docs/schaltplan.svg) |
| [docs/installation.de.md](docs/installation.de.md) | Installation, Flashen, Fehlersuche |
| [docs/architecture.de.md](docs/architecture.de.md) | Software-Architektur, Loop, Automatik |
| [docs/webinterface.de.md](docs/webinterface.de.md) | Alle Seiten und HTTP-Endpunkte |
| [docs/mqtt.de.md](docs/mqtt.de.md) | MQTT-Topics, Payloads, Home Assistant |
| [docs/telegram.de.md](docs/telegram.de.md) | Telegram-Benachrichtigungen |
| [docs/espnow.de.md](docs/espnow.de.md) | ESP-NOW-Außensensor und Relais-Knoten |
| [docs/blockade.de.md](docs/blockade.de.md) | Blockadeerkennung kalibrieren |
| [DEMO_ANLEITUNG.md](DEMO_ANLEITUNG.md) | Browser-Demo bedienen und neu erzeugen |

## Projektaufbau

```text
.
├── README.md
├── index.html               # Projektseite (GitHub Pages)
├── demo.html                # Interaktive Browser-Demo, aus src/web/ erzeugt
├── DEMO_ANLEITUNG.md
├── CHANGELOG.md
├── platformio.ini
├── partitions_16mb_ota.csv  # 2 × OTA-App, LittleFS
├── boards/                  # Board-Profile ESP32-S3 N16R8 / N16R2
├── src/                     # Firmware (Automatik, Motor, Licht, MQTT, Telegram …)
│   └── web/                 # Weboberfläche
├── include/                 # config.example.h (nur Platzhalter)
├── ESP-NOW/                 # Sender-Sketch BME280, Relais-Knoten ESP32-C3
├── tools/demo/              # Werkzeug: Demo aus der Weboberfläche erzeugen
├── assets/
│   ├── branding/            # App-Symbol
│   └── vorschau/            # Bildschirmfotos aller Seiten
├── docs/                    # Anleitungen (Markdown und PDF), Schaltplan
└── .github/workflows/       # Build: Firmware (PlatformIO) und Demo
```

## Technische Eckdaten

| | |
|---|---|
| Mikrocontroller | ESP32-S3-DevKitC-1-N16R8 (16 MB Flash, 8 MB OPI-PSRAM) |
| Motor | 12-V-Getriebemotor an L298N, Endlagen über Laufzeit oder Endschalter |
| Sensoren | VEML7700 (Licht), DS3231 (Uhr, optional, sonst NTP), BME280 oder Shelly BLU H&T (Klima), ACS712 (Strom) |
| Ausgänge | 2 Relais (Locklicht, Stalllicht, Active HIGH), 4 PWM-Kanäle für RGBW über IRLZ44N |
| Netzwerk | WLAN mit mDNS (`http://klappe.local`), MQTT, Telegram, ESP-NOW, OTA-Update |
| Robustheit | Task-Watchdog (30 s), I/O-Safe-State während OTA, kontrollierter Neustart bei Sensor-Dauerausfall |
| Speicher | Einstellungen im EEPROM bzw. NVS, Logbuch in LittleFS |

Pinbelegung, gesperrte GPIOs und Hinweise zu Relais, RGBW-Streifen, Watchdog und Partitionstabelle: [docs/HW.de.md](docs/HW.de.md) und [docs/architecture.de.md](docs/architecture.de.md).

## Version

**CoopTronic 5.1.3** · [Änderungsübersicht](CHANGELOG.md)
