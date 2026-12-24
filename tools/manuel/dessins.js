// SPDX-License-Identifier: MPL-2.0
// TAWA: tools/manuel/dessins.html's figures -> docs/img/manuel/NAME.png (Playwright's Chromium).   node tools/manuel/dessins.js
const { chromium } = require("playwright"), http = require("http"), fs = require("fs"), path = require("path");
const ROOT = path.resolve(__dirname, "../.."), TYPE = { ".html": "text/html", ".js": "text/javascript", ".png": "image/png", ".ttf": "font/ttf" };
(async () => {
  const s = http.createServer((q, r) => { const f = path.join(ROOT, path.normalize(q.url)); r.setHeader("content-type", TYPE[path.extname(f)] || "text/plain"); fs.readFile(f, (e, d) => { r.statusCode = e ? 404 : 200; r.end(d); }); }).listen(0, "127.0.0.1");
  await new Promise((ok) => s.on("listening", ok));
  const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1100, height: 900 }, deviceScaleFactor: 1.5 });
  p.on("pageerror", (e) => { console.error(e.message); process.exitCode = 1; });
  await p.goto(`http://127.0.0.1:${s.address().port}/tools/manuel/dessins.html`);
  await p.waitForSelector("body[data-ok]", { state: "attached", timeout: 15000 });
  for (const f of await p.locator("figure").all()) await f.screenshot({ path: `${ROOT}/docs/img/manuel/${await f.getAttribute("id")}.png` });
  await b.close(); s.close();
})();
