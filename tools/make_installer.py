#!/usr/bin/env python3
"""TAWA's (or ALL NIGHTER's) installer: one HTML file with the package inside, opened in Chrome or Edge, nothing to host.

fm1-base's web installer (base/web/installer.html) as base/tools/make_site.py fills it, but the package is a data: URL
in the page instead of a file beside it, and without the site's extras (m-bootloader, the backup page's links).

  tools/make_installer.py app/build/tawa.fwsc app/build/tawa-installer.html [VERSION [APP_DIR]]
  (APP_DIR: the firmware's directory, its fm1.toml; app, TAWA, by default; allnighter)
"""
import base64
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "base" / "tools"))
from make_site import product_of, read_conf, strip_module  # noqa: E402

pkg, out = Path(sys.argv[1]), Path(sys.argv[2])
version = sys.argv[3] if len(sys.argv) > 3 else "dev"
raw = pkg.read_bytes()
if b"FELUCCA-LOADER-1" not in raw:
    raise SystemExit(f"{pkg}: no update loader in it")
conf = read_conf(ROOT / (sys.argv[4] if len(sys.argv) > 4 else "app") / "fm1.toml")
title = conf.get("title", conf["name"])
web = ROOT / "base" / "web"
html = (web / "installer.html").read_text(encoding="utf-8")
lib = "\n".join(strip_module((web / f).read_text(encoding="utf-8")) for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
meta = json.dumps({"version": version, "product": product_of(raw), "backup": False, "res": None, "boot": None,
                   "pkg": "data:application/octet-stream;base64," + base64.b64encode(raw).decode()})
repo = conf.get("repo", "")
for key, val in (("RES", f"{title}'s data"), ("RES_JA", f"{title} のデータ"), ("NAME", title), ("REPO", repo),
                 ("REPO_SHORT", repo.split("://")[-1]), ("LICENSE", conf.get("licence", "MPL-2.0")),
                 ("CREDITS", " " + conf.get("credits", ""))):
    html = html.replace("{{" + key + "}}", val)
for mark in ("/*LIB*/", "/*META*/", "/*APP*/"):
    if html.count(mark) != 1:
        raise SystemExit(f"base/web/installer.html must contain {mark} once")
html = html.replace("/*LIB*/", lib).replace("/*META*/", meta).replace("/*APP*/", "null")
site = ROOT / (sys.argv[4] if len(sys.argv) > 4 else "app") / "site"
if (site / "theme.css").exists():         # the firmware's own look (ALL NIGHTER's "Nuit d'extase"): after the page's
    css = re.sub(r"url\(([\w-]+\.png)\)",     # styles, its pictures inside (one file, nothing to host)
                 lambda m: "url(data:image/png;base64," + base64.b64encode((site / m.group(1)).read_bytes()).decode() + ")",
                 (site / "theme.css").read_text(encoding="utf-8"))
    html = html.replace("</head>", "<style>\n" + css + "</style>\n</head>", 1)
    if (site / "theme.html").exists():
        html = html.replace("<body>", "<body>\n" + (site / "theme.html").read_text(encoding="utf-8"), 1)
if re.search(r"{{[A-Z_]+}}", html):
    raise SystemExit("installer.html: a placeholder left unfilled")
out.write_text(html, encoding="utf-8")
print(f"installer {out}  {out.stat().st_size} B, {product_of(raw)} {version}")
