# Werkzeuge

| Ordner | Zweck | Aufruf im Projektordner |
|---|---|---|
| `demo/` | Erzeugt `demo.html` aus der echten Weboberfläche in `src/web/` | `python tools/demo/build_demo.py` |
| `docs/` | Erzeugt `docs/ANLEITUNG.pdf` aus `docs/ANLEITUNG.md` und `docs/KURZANLEITUNG.pdf` aus `tools/docs/kurzanleitung.html` | `python tools/docs/build_pdfs.py` |

**Demo:** benötigt Python 3, `g++` oder `clang++` und `git`. Die Web-Dateien werden mit Ersatz-Headern (`demo/stubs/`) für den PC übersetzt. `demo/demo_state.cpp` legt die Beispielwerte fest und ruft jede Seite einmal auf, `demo/simulator.js` beantwortet im Browser die Anfragen der Seiten. Nach Änderungen an der Weboberfläche einfach neu erzeugen. Die GitHub Action meldet eine Warnung, wenn `demo.html` nicht mehr zur Firmware passt.

**PDFs:** benötigt `pip install markdown playwright` und `playwright install chromium` (oder `CHROME=/pfad/zu/chrome`). Die Bildschirmfotos kommen aus `assets/vorschau/`.

**Bildschirmfotos neu aufnehmen:** `demo.html` im Browser öffnen, gewünschten Zustand einstellen und die Smartphone-Ansicht fotografieren (Breite 390 px, doppelte Auflösung).
