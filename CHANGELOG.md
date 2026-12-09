# CoopTronic – Änderungen

Die Versionsnummer steht in `src/main.cpp` (`FW_VERSION`). Frühere Stände sind nur grob dokumentiert, weil sie ohne Änderungsliste eingecheckt wurden.

## Dokumentation und Browser-Demo (2026-12-09, Firmware unverändert 5.1.3)

- **Interaktive Browser-Demo** `demo.html`: echte Weboberfläche aller 16 Seiten, Simulation von Uhrzeit, Helligkeit, Stallklima, Tastern und Störungen, acht Szenarien. Online über GitHub Pages, offline per Doppelklick.
- **Werkzeug `tools/demo/build_demo.py`**: übersetzt die Web-Dateien aus `src/web/` für den PC und erzeugt die Demo daraus neu. Die Seiten in der Demo bleiben damit immer auf dem Stand der Firmware.
- **Projektseite** `index.html` für GitHub Pages.
- **Neue Anleitung** `docs/ANLEITUNG.md` mit Bildschirmfotos aller Seiten, als PDF `docs/ANLEITUNG.pdf`, dazu eine einseitige **Kurzanleitung** `docs/KURZANLEITUNG.pdf`.
- **Bildschirmfotos** aller Seiten unter `assets/vorschau/`, App-Symbol unter `assets/branding/`.
- **README** neu gegliedert: Demo, Funktionen mit Bildern, Installation in vier Schritten, Projektaufbau.
- `docs/webinterface.de.md` um Stallklima, Zweite Türe und die neuen Endpunkte ergänzt, Versionsangaben in allen Dokumenten auf 5.1.3 gebracht.
- **GitHub Actions** (`.github/workflows/build.yml`): kompiliert die Firmware mit PlatformIO und prüft, ob `demo.html` zur Weboberfläche passt.

## 5.1.3 (2026-12-09)

- **Stallklima über Shelly BLU H&T:** neue Seite *Einrichten → Stallklima*. Quelle wählbar: Shelly über MQTT (`symcon/shellyblu/<MAC>`), BME280 lokal oder per ESP-NOW, oder aus. Sensorsuche (90 s), Zeitlimit für veraltete Werte, Anzeige von Batterie und Funkpegel im Stallmonitor.
- **Übersicht neu gestaltet:** kompakte Karten für Hauptklappe, Beleuchtung, Stallmonitor und zweite Türe, aufklappbares Protokoll und Betriebsdetails, Restlaufzeit des Locklichts.
- **Notschluss-Sicherheitsnetz:** Ist eine Klappe nach 23 Uhr noch offen, wird sie einmal pro Nacht zwangsweise geschlossen, unabhängig von der Helligkeit. Gilt für beide Klappen.
- **Vorlicht beim Schließen zuverlässiger:** Startet spätestens 20 lx über der Schließschwelle, auch wenn die Prognose nicht anspringt. Es bleibt an, solange es dämmrig ist (Notbremse nach 3 h nur, wenn es wieder hell ist). Vor 15 Uhr startet es nicht mehr durch Wolken am Morgen.
- **Catch-up nach Neustart** wartet im Lichtmodus auf einen gültigen Messwert, statt die Nachholfahrt zu überspringen.
- **Lichtsensor VEML7700:** getrennte Wiederholversuche für „antwortet nicht“ und „liefert falsche Werte“. Nach 15 Minuten Dauerausfall startet die Klappe kontrolliert neu.
- MQTT-Anbindung erweitert (Stallklima, Statusfelder).

## 5.0.2 (2026-06-09)

- Weboberfläche: Seitenwechsel ohne Neuladen (schneller auf dem iPhone), Einfachmodus-Schalter korrigiert.

## 4.0.1 (2026-05-06)

- Korrekturen am Lichtsensor VEML7700.

## 3.0.16 – 3.0.17 (2026-04-14 bis 2026-04-18)

- Erste vollständig dokumentierte Fassung (Dokumente unter `docs/`).

## 1.0.16 (2026-04-01)

- Erster Stand im Repository.
