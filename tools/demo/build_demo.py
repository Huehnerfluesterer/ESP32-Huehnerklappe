#!/usr/bin/env python3
"""Erzeugt demo.html aus der echten Weboberfläche der Firmware.

Ablauf:
  1. Die Web-Handler aus src/web/*.cpp werden mit kleinen Ersatz-Headern
     (tools/demo/stubs) für den PC übersetzt.
  2. Das Programm ruft jede Seite einmal auf und speichert das HTML,
     genau so, wie der ESP32 es ausliefern würde (Demo-Werte aus demo_state.cpp).
  3. Die Seiten, das App-Icon und der Simulator (simulator.js) werden in
     demo_template.html eingesetzt -> demo.html im Projektordner.

Aufruf im Projektordner:  python tools/demo/build_demo.py
Benötigt: g++ (C++17) und git (holt ArduinoJson beim ersten Lauf).
"""
import base64, json, pathlib, re, shutil, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
HERE = pathlib.Path(__file__).resolve().parent
CACHE = HERE / ".cache"
AJ_VERSION = "v7.4.2"


def run(cmd, **kw):
    print("+", " ".join(str(c) for c in cmd))
    subprocess.run(cmd, check=True, **kw)


def arduinojson():
    target = CACHE / "ArduinoJson"
    if not (target / "src" / "ArduinoJson.h").exists():
        CACHE.mkdir(exist_ok=True)
        run(["git", "clone", "-q", "--depth", "1", "--branch", AJ_VERSION,
             "https://github.com/bblanchon/ArduinoJson.git", str(target)])
    return target / "src"


def fw_version():
    m = re.search(r'FW_VERSION\s*=\s*"([^"]+)"', (ROOT / "src/main.cpp").read_text(encoding="utf-8"))
    return m.group(1) if m else "?"


def icon_data_uri():
    s = (ROOT / "src/icons.h").read_text(encoding="utf-8")
    m = re.search(r"icon192_png\[\] PROGMEM = \{(.*?)\};", s, re.S)
    data = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{2})", m.group(1)))
    return "data:image/png;base64," + base64.b64encode(data).decode()


def render_pages(tmp):
    cxx = shutil.which("g++") or shutil.which("clang++")
    if not cxx:
        sys.exit("Kein C++-Compiler gefunden (g++ oder clang++).")
    flags = ["-std=gnu++17", "-w", "-O0", f"-I{HERE/'stubs'}", f"-I{arduinojson()}", f"-I{ROOT/'src'}",
             "-DARDUINOJSON_ENABLE_ARDUINO_STRING=1", "-DARDUINOJSON_ENABLE_PROGMEM=0",
             "-DARDUINOJSON_ENABLE_ARDUINO_STREAM=0", "-DARDUINOJSON_ENABLE_ARDUINO_PRINT=0"]
    sources = sorted((ROOT / "src/web").glob("*.cpp")) + [HERE / "demo_state.cpp"]
    exe = tmp / "render"
    run([cxx, *flags, *map(str, sources), "-o", str(exe)])
    out = tmp / "pages"; out.mkdir()
    run([str(exe), str(out)])
    return {p.stem: p.read_text(encoding="utf-8") for p in sorted(out.glob("*.html"))}


def main():
    fw = fw_version()
    with tempfile.TemporaryDirectory() as t:
        pages = render_pages(pathlib.Path(t))
    tpl = (HERE / "demo_template.html").read_text(encoding="utf-8")
    sim = (HERE / "simulator.js").read_text(encoding="utf-8")
    pages_json = json.dumps(pages, ensure_ascii=False).replace("</", "<\\/")
    html = (tpl.replace("__SIM__", sim)
               .replace("__PAGES__", pages_json)
               .replace("__ICON__", icon_data_uri())
               .replace("__FW__", fw))
    target = ROOT / "demo.html"
    target.write_text(html, encoding="utf-8")
    print(f"demo.html geschrieben: {len(pages)} Seiten, Firmware {fw}, {target.stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
