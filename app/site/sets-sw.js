// SPDX-License-Identifier: MPL-2.0
// TAWA sets offline (sets.html registers it, its scope "sets": the site's other pages are left alone). Every file the
// page needs is answered from the cache at once, then fetched again in the background; the page itself from the network
// first (2 s at most, else the cache): what's new is there at the first opening.
const C = "tawa-sets", FILES = ["sets.html", "sets.webmanifest", "sets-192.png", "sets-512.png", "tawa_bark.png",
  "tawa_splash.png", "RubikWetPaint-Regular.ttf", "qrcode.js"];
self.addEventListener("install", (e) => { self.skipWaiting(); e.waitUntil(caches.open(C).then((c) => c.addAll(FILES))); });
self.addEventListener("activate", (e) => e.waitUntil(self.clients.claim()));
self.addEventListener("fetch", (e) => {
  const u = new URL(e.request.url);
  if (e.request.method !== "GET" || u.origin !== location.origin) return;
  e.respondWith(caches.open(C).then(async (c) => {
    const hit = await c.match(e.request, { ignoreSearch: true });
    const net = fetch(e.request, { cache: "no-cache" }).then((r) => { if (r.ok) c.put(e.request, r.clone()); return r; });
    if (!hit) return net;
    e.waitUntil(net.catch(() => {}));
    if (e.request.mode !== "navigate") return hit;
    return Promise.race([net.then((r) => (r.ok ? r : hit), () => hit), new Promise((ok) => setTimeout(ok, 2000, hit))]);
  }));
});
