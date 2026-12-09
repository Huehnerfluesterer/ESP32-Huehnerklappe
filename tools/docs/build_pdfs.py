#!/usr/bin/env python3
"""Erzeugt docs/ANLEITUNG.pdf (aus docs/ANLEITUNG.md) und docs/KURZANLEITUNG.pdf.

Aufruf im Projektordner:  python tools/docs/build_pdfs.py
Benötigt: pip install markdown playwright  und  playwright install chromium
(oder eine vorhandene Chrome-Installation über CHROME=/pfad/zu/chrome).
"""
import asyncio, os, pathlib, re
import markdown
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
HERE = pathlib.Path(__file__).resolve().parent
REPO = "https://github.com/Huehnerfluesterer/ESP32-Huehnerklappe/blob/main/"

CSS = """
@page{size:A4;margin:16mm 15mm 17mm}
:root{--text:#383b2d;--muted:#6d6a5c;--green:#536238;--brand:#626e43;--border:#dcd4c4;--soft:#f3f0e7}
body{color:var(--text);font:10.5pt/1.5 system-ui,"Segoe UI",Arial,sans-serif;margin:0}
h1{font-size:21pt;letter-spacing:-.4px;margin:0 0 8px;color:var(--text);border-bottom:2px solid var(--brand);padding-bottom:6px}
h2{font-size:14.5pt;color:var(--green);margin:20px 0 6px;break-after:avoid}
h3{font-size:11.5pt;margin:12px 0 4px;break-after:avoid}
p,li{orphans:3;widows:3}
a{color:var(--green);text-decoration:none}
hr{border:0;border-top:1px solid var(--border);margin:14px 0}
code{font-size:9pt;background:var(--soft);padding:1px 4px;border-radius:3px}
pre{background:var(--soft);padding:8px 10px;border-radius:5px;font-size:9pt;break-inside:avoid;white-space:pre-wrap}
pre code{background:none;padding:0}
blockquote{margin:8px 0;padding:6px 10px;border-left:3px solid var(--brand);background:var(--soft)}
table{border-collapse:collapse;width:100%;margin:6px 0 10px;font-size:9.6pt;break-inside:avoid}
th,td{border-bottom:1px solid var(--border);padding:4px 6px;text-align:left;vertical-align:top}
th{background:var(--soft)}
table:has(img){table-layout:fixed}
td img{width:100%;height:300px;object-fit:cover;object-position:top;border:1px solid var(--border);border-radius:5px}
p>img{display:block;width:46%;height:300px;object-fit:cover;object-position:top;border:1px solid var(--border);border-radius:5px}
p>img[src*='demo-browser']{width:100%;height:auto}
.cover{display:flex;align-items:center;gap:12px;margin-bottom:6px}
.cover img{width:54px;height:54px}
"""


def md_to_html(md_path: pathlib.Path, title: str) -> str:
    text = md_path.read_text(encoding="utf-8")
    # Bilder: Pfade relativ zu tools/docs/ umschreiben
    text = text.replace("](../assets/", "](../../assets/")
    # Links auf andere Markdown-Dateien zeigen im PDF auf GitHub
    def fix(m):
        target = m.group(2)
        if target.startswith(("http", "#", "mailto:")) or target.endswith(".pdf"):
            return m.group(0)
        path = os.path.normpath(os.path.join("docs", target)).replace("\\", "/")
        return f"[{m.group(1)}]({REPO}{path})"
    text = re.sub(r"(?<!!)\[([^\]]+)\]\(([^)]+)\)", fix, text)
    body = markdown.markdown(text, extensions=["tables", "fenced_code", "sane_lists"])
    # Inhaltsverzeichnis mit Ankern funktioniert im PDF nicht zuverlässig -> entfernen
    body = re.sub(r"<h2>Inhalt</h2>\s*<ol>.*?</ol>\s*<hr />", "", body, flags=re.S)
    cover = '<div class="cover"><img src="../../assets/branding/cooptronic-icon-192.png" alt=""></div>'
    return f'<!doctype html><html lang="de"><head><meta charset="utf-8"><title>{title}</title><style>{CSS}</style></head><body>{cover}{body}</body></html>'


async def render(page, html_file: pathlib.Path, pdf: pathlib.Path, footer: bool):
    await page.goto(html_file.as_uri())
    await page.wait_for_load_state("networkidle")
    opts = dict(path=str(pdf), format="A4", print_background=True, prefer_css_page_size=True)
    if footer:
        opts.update(display_header_footer=True, header_template="<span></span>",
                    footer_template='<div style="font:8px system-ui;color:#888;width:100%;text-align:center">CoopTronic 5.1.3 · Seite <span class="pageNumber"></span> von <span class="totalPages"></span></div>')
    await page.pdf(**opts)
    print("geschrieben:", pdf.relative_to(ROOT))


async def main():
    tmp = HERE / "_anleitung.html"
    tmp.write_text(md_to_html(ROOT / "docs/ANLEITUNG.md", "CoopTronic 5.1.3 – Anleitung"), encoding="utf-8")
    async with async_playwright() as p:
        kw = {"executable_path": os.environ["CHROME"]} if os.environ.get("CHROME") else {}
        browser = await p.chromium.launch(args=["--no-sandbox"], **kw)
        page = await browser.new_page(locale="de-DE")
        await render(page, tmp, ROOT / "docs/ANLEITUNG.pdf", footer=True)
        await render(page, HERE / "kurzanleitung.html", ROOT / "docs/KURZANLEITUNG.pdf", footer=False)
        await browser.close()
    tmp.unlink()


if __name__ == "__main__":
    asyncio.run(main())
