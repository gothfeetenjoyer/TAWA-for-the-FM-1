// SPDX-License-Identifier: MPL-2.0
// TAWA sets against a fake FM-1 (app/ui/main.c set_sysex's answers): sh tests/site/run.sh
const { chromium, devices } = require('playwright');
const port = process.argv[2] || '8766', shots = process.argv[3] || '', url = `http://127.0.0.1:${port}/sets.html`;
let fails = 0;
const ok = (c, what) => { console.log((c ? 'ok   ' : 'FAIL ') + what); if (!c) fails++; };

/* the FM-1: INFO, NOW, PLAY, KEY, KEEP, FREE, QUEUE (level 2: fm.level), SCENE and the glide (level 3), KIT and HOLD (level 4: fm.kd, fm.kk, fm.mine), SCREEN (level 5), the switches kept (level 7: fm.own), what it plays in `fm.b`; its bar clock moved
   by the test (fm.bars(n)); fm.real: a drop waits for its build (else a sound sent is in at once, as the older checks
   expect); every frame the page sent in fm.raw (replayed in the simulator by run.sh) */
function fake() {
  const pack7 = (b) => { const o = []; for (let i = 0; i < b.length; i += 7) { const g = b.slice(i, i + 7); let h = 0; g.forEach((x, j) => h |= (x >> 7 & 1) << j); o.push(h, ...g.map((x) => x & 127)); } return o; };
  const unpack7 = (s) => { const o = []; for (let i = 0; i < s.length; i += 8) for (let j = 1; j < 8 && i + j < s.length; j++) o.push(s[i + j] | (s[i] >> (j - 1) & 1) << 7); return o; };
  const DB = [0, 1, 2, 4, 8];
  const fm = window.fm = { level: 7, gl: 0, mine: 0, kd: Array(233).fill(0), kk: Array(144).fill(0), arm: null, real: 0, barn: 0, step: 0, pc: 0, pend: null, raw: [], b: Array.from({ length: 28 }, (_, i) => [0x54, 60, 50, 50, 20, 5, 1, 0, 0x34, 0x12, 4, 0, 0, 0, 5, 0x41][i] || 0), tempo: 1750, keys: Array(15).fill(null), sent: [] };
  const inp = { name: 'TAWA FM-1', onmidimessage: null };
  const answer = (cmd, code, data) => setTimeout(() => inp.onmidimessage && inp.onmidimessage({ data: Uint8Array.from([0xf0, 0x7d, 0x43, 0x48, 0x70 | cmd, code, ...pack7(data), 0xf7]) }), 3);
  const left = () => (fm.pend ? fm.pend.at - fm.barn : 0);
  const land = () => { const k = fm.pend.kit; if (k) { if (k[0] & 1) { fm.kd = k.slice(1, 234); fm.mine = 1; } fm.kk = k.slice(234, 378); } fm.gl = 0; fm.b = fm.pend.b; if (fm.pend.bpm) fm.tempo = fm.pend.bpm; fm.pend = null; fm.pc = 0; };
  fm.bars = (n) => { for (let i = 0; i < n; i++) { fm.barn++;
    if (fm.pc === 2 && left() <= 1) land(); else if (fm.pc === 3 && left() <= fm.pend.bb + 1) fm.pc = 1; else if (fm.pc === 1 && left() <= 1) land(); } };
  /* the screen (level 5: SCREEN): fm.img (240 x 240 RGB565, else red with a green 4-pixel run at 10, 20 and row 30 a
     colour a pixel, too long for one answer), every row changed once (version 1), 300 bytes an answer at most, a row
     cut where it fills; fm.scr counts the asks */
  const scrPx = (y, x) => (fm.img ? fm.img[y * 240 + x] : y === 30 ? (x * 2654435761 >>> 16) | 1 : y === 20 && x >= 10 && x < 14 ? 0x07e0 : 0xf800);
  const scrCode = (y, x, room) => { const o = [];
    while (x < 240 && o.length + 3 <= room) { const c = scrPx(y, x); let n = 1; while (x + n < 240 && scrPx(y, x + n) === c && n < 64) n++; o.push(0xc0 | (n - 1), c >> 8, c & 255); x += n; }
    return [o, x]; };
  fm.scr = 0; fm.midi = (a) => setTimeout(() => inp.onmidimessage && inp.onmidimessage({ data: Uint8Array.from(a) }), 3);
  const out = { name: 'TAWA FM-1', state: 'connected', send(d) {
    const cmd = d[4] & 15, u = unpack7(Array.from(d.slice(5, d.length - 1)));
    fm.sent.push([cmd, ...u]); fm.raw.push(Array.from(d, (x) => x.toString(16).padStart(2, '0')).join('').toUpperCase());
    if (cmd === 1) answer(1, 0, [1, 1, 16, 12, 1, fm.tempo & 255, fm.tempo >> 8, 0, 0, ...(fm.level >= 2 ? [fm.level] : [])]);
    else if (cmd === 2) answer(2, 0, [...fm.b, fm.tempo & 255, fm.tempo >> 8, ...(fm.level >= 2 ? [fm.barn & 255, fm.barn >> 8, fm.step, fm.pc === 1 ? 2 : 0, fm.pc, Math.max(0, left()), ...(fm.level >= 3 ? [fm.gl] : [])] : [])]);
    else if (cmd === 7 && fm.level >= 2) {
      const p = { b: u.slice(6, 34), bpm: u[1] | u[2] << 8, bb: DB[u[5] ? u[5] - 1 : 3] }, n = u[3];
      fm.pend = p; fm.sentQ = u; fm.own = u[0] >> 4 & 1; u[0] &= 15; p.kit = fm.arm; fm.arm = null;
      if (u[0] !== 1 && n <= 1) land();
      else if (u[0] !== 1) { p.at = fm.barn + n; fm.pc = 2; fm.gl = u[0] === 2 ? 1 : 0; }
      else if (!fm.real) land();
      else if (n) { p.at = fm.barn + n; fm.pc = 3; if (left() <= p.bb + 1) fm.pc = 1; }
      else { p.at = fm.barn + 1 + p.bb; fm.pc = 1; }
      answer(7, 0, []);
    }
    else if (cmd === 11 && fm.level >= 5) { fm.scr++; const since = u[0] | u[1] << 8 | u[2] << 16 | u[3] << 24, r = [1, 0, 0, 0, 240, 0];
      if (!since) for (let y = u[4], x0 = u[5]; y < 240; y++, x0 = 0) { if (r.length + 8 > 300) { r[4] = y; r[5] = x0; break; }
        const [c, x] = scrCode(y, x0, 300 - r.length - 4); r.push(y, x0, c.length & 255, c.length >> 8, ...c); if (x < 240) { r[4] = y; r[5] = x; break; } }
      answer(11, 0, r); }
    else if (cmd === 9 && fm.level >= 4) answer(9, 0, [1, fm.mine, ...fm.kd, ...fm.kk]);
    else if (cmd === 10 && fm.level >= 4) { fm.arm = u; answer(10, u.length >= 378 ? 0 : 2, []); }
    else if (cmd === 8 && fm.level >= 3) { [1, 2, 3, 4].forEach((j, i) => (fm.b[j] = u[i])); fm.b[7] = fm.b[7] & ~3 | u[4] & 3;
      for (let i = 0; i < 8; i++) fm.b[16 + i] = u[5 + i]; fm.b[25] = u[13]; answer(8, 0, []); }
    else if (cmd === 3) { fm.b = u.slice(3, 31); if (u[1] | u[2] << 8) fm.tempo = u[1] | u[2] << 8; answer(3, 0, []); }
    else if (cmd === 4) answer(4, 0, fm.keys[u[0]] ? [u[0], 1, ...fm.keys[u[0]]] : [u[0], 0, 16, 12]);
    else if (cmd === 5) { fm.keys[u[0]] = u.slice(1, 29); answer(5, 0, []); }
    else if (cmd === 6) { fm.keys[u[0]] = null; answer(6, 0, []); }
    else answer(cmd, 2, []);
  } };
  navigator.requestMIDIAccess = async () => ({ outputs: new Map([['o', out]]), inputs: new Map([['i', inp]]), onstatechange: null });
  window.wakes = 0;
  Object.defineProperty(navigator, 'wakeLock', { value: { request: async () => { window.wakes++; return { release: async () => {} }; } } });
}
const seed = (p, s) => p.evaluate((s) => { fm.b[8] = s & 255; fm.b[9] = s >> 8; }, s);

(async () => {
  const b = await chromium.launch({ args: ['--use-fake-device-for-media-stream', '--use-fake-ui-for-media-stream', '--autoplay-policy=no-user-gesture-required'] });
  const ctx = await b.newContext({ permissions: ['clipboard-read', 'clipboard-write'] });
  await ctx.addInitScript(fake);
  const p = await ctx.newPage();
  const errs = []; p.on('pageerror', (e) => errs.push(e.message));
  p.on('dialog', (d) => d.accept(d.type() === 'prompt' ? 'Mon set' : undefined));
  await p.goto(url);
  await p.click('#connect');
  await p.waitForSelector('#state.on');
  ok(true, 'connected to the fake FM-1');

  /* tags and colour */
  await p.click('#capture');
  await p.fill('#f-name', 'Acid de 4h');
  await p.fill('#f-tags', 'Peak, tribe, peak');
  await p.click('#f-col label:nth-child(4) span');
  await p.click('#f-ok');
  await seed(p, 0x2222);
  await p.click('#capture');
  await p.fill('#f-name', 'Warm');
  await p.fill('#f-tags', 'warm-up');
  await p.click('#f-ok');
  const t0 = await p.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).tracks.find((t) => t.name === 'Acid de 4h'));
  ok(JSON.stringify(t0.tags) === '["peak","tribe"]' && t0.color === 3, 'tags kept lowercase without doubles, colour 3: ' + JSON.stringify([t0.tags, t0.color]));
  ok(await p.locator('tbody tr', { hasText: 'Acid de 4h' }).locator('.tag').count() === 2, 'the row shows its two tags');
  ok((await p.locator('tbody tr', { hasText: 'Acid de 4h' }).locator('td.n').getAttribute('style') || '').includes('190, 106, 88'), 'the row has its colour stripe');
  await p.click('.tags button:text("tribe")');
  ok(await p.locator('tbody tr').count() === 1, 'the tribe filter leaves one sound');
  await p.click('.tags button:text("tribe")');
  ok(await p.locator('tbody tr').count() === 2, 'the filter off: both sounds');
  await p.fill('#q', 'warm-up');
  ok(await p.locator('tbody tr').count() === 1, 'search finds a tag');
  await p.fill('#q', '');
  /* editing keeps them */
  await p.locator('tbody tr', { hasText: 'Warm' }).locator('button[title="Modifier"]').click();
  ok(await p.inputValue('#f-tags') === 'warm-up', 'the edit dialog shows the tags');
  await p.fill('#f-tags', 'warm-up, intro'); await p.click('#f-ok'); await p.waitForTimeout(100);
  ok(await p.locator('tbody tr', { hasText: 'Warm' }).locator('.tag').count() === 2, 'an edited tag shows');

  /* history: two sends, then a set 31 minutes later */
  await p.locator('tbody tr', { hasText: 'Warm' }).click();
  await p.keyboard.press('Enter');
  await p.waitForTimeout(200);
  await p.locator('tbody tr', { hasText: 'Acid de 4h' }).click();
  await p.keyboard.press('d');
  await p.waitForTimeout(200);
  const h = await p.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).history);
  ok(h.length === 2 && h[0].name === 'Warm' && h[0].mode === 'bar' && h[1].mode === 'drop', 'two sends noted: ' + h.map((x) => x.name + '/' + x.mode).join(', '));
  await p.evaluate(() => { const d = JSON.parse(localStorage.getItem('tawa-sets-v1')); const t = Date.parse(d.history[0].at);
    d.history.unshift({ at: new Date(t - 3 * 3600e3).toISOString(), id: 'gone', name: 'Vieux son', mode: 'bar', bpm: 170, pl: null });
    localStorage.setItem('tawa-sets-v1', JSON.stringify(d)); });
  await p.reload(); await p.click('#connect'); await p.waitForSelector('#state.on');
  ok(await p.textContent('#cnt-hist') === '2', 'two sets in the history (a 3-hour gap)');
  await p.click('nav a[data-view="hist"]');
  ok(await p.locator('.hist > div').count() === 2, 'the history view shows two sets');
  ok((await p.textContent('.hist > div:first-child h3')).includes('2 sons'), 'the newest set first, two sounds: ' + await p.textContent('.hist > div:first-child h3'));
  ok(await p.locator('.hist > div:nth-child(2) td.nm').textContent() === 'Vieux son', 'a deleted sound keeps its name in the history');
  await p.click('.hist > div:first-child button:text("Copier la tracklist")');
  const clip = await p.evaluate(() => navigator.clipboard.readText());
  ok(/^TAWA, .+\n\d\d:\d\d  Warm \(175\.0 BPM\)\n\d\d:\d\d  Acid de 4h \(175\.0 BPM\)$/.test(clip), 'the tracklist copied: ' + JSON.stringify(clip));
  await p.click('.hist > div:first-child button:text("En faire une playlist")');
  const pl = await p.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).playlists.find((x) => x.name === 'Mon set'));
  ok(pl && pl.items.length === 2, 'a playlist made from the set, in order');
  ok(await p.locator('tbody tr').nth(0).locator('.nm').evaluate((e) => e.firstChild.textContent) === 'Warm', 'the playlist opened, Warm first');

  /* the stage */
  await p.locator('tbody tr').nth(0).click();
  await p.click('#stagebtn');
  ok(await p.isVisible('#stage'), 'the stage opens');
  ok(await p.textContent('#st-nextname') === 'Warm' && await p.evaluate(() => wakes) >= 1, 'it shows the next sound, the screen kept on');
  await p.click('#st-next');
  ok(await p.textContent('#st-nextname') === 'Acid de 4h', '↓ picks the next one');
  await p.click('#st-send');
  await p.waitForTimeout(1800);
  ok((await p.textContent('#st-now')).startsWith('Acid de 4h'), 'sent: now playing on the FM-1 shows on the stage');
  if (shots) {
    const m = await b.newContext({ ...devices['Pixel 7'], permissions: [] }); await m.addInitScript(fake);
    const mp = await m.newPage(); await mp.goto(url);
    await mp.evaluate((d) => localStorage.setItem('tawa-sets-v1', d), await p.evaluate(() => localStorage.getItem('tawa-sets-v1')));
    await mp.reload(); await mp.click('#connect'); await mp.waitForSelector('#state.on');
    await mp.click('nav a:has-text("Mon set")'); await mp.locator('tbody tr').nth(1).locator('td.nm').click(); await mp.click('#stagebtn'); await mp.waitForTimeout(1700);
    await mp.screenshot({ path: shots + '/sets_scene.png' });
    await mp.click('#st-exit'); await mp.click('nav a[data-view="hist"]'); await mp.waitForTimeout(300);
    await mp.screenshot({ path: shots + '/sets_historique.png', fullPage: true });
    await m.close();
    await p.keyboard.press('Escape');
    await p.click('nav a[data-view="all"]'); await p.locator('tbody tr', { hasText: 'Warm' }).locator('button[title="Modifier"]').click();
    await p.screenshot({ path: shots + '/sets_tags.png' });
    await p.click('#dlg button[value="cancel"]');
  }
  await p.keyboard.press('Escape');
  ok(await p.isHidden('#stage'), 'Escape closes the stage');

  /* the export reminder */
  ok(await p.textContent('#expnote') === 'Jamais exporté' && await p.getAttribute('#expnote', 'class') === 'old', 'never exported: said');
  const [dl] = await Promise.all([p.waitForEvent('download'), p.click('#export')]);
  const exp = JSON.parse(require('fs').readFileSync(await dl.path(), 'utf8'));
  ok(await p.textContent('#expnote') === "Exporté aujourd'hui", 'exported today');
  ok(exp.history.length === 4 && exp.tracks.some((t) => t.tags && t.tags.includes('tribe')), 'the export carries the tags and the history: ' + exp.history.length);
  await p.evaluate(() => localStorage.setItem('tawa-sets-exported', new Date(Date.now() - 10 * 864e5).toISOString()));
  await p.reload();
  ok(await p.textContent('#expnote') === 'Dernier export il y a 10 jours' && await p.getAttribute('#expnote', 'class') === 'old', '10 days ago: in colour');

  /* import into an empty browser: tags, colours and history merged, bad values dropped */
  const q = await b.newContext(); await q.addInitScript(fake);
  const qp = await q.newPage(); await qp.goto(url);
  exp.tracks[0].color = 99; exp.history.push({ at: 'nonsense', id: 'x' });
  await qp.setInputFiles('#import', { name: 'x.json', mimeType: 'application/json', buffer: Buffer.from(JSON.stringify(exp)) });
  await qp.setInputFiles('#import', { name: 'x.json', mimeType: 'application/json', buffer: Buffer.from(JSON.stringify(exp)) });
  const d2 = await qp.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')));
  ok(d2.tracks.length === 2 && d2.history.length === 4 && d2.tracks[0].color === 0, 'imported twice: 2 sounds, 4 sends, a bad colour dropped: ' + JSON.stringify([d2.tracks.length, d2.history.length, d2.tracks[0].color]));
  await q.close();

  /* offline: the service worker's cache */
  await p.evaluate(() => navigator.serviceWorker.ready);
  await p.reload();
  ok(await p.evaluate(() => !!navigator.serviceWorker.controller), 'the service worker controls the page');
  await ctx.setOffline(true);
  await p.reload();
  await p.evaluate(() => document.fonts.ready);
  ok(await p.locator('tbody tr').count() === 2, 'offline: the page and the library are there');
  ok(await p.evaluate(() => document.fonts.check('20px "Rubik Wet Paint"') && [...document.fonts].some((f) => f.family.includes('Rubik') && f.status === 'loaded')), 'offline: the font is there');
  ok(await p.evaluate(() => [...document.images].filter((i) => i.id !== 'qr').every((i) => i.complete && i.naturalWidth > 0)), 'offline: the pictures are there');
  await ctx.setOffline(false);
  if (process.env.FRAMES) {            /* a newer page on the site: there at the first opening */
    const fs = require('fs'), f = require('path').join(require('path').dirname(process.env.FRAMES), 'sets.html'), was = fs.readFileSync(f, 'utf8');
    fs.writeFileSync(f, was.replace('<title>', '<title>v2 ')); await p.reload();
    ok((await p.title()).startsWith('v2 '), 'a new version is there at the first opening');
    fs.writeFileSync(f, was); await p.reload();
  }
  const man = await (await p.request.get(`http://127.0.0.1:${port}/sets.webmanifest`)).json();
  ok(man.icons.length === 2 && man.start_url === 'sets.html', 'the manifest');
  if (shots) await p.screenshot({ path: shots + '/sets_horsligne.png' });

  /* session 2: compatible keys, the curve, smart playlists, variants, the bank, sharing */
  const c2 = await b.newContext({ permissions: ['clipboard-read', 'clipboard-write'] }); await c2.addInitScript(fake);
  const s2 = await c2.newPage(); s2.on('pageerror', (e) => errs.push(e.message)); s2.on('dialog', (d) => d.accept(d.type() === 'prompt' ? 'Set 2' : undefined));
  await s2.goto(url); await s2.click('#connect'); await s2.waitForSelector('#state.on');
  const put = (sd, root, tempo) => s2.evaluate(([sd, root, tempo]) => { fm.b[8] = sd & 255; fm.b[9] = sd >> 8; fm.b[5] = root; fm.tempo = tempo; }, [sd, root, tempo]);
  const cap = async (name, tags) => { await s2.click('#capture'); await s2.fill('#f-name', name); await s2.fill('#f-tags', tags); await s2.click('#f-ok'); await s2.waitForTimeout(50); };
  await put(0x101, 5, 1750); await cap('A', 'peak');
  await put(0x102, 0, 1750); await cap('B', '');
  await put(0x103, 6, 1750); await cap('C', '');
  await put(0x104, 5, 1500); await cap('D', 'peak');
  await put(0x101, 5, 1750); await s2.waitForTimeout(1700);
  const dots = await s2.evaluate(() => Object.fromEntries([...document.querySelectorAll('tbody tr')].map((tr) => [tr.querySelector('.nm').firstChild.textContent, tr.querySelector('.cd').className])));
  ok(dots.A === 'cd g2' && dots.B === 'cd g1' && dots.C === 'cd g0' && dots.D === 'cd g2', 'the key: the same, a fifth, too far, the same: ' + JSON.stringify(dots));
  const notes = () => s2.evaluate(() => Object.fromEntries([...document.querySelectorAll('tbody tr')].map((tr) => [tr.querySelector('.nm').firstChild.textContent, tr.querySelector('.sc').textContent])));
  const nt = await notes();
  ok(nt.A === '—' && nt.B === '90' && nt.C === '74' && nt.D === '78', 'the score: what plays, a fifth, a semitone, 25 BPM slower: ' + JSON.stringify(nt));
  const sw = async (q, k, on, name) => { await q.click('nav a[data-view="params"]'); const x = q.locator(`button[data-k="${k}"]`); if ((await x.getAttribute('aria-checked') === 'true') !== on) await x.click(); await q.click(`nav a${name ? `:has-text("${name}")` : '[data-view="all"]'}`); await q.waitForTimeout(50); };
  await s2.click('.lhead button:text("Compatibles")');
  ok(await s2.evaluate(() => [...document.querySelectorAll('tbody tr .nm')].map((x) => x.firstChild.textContent).join()) === 'B,D', 'the Compatibles: the best first, neither what plays nor a semitone away');
  await s2.click('.lhead button:text("Compatibles")');
  await sw(s2, 'tawa-usebpm', false);
  ok((await notes()).D === '100', 'BPM du son off: the tempo no longer counts');
  await sw(s2, 'tawa-usebpm', true);
  await s2.click('nav a[data-view="params"]'); await s2.click('button[data-k="tawa-w-key"][data-to="0"]');
  ok(await s2.getAttribute('button[data-k="tawa-w-key"][data-to="0"]', 'aria-pressed') === 'true', 'the key ignored in the settings');
  await s2.click('nav a[data-view="all"]'); ok((await notes()).C === '100', 'then a semitone away counts for nothing');
  await s2.click('nav a[data-view="params"]'); await s2.click('button[data-k="tawa-w-key"][data-to="1"]'); await s2.click('nav a[data-view="all"]');
  /* adapted: the key, the kick, the tempo of what plays, its patterns and the kept sound its own */
  await s2.evaluate(() => { fm.b[15] = 0x42; }); await s2.waitForTimeout(900);
  await s2.locator('tbody tr', { hasText: 'C' }).locator('td.nm').click();
  ok((await s2.textContent('#why')).startsWith('48/100') && (await s2.textContent('#why')).includes('adapté : 100/100'), 'why, and what adapting gives: ' + await s2.textContent('#why'));
  const before = await s2.evaluate(() => db.tracks.find((t) => t.name === 'C').t);
  await s2.click('#sendadapt'); await s2.waitForTimeout(1000);
  ok(await s2.evaluate((h) => fm.b[5] === 5 && (fm.b[15] & 15) === 2 && fm.b[8] === 3 && fm.tempo === 1750 && db.tracks.find((t) => t.name === 'C').t === h, before), 'Adapter: in the key, on the kick, at the tempo playing; its seed, the kept sound as it was');
  ok(await s2.textContent('#nowname') === 'C (adapté)', 'named so: ' + await s2.textContent('#nowname'));
  await sw(s2, 'tawa-adapt', true); ok((await notes()).B === '100' && await s2.isHidden('#sendadapt'), 'Toujours adapter: every sound follows, no button needed');
  if (shots) { await s2.click('nav a[data-view="params"]'); await s2.screenshot({ path: shots + '/sets_parametres.png', fullPage: true }); }
  await sw(s2, 'tawa-adapt', false);
  await s2.locator('tbody tr', { hasText: 'C' }).locator('td.nm').click(); await s2.click('#send'); await s2.waitForTimeout(1000);
  ok(await s2.textContent('#nowname') === 'C' && await s2.evaluate(() => fm.b[5] === 6), 'sent as kept again: in its own key, no longer called adapted');
  await s2.evaluate(() => { fm.b[15] = 0x41; }); await put(0x101, 5, 1750); await s2.waitForTimeout(900);
  /* smart */
  await s2.click('#newsmart');
  await s2.fill('#r-name', 'Peak en D'); await s2.selectOption('#r-key', '5'); await s2.selectOption('#r-tag', 'peak'); await s2.fill('#r-bmin', '170');
  await s2.click('#rdlg button[value="ok"]'); await s2.waitForTimeout(100);
  ok(await s2.locator('tbody tr').count() === 1 && (await s2.textContent('tbody tr .nm')).startsWith('A'), 'smart playlist: D, peak, 170 BPM and up: A only');
  ok((await s2.textContent('nav #pls')).includes('✦ Peak en D'), 'the smart playlist marked in the list');
  await s2.click('.lhead button:text("Règles")'); await s2.fill('#r-bmin', ''); await s2.click('#rdlg button[value="ok"]'); await s2.waitForTimeout(100);
  ok(await s2.locator('tbody tr').count() === 2, 'rules edited: A and D');
  await s2.click('.lhead button:text("Figer")');
  const fz = await s2.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).playlists.find((p) => p.name === 'Peak en D (figée)'));
  ok(fz && !fz.rules && fz.items.length === 2, 'frozen: a normal playlist of the two');
  /* a playlist of the four */
  await s2.evaluate(() => { const d = JSON.parse(localStorage.getItem('tawa-sets-v1')); d.playlists.push({ id: 'p4', name: 'Quatre', items: d.tracks.map((t) => t.id).reverse() }); localStorage.setItem('tawa-sets-v1', JSON.stringify(d)); });
  await s2.reload(); await s2.click('#connect'); await s2.waitForSelector('#state.on');
  await s2.click('nav a:has-text("Quatre")');
  ok(await s2.locator('.curve rect').count() === 4 && await s2.locator('.curve polyline').count() === 1, 'the curve: 4 bars and the BPM line');
  await s2.locator('.curve rect').nth(2).click();
  ok(await s2.textContent('tr.sel .nm').then((x) => x.startsWith('C')), 'a bar clicked selects its sound');
  /* variants */
  await s2.locator('tbody tr td.nm').filter({ hasText: /^A(peak)?$/ }).click();
  const ta = await s2.evaluate(() => fm.b[11]);
  await s2.click('#vars button:text("Autre acid")'); await s2.click('#vars button:text("Autre acid")'); await s2.click('#vars button:text("Autre basse")');
  await s2.waitForTimeout(1700);
  ok(await s2.evaluate(() => [fm.b[11], fm.b[12]]).then((x) => x[0] === ta + 2 && x[1] === 1), 'variants sent: the acid take +2, the bass take +1');
  ok(await s2.textContent('#nowname') === 'A (acid 3, basse 2) (essai)', 'on trial: ' + await s2.textContent('#nowname'));
  await s2.click('#vkeep');
  const v = await s2.evaluate(() => { const d = JSON.parse(localStorage.getItem('tawa-sets-v1')); return { n: d.tracks.length, pl: d.playlists.find((p) => p.id === 'p4').items.map((id) => d.tracks.find((t) => t.id === id).name) }; });
  ok(v.n === 5 && v.pl.join('|') === 'A|A (acid 3, basse 2)|B|C|D', 'kept as a new sound, after A in the playlist: ' + v.pl.join('|'));
  await s2.waitForTimeout(1700);
  ok(await s2.textContent('#nowname') === 'A (acid 3, basse 2)', 'the FM-1 now recognised as the variant');
  /* the bank */
  await s2.click('.lhead button:text("Banque de touches")');
  ok(await s2.locator('.key select').count() === 15, 'the bank: 15 keys');
  await s2.locator('.key select').nth(14).selectOption({ label: 'C' });
  await s2.click('.lhead button:text("Charger sur le FM-1")'); await s2.waitForTimeout(300);
  const keys = await s2.evaluate(() => fm.keys.map((k) => (k ? k[8] | k[9] << 8 : 0)));
  ok(keys.join(',') === '257,257,258,259,260,0,0,0,0,0,0,0,0,0,259', 'loaded on the keys, empty ones freed: ' + keys.join(','));
  await s2.waitForTimeout(500);
  ok(await s2.textContent('#bankst') === 'Cette banque est sur le FM-1.', 'the bank says it is on the FM-1');
  await s2.click('nav a[data-view="keys"]'); await s2.waitForSelector('#bankst');
  ok((await s2.textContent('#bankst')).includes('Quatre'), 'the keys view names the bank: ' + await s2.textContent('#bankst'));
  /* sharing */
  await s2.click('nav a:has-text("Quatre")');
  await s2.click('.lhead button:text("Partager")');
  const link = await s2.inputValue('#sh-url');
  ok(link.includes('#p=') && (await s2.getAttribute('#qr', 'src')).startsWith('data:image/gif') && await s2.isVisible('#qr'), 'a link and its QR code (' + link.length + ' characters)');
  if (shots) await s2.screenshot({ path: shots + '/sets_partage.png' });
  await s2.click('#shdlg button[value="ok"]');
  if (shots) { await s2.locator('tbody tr').nth(3).locator('td.nm').click(); await s2.screenshot({ path: shots + '/sets_courbe.png' }); }
  const c3 = await b.newContext(); await c3.addInitScript(fake);
  const s3 = await c3.newPage(); s3.on('pageerror', (e) => errs.push(e.message));
  await s3.goto(link);
  ok(await s3.isVisible('#imdlg') && await s3.locator('#imlist li').count() === 5, 'the link opens the import: 5 sounds');
  await s3.click('#imdlg button[value="ok"]');
  await s3.waitForTimeout(100);
  ok(await s3.locator('tbody tr').count() === 5 && (await s3.locator('tbody tr .nm').allTextContents()).join('|') === 'A|A (acid 3, basse 2)|B|C|D' && !s3.url().includes('#p='), 'imported as a playlist, in order, the link cleaned');
  await s3.goto(link); await s3.click('#imdlg button[value="ok"]'); await s3.waitForTimeout(100);
  ok(await s3.evaluate(() => { const d = JSON.parse(localStorage.getItem('tawa-sets-v1')); return d.tracks.length === 5 && d.playlists.length === 2; }), 'the same link twice: no sound doubled');
  await s3.goto(url + '#p=@@@'); await s3.waitForTimeout(300);
  ok((await s3.textContent('#msg')).includes('abîmé'), 'a broken link said, no crash');
  await c3.close(); await c2.close();

  /* session 3: a sound's own arrival, drop and length in its set; the set on its own, counted by the FM-1 */
  const c4 = await b.newContext(); await c4.addInitScript(fake);
  const s4 = await c4.newPage(); s4.on('pageerror', (e) => errs.push(e.message)); s4.on('dialog', (d) => d.accept());
  await s4.goto(url); await s4.evaluate(() => (fm.real = 1)); await s4.click('#connect'); await s4.waitForSelector('#state.on');
  const put4 = (sd) => s4.evaluate((sd) => { fm.b[8] = sd & 255; fm.b[9] = sd >> 8; }, sd);
  for (const [sd, n] of [[0x201, 'A'], [0x202, 'B'], [0x203, 'C'], [0x299, 'Z']]) { await put4(sd); await s4.click('#capture'); await s4.fill('#f-name', n); await s4.click('#f-ok'); await s4.waitForTimeout(50); }
  await s4.evaluate(() => { const d = JSON.parse(localStorage.getItem('tawa-sets-v1')); const id = (n) => d.tracks.find((t) => t.name === n).id;
    d.playlists.push({ id: 'p3', name: 'Auto', items: [id('A'), id('B'), id('C')], opts: { [id('A')]: { how: '', ds: 0, db: 0, bars: 8 }, [id('C')]: { how: '', ds: 0, db: 0, bars: 4 } } });
    localStorage.setItem('tawa-sets-v1', JSON.stringify(d)); });
  await s4.reload(); await s4.evaluate(() => (fm.real = 1)); await s4.click('#connect'); await s4.waitForSelector('#state.on');
  await s4.click('nav a:has-text("Auto")');
  await s4.locator('tbody tr').nth(1).locator('button[title^="Réglages"]').click();
  await s4.selectOption('#i-how', 'drop'); await s4.selectOption('#i-ds', '10'); await s4.selectOption('#i-db', '3'); await s4.selectOption('#i-bars', '4');
  await s4.click('#idlg button[value="ok"]'); await s4.waitForTimeout(100);
  ok(await s4.locator('tbody tr').nth(1).locator('.iopt').textContent() === '4 mes. · ⚡ TAPE 2 m', 'a sound\'s settings in the set: ' + await s4.locator('tbody tr').nth(1).locator('.iopt').textContent());
  ok((await s4.textContent('.curve small')).includes('durée du set'), 'the set\'s length: ' + await s4.textContent('.curve small'));
  await s4.click('.lhead button:text("Enchaînement auto")');
  ok((await s4.textContent('#msg')).includes('envoie un son'), 'auto with nothing of the set playing: it waits for one');
  await s4.locator('tbody tr').nth(0).locator('td.nm').click();
  await s4.keyboard.press('Enter'); await s4.waitForTimeout(300);
  ok(await s4.evaluate(() => fm.sentQ[0] === 0 && fm.sentQ[3] === 0 && fm.pc === 0), 'A sent with QUEUE, at the next bar line');
  ok(await s4.evaluate(() => [1, 3, 8, 11, 13].map((ds) => cleanOpt({ ds }).ds).join()) === '2,2,7,2,5', 'the old drop styles of a set: the nearest');
  await s4.evaluate(() => fm.bars(1)); await s4.waitForTimeout(1000);
  const qq = await s4.evaluate(() => fm.sentQ.slice(0, 6));
  ok(await s4.evaluate(() => fm.own) === 0, 'the switches kept: as they are on the FM-1');
  ok(qq[0] === 1 && qq[3] === 8 && qq[4] === 10 && qq[5] === 3, 'A in: B queued on a drop 8 bars on, TAPE, a 2-bar build: ' + qq);
  ok(await s4.textContent('#count') === 'B : drop dans 8 mesures', 'the countdown: ' + await s4.textContent('#count'));
  await s4.evaluate(() => fm.bars(5)); await s4.waitForTimeout(900);
  ok(await s4.evaluate(() => fm.pc) === 1 && await s4.textContent('#count') === 'B : drop dans 3 mesures', 'the build started in time: ' + await s4.textContent('#count'));
  if (shots) { await s4.click('#stagebtn'); await s4.waitForTimeout(800); await s4.screenshot({ path: shots + '/sets_enchainement.png' }); await s4.click('#st-exit'); }
  await s4.evaluate(() => fm.bars(2)); await s4.waitForTimeout(200);
  ok(await s4.evaluate(() => fm.b[8]) === 2 && await s4.evaluate(() => fm.pc) === 0, 'B in on its drop');
  await s4.evaluate(() => fm.bars(1)); await s4.waitForTimeout(1000);
  ok(await s4.evaluate(() => fm.sentQ[0] === 0 && fm.sentQ[3] === 4) && await s4.textContent('#count') === 'C : arrive dans 4 mesures', 'B in: C queued at the bar line 4 bars on: ' + await s4.textContent('#count'));
  await s4.evaluate(() => fm.bars(4)); await s4.waitForTimeout(1000);
  ok(await s4.evaluate(() => fm.b[8]) === 3 && (await s4.textContent('#msg')) === 'Fin de la playlist', 'C in, the end of the playlist said');
  ok(await s4.locator('.lhead button:text("Enchaînement auto")').count() === 1, 'and the chain off');
  ok(await s4.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).history.map((h) => h.name).join('|')) === 'A|B|C', 'the history: A, B, C');
  /* NEW TRACK on the FM-1 while B waits: paused */
  await s4.locator('tbody tr').nth(0).locator('td.nm').click(); await s4.keyboard.press('Enter'); await s4.waitForTimeout(300);
  await s4.click('.lhead button:text("Enchaînement auto")');
  await s4.evaluate(() => fm.bars(1)); await s4.waitForTimeout(1000);
  ok(await s4.evaluate(() => fm.pc) === 3, 'again: B waiting');
  await s4.evaluate(() => { fm.pc = 0; fm.pend = null; fm.b[8] = 0x77; }); await s4.waitForTimeout(1000);
  ok((await s4.textContent('#msg')).includes('changé de son') && await s4.locator('.lhead button:text("Enchaînement auto")').count() === 1, 'NEW TRACK on the FM-1: the chain paused');
  /* stopped */
  await s4.locator('tbody tr').nth(0).locator('td.nm').click(); await s4.keyboard.press('Enter'); await s4.waitForTimeout(300);
  await s4.click('.lhead button:text("Enchaînement auto")');
  await s4.waitForTimeout(400); await s4.evaluate(() => (fm.step = 0xff)); await s4.waitForTimeout(1000);
  ok((await s4.textContent('#msg')).includes('arrêté'), 'the FM-1 stopped: the chain paused: ' + await s4.textContent('#msg'));
  const frames = await s4.evaluate(() => fm.raw);
  /* the player's switches: unticked, the sound's own ones, remembered */
  await sw(s4, 'tawa-keepoff', false); await s4.evaluate(() => play(db.tracks[0], false)); await s4.waitForTimeout(200);
  ok(await s4.evaluate(() => fm.own) === 1, 'unticked: the sound comes with its own switches');
  await s4.reload(); await s4.waitForTimeout(200); ok(await s4.evaluate(() => !on('tawa-keepoff')), 'remembered');
  await c4.close();

  /* session 5: a sound's states (SCENE), a glide into the next */
  const c8 = await b.newContext(); await c8.addInitScript(fake);
  const s8 = await c8.newPage(); s8.on('pageerror', (e) => errs.push(e.message)); s8.on('dialog', (d) => d.accept(d.type() === 'prompt' ? 'Mon intro' : undefined));
  await s8.goto(url); await s8.click('#connect'); await s8.waitForSelector('#state.on');
  await s8.evaluate(() => { fm.b[16] = 10; fm.b[17] = 256 - 20; fm.b[25] = 40; });
  for (const [sd, n] of [[0x301, 'Base'], [0x302, 'Suite']]) { await seed(s8, sd); await s8.click('#capture'); await s8.fill('#f-name', n); await s8.click('#f-ok'); await s8.waitForTimeout(50); }
  await seed(s8, 0x301); await s8.waitForTimeout(1000);
  ok(await s8.locator('#states button').count() === 5 && await s8.getAttribute('#states button:text("Comme gardé")', 'aria-pressed') === 'true', 'the states of what plays: 3 made from it, as kept, + État');
  await s8.click('#states button:text("Intro")'); await s8.waitForTimeout(300);
  const sc = await s8.evaluate(() => fm.sent.filter((x) => x[0] === 8).pop().slice(1));
  ok(sc.length === 14 && sc[0] === 30 && sc[1] === 50 && (sc[4] & 1) && sc[5] === 10 && sc[6] === 236 && sc[13] === 40, 'Intro sent as SCENE, the fine settings kept: ' + sc);
  ok(await s8.getAttribute('#states button:text("Intro")', 'aria-pressed') === 'true' && (await s8.textContent('#nowname')) === 'Base (modifié)', 'Intro lit, the sound still known: ' + await s8.textContent('#nowname'));
  await s8.evaluate(() => { fm.b[2] = 77; fm.b[17] = 5; }); await s8.waitForTimeout(900);
  await s8.click('#states button:text("+ État")'); await s8.waitForTimeout(200);
  const st = await s8.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).tracks.find((t) => t.name === 'Base').states);
  ok(st.length === 1 && st[0].name === 'Mon intro' && st[0].v[1] === 77 && st[0].v[6] === 5, 'a state kept from what plays: ' + JSON.stringify(st));
  await s8.click('#states button:text("Comme gardé")'); await s8.waitForTimeout(300);
  ok(await s8.evaluate(() => fm.b[1] === 60 && fm.b[2] === 50 && fm.b[17] === 236), 'back as kept');
  if (shots) await s8.locator('#deck').screenshot({ path: shots + '/sets_etats.png' });
  await s8.click('#states button:text("Mon intro")'); await s8.waitForTimeout(300);
  ok(await s8.evaluate(() => fm.b[2] === 77 && fm.b[1] === 30), 'its own state again');
  await s8.click('#states button[title="Oublier l\'état Mon intro"]'); await s8.waitForTimeout(200);
  ok(await s8.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).tracks.find((t) => t.name === 'Base').states.length === 0), 'forgotten');
  await s8.click('#newpl'); await s8.waitForTimeout(200);
  for (const n of ['Base', 'Suite']) { await s8.click('nav a[data-view="all"]'); await s8.locator('tbody tr', { hasText: n }).locator('button[title^="Ajouter"]').click(); await s8.click('.pop a:text("Mon intro")'); }
  await s8.click('nav a:has-text("Mon intro")');
  await s8.locator('tbody tr').nth(1).locator('button[title^="Réglages"]').click();
  await s8.selectOption('#i-how', 'glide'); await s8.selectOption('#i-gl', '8');
  await s8.click('#idlg button[value="ok"]'); await s8.waitForTimeout(100);
  ok(await s8.locator('tbody tr').nth(1).locator('.iopt').textContent() === '≈ fondu 8 m', 'a glide in the set: ' + await s8.locator('tbody tr').nth(1).locator('.iopt').textContent());
  await s8.locator('tbody tr').nth(1).locator('td.nm').click(); await s8.keyboard.press('Enter'); await s8.waitForTimeout(300);
  const gq = await s8.evaluate(() => fm.sentQ.slice(0, 5));
  ok(gq[0] === 2 && gq[3] === 8 && gq[4] === 8 && await s8.evaluate(() => fm.pc === 2 && fm.gl === 1), 'sent as a glide over 8 bars: ' + gq);
  await s8.waitForTimeout(900);
  ok(await s8.textContent('#count') === 'Suite : fondu, là dans 8 mesures', 'the countdown: ' + await s8.textContent('#count'));
  await s8.evaluate(() => fm.bars(8)); await s8.waitForTimeout(900);
  ok(await s8.evaluate(() => fm.b[8] === 2 && fm.gl === 0) && (await s8.textContent('#nowname')) === 'Suite', 'Suite in');
  ok(await s8.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).history.pop().mode) === 'glide', 'noted as a glide');
  frames.push(...await s8.evaluate(() => fm.raw));
  await c8.close();

  /* what to play next: never what plays nor another take of it, not played yet first, the closest when none is compatible */
  const cN = await b.newContext(); await cN.addInitScript(fake);
  const sN = await cN.newPage(); sN.on('pageerror', (e) => errs.push(e.message));
  await sN.goto(url); await sN.click('#connect'); await sN.waitForSelector('#state.on');
  for (const [n, sd, root, take] of [['A', 1, 5, 0], ['A bis', 1, 5, 1], ['B', 2, 5, 0], ['C', 3, 6, 0]]) {
    await sN.evaluate(([sd, root, take]) => { fm.b[8] = sd; fm.b[9] = 7; fm.b[5] = root; fm.b[11] = take; }, [sd, root, take]);
    await sN.click('#capture'); await sN.fill('#f-name', n); await sN.click('#f-ok'); await sN.waitForTimeout(50);
  }
  const sendN = async (n) => { await sN.locator('tbody tr td.nm').filter({ hasText: new RegExp(`^${n}$`) }).click(); await sN.click('#send'); await sN.waitForTimeout(1700); return sN.textContent('#nextname'); };
  const listN = () => sN.evaluate(() => [...document.querySelectorAll('tbody tr .nm')].map((x) => x.firstChild.textContent).join());
  const w1 = await sendN('A');
  ok(await sN.textContent('#nowname') === 'A' && w1 === 'B', 'A in: B next, neither A nor its other take: ' + w1);
  ok(await sN.evaluate(() => [...document.querySelectorAll('tbody tr')].map((x) => x.querySelector('.sc').textContent).join()) === '74,100,—,—', 'no note for what plays, nor for its other take');
  await sN.click('.lhead button:text("Compatibles")'); ok(await listN() === 'B', 'the Compatibles: B alone: ' + await listN());
  await sN.click('.lhead button:text("Compatibles")');
  const w2 = [await sendN('B'), await sendN('A bis')];
  ok(w2.join() === 'A bis,B', 'the ones not played yet, then B again rather than C under 75: ' + w2);
  const w3 = await sendN('C');
  ok((w3 === 'A' || w3 === 'B') && (await sN.textContent('#why')).startsWith('74/100') && (await sN.textContent('#why')).includes('adapté : 100/100'), 'none compatible with C: the best score, what adapting gives: ' + w3);
  await sN.evaluate(() => { db.tracks = db.tracks.filter((t) => ['A', 'C'].includes(t.name)); fm.b[8] = 1; fm.b[5] = 5; fm.b[11] = 0; draw(); }); await sN.waitForTimeout(1200);
  await sN.click('.lhead button:text("Compatibles")');
  ok(await listN() === 'C' && (await sN.textContent('#list .empty')).includes('le plus proche'), 'none compatible: the closest, said so');
  if (shots) await sN.screenshot({ path: shots + '/sets_plus_proche.png' });
  await cN.close();

  /* proposed by itself: as the FM-1 changes, from the tab open, over one picked only when it wasn't sent from here; compatible
     before not played yet */
  const cA = await b.newContext(); await cA.addInitScript(fake);
  const sA = await cA.newPage(); sA.on('pageerror', (e) => errs.push(e.message));
  await sA.goto(url);
  await sA.evaluate(() => {           /* (L and M in one key, on one kick; N and O in another; P alone; the playlist M, L, N) */
    const mk = (id, sd, root, smp) => ({ id, name: id, bpm: 175, note: '', tags: [], color: 0, gen: 1, added: new Date().toISOString(), t: hex(Uint8Array.from([0x54, 60, 50, 50, 20, root, 1, 0, sd, 9, 4, 0, 0, 0, 0, smp, ...Array(12).fill(0)])) });
    db.tracks = [mk('L', 1, 5, 1), mk('M', 2, 5, 1), mk('N', 3, 11, 2), mk('O', 4, 11, 2), mk('P', 5, 8, 3)];
    db.playlists = [{ id: 'x', name: 'Set X', items: ['M', 'L', 'N'] }]; save(); });
  await sA.reload(); await sA.click('#connect'); await sA.waitForSelector('#state.on');
  const fmA = (id) => sA.evaluate((id) => { const t = db.tracks.find((x) => x.id === id); fm.b = Array.from(unhex(t.t)); }, id);
  const rowA = (n) => sA.locator('tbody tr td.nm').filter({ hasText: new RegExp(`^${n}$`) });
  const nx = async (ms = 1000) => { await sA.waitForTimeout(ms); return sA.textContent('#nextname'); };
  const seen = []; for (const id of ['L', 'N', 'M', 'O']) { await fmA(id); seen.push(await nx()); }
  ok(seen.join() === 'M,O,L,N', 'a sound changed on the FM-1: the compatible one proposed each time: ' + seen);
  await sA.evaluate(() => played.add('N')); await fmA('N'); await nx(); await sA.evaluate(() => { played.add('O'); }); await fmA('L'); await nx(); await fmA('N');
  ok(await nx() === 'O', 'compatible though played already, before one not played that is not');
  await fmA('P'); const far = await nx();
  ok(+(await sA.textContent('#why b')).split('/')[0] < 75 && far === await sA.evaluate(() => ranked(db.tracks)[0][1].name), 'none compatible: the best score: ' + far);
  await fmA('M'); await nx(); await sA.evaluate(() => { fm.b[5] = 11; fm.b[15] = 2; });
  ok(['N', 'O'].includes(await nx()), 'its key and kick turned on the FM-1: one that follows it now');
  await fmA('O'); ok(await nx() === 'N', 'the library: N after O');
  await sA.click('nav a:has-text("Set X")'); await fmA('L'); const inX = await nx();
  ok(inX === 'M', 'the playlist: its next (N) not compatible, M: ' + inX);
  await fmA('M'); ok(await nx() === 'L', 'the playlist: its next one, compatible');
  await fmA('O'); ok(await nx() === 'N', 'the playlist open: N, from it');
  await rowA('L').click();
  ok(await nx() === 'L', 'one picked by hand stays');
  await sA.click('nav a[data-view="params"]'); ok(await nx(100) === 'L', 'the settings opened: it stays');
  await sA.click('nav a[data-view="all"]'); ok(await nx(100) === 'N', 'another tab of sounds: proposed again');
  await sA.evaluate(() => { fm.real = 1; }); await sA.click('#senddrop'); await sA.waitForTimeout(500);
  ok(await sA.textContent('#nextname') === 'N', 'one waiting for its drop stays shown');
  await rowA('P').click(); await sA.evaluate(() => fm.bars(12));
  ok(await nx() === 'P' && await sA.textContent('#nowname') === 'N', 'one picked while it waited: kept when it lands');
  await fmA('L'); ok(await nx() === 'M', 'then another sound on the FM-1: proposed again');
  await rowA('L').click(); await sA.click('#send'); await sA.evaluate(() => fm.bars(2));
  ok(await nx(1300) === 'M', 'the one playing sent again: another one proposed, not itself');
  await cA.close();
  /* session 6: the player's drums and kick kept with a sound, sent with it; training */
  const c9 = await b.newContext(); await c9.addInitScript(fake);
  const s9 = await c9.newPage(); s9.on('pageerror', (e) => errs.push(e.message)); s9.on('dialog', (d) => d.accept());
  await s9.goto(url); await s9.click('#connect'); await s9.waitForSelector('#state.on');
  await s9.evaluate(() => { fm.mine = 1; fm.kd[17] = 0x55; fm.kk[17] = 77; });
  const cap9 = async (sd, n, kit) => { if (kit !== undefined) await sw(s9, 'tawa-sets-kit', kit); await seed(s9, sd); await s9.click('#capture'); await s9.fill('#f-name', n); await s9.click('#f-ok'); await s9.waitForTimeout(80); };
  await seed(s9, 0x401); await s9.click('#capture'); await s9.waitForSelector('#dlg[open]');
  ok(await s9.textContent('#f-with') === 'Gardé avec : ta batterie SEQ et ton kick', 'the capture says the drums and the kick go with it');
  await s9.fill('#f-name', 'Avec kit'); await s9.click('#f-ok'); await s9.waitForTimeout(80);
  await cap9(0x402, 'Sans kit', false);
  await seed(s9, 0x403); await s9.click('#capture'); await s9.waitForSelector('#dlg[open]');
  ok(await s9.textContent('#f-with') === '', 'the setting off: neither'); await s9.click('#dlg button[value="cancel"]'); await s9.waitForTimeout(50);
  await s9.evaluate(() => (fm.mine = 0));
  await cap9(0x403, 'Kick seul', true);
  const k9 = await s9.evaluate(() => Object.fromEntries(JSON.parse(localStorage.getItem('tawa-sets-v1')).tracks.map((t) => [t.name, t.kit || null])));
  ok(k9['Avec kit'].d.length === 466 && k9['Avec kit'].k.length === 288 && k9['Avec kit'].d.slice(34, 36) === '55' && k9['Avec kit'].k.slice(34, 36) === '4d', 'the drums (the player\'s) and the kick kept');
  ok(!k9['Sans kit'] && k9['Kick seul'] && !k9['Kick seul'].d, 'none unticked; the generator\'s drums not kept, the kick is');
  await s9.evaluate(() => { fm.kd = Array(233).fill(0); fm.kk = Array(144).fill(0); });
  await s9.locator('tbody tr', { hasText: 'Avec kit' }).locator('td.nm').click();
  ok((await s9.textContent('#nextmeta')).includes('ta batterie, ton kick'), 'the next one says it carries them');
  await s9.click('#send'); await s9.waitForTimeout(300);
  const hs = await s9.evaluate(() => { const i = fm.sent.map((x) => x[0]).lastIndexOf(7); return [fm.sent[i - 1][0], fm.sent[i - 1][1]]; });
  ok(hs[0] === 10 && hs[1] === 3 && await s9.evaluate(() => fm.kd[17] === 0x55 && fm.kk[17] === 77), 'HOLD sent just before it, the drums and the kick in with it: ' + hs);
  await s9.locator('tbody tr', { hasText: 'Avec kit' }).locator('td.nm').click(); await s9.evaluate(() => { fm.kk = Array(144).fill(9); fm.kd = Array(233).fill(0); fm.arm = null; }); await s9.click('#sendadapt'); await s9.waitForTimeout(300);
  ok(await s9.evaluate(() => { const i = fm.sent.map((x) => x[0]).lastIndexOf(7); return fm.sent[i - 1][0] === 10 && fm.sent[i - 1][1] === 1 && fm.kd[17] === 0x55; }), 'adapted: its drums in with it, not its kick');
  await s9.locator('tbody tr', { hasText: 'Sans kit' }).locator('td.nm').click(); await s9.click('#send'); await s9.waitForTimeout(300);
  ok(await s9.evaluate(() => fm.sent[fm.sent.length - 2][0] !== 10), 'a sound without: no HOLD');
  /* training: all in D, a phrase every 8 bar lines */
  for (const [sd, n] of [[0x404, 'T1'], [0x405, 'T2'], [0x406, 'T3']]) await cap9(sd, n);
  await s9.evaluate(() => { fm.barn = 6; }); await s9.waitForTimeout(900);
  await s9.click('#trainbtn'); await s9.waitForTimeout(300);
  const tg = await s9.textContent('#nextname');
  ok(['T1', 'T2', 'T3', 'Kick seul'].includes(tg) && await s9.getAttribute('#trainbtn', 'aria-pressed') === 'true', 'training: a sound not played yet picked: ' + tg);
  ok((await s9.textContent('#train')).includes('Prochaine phrase dans 2 mesures'), 'the phrase counted: ' + await s9.textContent('#train'));
  await s9.evaluate(() => { fm.barn = 7; }); await s9.click('#send'); await s9.waitForTimeout(1200);
  const tx = await s9.textContent('#train'), tg2 = await s9.textContent('#nextname');
  ok(tx.startsWith('✓ Sur la phrase') && tx.includes('1 son · 1/1 sur la phrase · 1/1 même tonalité') && tg2 !== tg && tg2 !== 'Avec kit', 'in on the phrase, scored, the next picked: ' + tx + ' / ' + tg2);
  if (shots) await s9.locator('#deck').screenshot({ path: shots + '/sets_entrainement.png' });
  await s9.evaluate(() => { fm.barn = 9; }); await s9.click('#send'); await s9.waitForTimeout(1200);
  ok((await s9.textContent('#train')).startsWith('✗ À côté') && (await s9.textContent('#train')).includes('2 sons · 1/2'), 'beside it: ' + await s9.textContent('#train'));
  await s9.click('#trainbtn'); await s9.waitForTimeout(100);
  ok(await s9.locator('#train').isHidden(), 'training off');
  /* the FM-1's screen, the deck beside it */
  if (shots && process.env.SCR_RAW) {   /* (a real screen for the picture: the simulator's, as RGB565) */
    const raw = require('fs').readFileSync(process.env.SCR_RAW);
    await s9.evaluate((a) => (fm.img = a), Array.from({ length: 240 * 240 }, (_, i) => raw[2 * i] << 8 | raw[2 * i + 1]));
  }
  await s9.click('#scrbtn'); await s9.waitForTimeout(3000);
  const px = await s9.evaluate(() => { const c = $('fmscr').getContext('2d'); return [...c.getImageData(0, 0, 1, 1).data, ...c.getImageData(11, 20, 1, 1).data, ...c.getImageData(239, 30, 1, 1).data, ...c.getImageData(5, 239, 1, 1).data]; });
  const want30 = (239 * 2654435761 >>> 16) | 1, rgb = (c) => [(c >> 8 & 0xf8) | c >> 13, (c >> 3 & 0xfc) | (c >> 9 & 3), (c << 3 & 0xf8) | (c >> 2 & 7)].join();
  if (!process.env.SCR_RAW) ok(px.slice(0, 3).join() === '255,0,0' && px.slice(4, 7).join() === '0,255,0' && px.slice(8, 11).join() === rgb(want30 & 0xffff) && px.slice(12, 15).join() === '255,0,0',
    'the screen drawn as the FM-1 sent it, a busy row in pieces, down to the last row: ' + px);
  ok(await s9.locator('#screen aside #deck').count() === 1 && await s9.isVisible('#send'), 'the deck beside it');
  ok(await s9.locator('#scr-list li').count() >= 1, 'the next ones listed: ' + await s9.locator('#scr-list li').count());
  if (shots) { await s9.setViewportSize({ width: 1400, height: 820 }); await s9.waitForTimeout(600); await s9.screenshot({ path: shots + '/sets_ecran.png' }); }
  const n1 = await s9.evaluate(() => fm.scr); await s9.waitForTimeout(600);
  ok(await s9.evaluate(() => fm.scr) > n1, 'it keeps asking: ' + n1);
  await s9.keyboard.press('Escape'); await s9.waitForTimeout(300);
  const n2 = await s9.evaluate(() => fm.scr); await s9.waitForTimeout(500);
  ok(await s9.evaluate(() => fm.scr) === n2 && await s9.locator('#screen').isHidden() && await s9.locator('body > #deck').count() === 1, 'closed: no more asks, the deck back');
  frames.push(...await s9.evaluate(() => fm.raw));
  require('fs').writeFileSync(process.env.FRAMES || '/tmp/frames.txt', frames.join('\n') + '\n');
  await c9.close();
  /* an older TAWA (level 1): PLAY as before, no chain */
  const c5 = await b.newContext(); await c5.addInitScript(fake);
  const s5 = await c5.newPage(); s5.on('pageerror', (e) => errs.push(e.message));
  await s5.addInitScript(() => (fm.level = 1));
  await s5.goto(url); await s5.click('#connect'); await s5.waitForSelector('#state.on');
  await s5.click('#capture'); await s5.fill('#f-name', 'Vieux'); await s5.click('#f-ok'); await s5.waitForTimeout(50);
  await s5.locator('tbody tr').first().locator('td.nm').click(); await s5.keyboard.press('Enter'); await s5.waitForTimeout(300);
  ok(await s5.evaluate(() => fm.sent.filter((x) => x[0] === 3).length === 1 && !fm.sent.some((x) => x[0] === 7)), 'level 1: sent with PLAY');
  ok(await s5.locator('#states').isHidden(), 'level 1: no states');
  await c5.close();

  /* session 4: the FM-1's sound (Chromium's fake input, named as the FM-1): previews, rehearsals */
  const c6 = await b.newContext({ permissions: ['microphone'] }); await c6.addInitScript(fake);
  await c6.addInitScript(() => { const e = navigator.mediaDevices.enumerateDevices.bind(navigator.mediaDevices);
    navigator.mediaDevices.enumerateDevices = async () => (await e()).map((d) => (d.kind === 'audioinput' ? { kind: d.kind, deviceId: d.deviceId, groupId: d.groupId, label: 'TAWA FM-1' } : d)); });
  const s6 = await c6.newPage(); s6.on('pageerror', (e) => errs.push(e.message)); s6.on('dialog', (d) => d.accept());
  await s6.goto(url); await s6.click('#connect'); await s6.waitForSelector('#state.on');
  await sw(s6, 'tawa-sets-preview', true);
  await s6.click('#capture'); await s6.fill('#f-name', 'Avec aperçu');
  ok((await s6.textContent('#f-with')).includes('un aperçu de 8 s'), 'the capture says a preview goes with it');
  await s6.click('#f-ok');
  await s6.waitForFunction(() => { const d = JSON.parse(localStorage.getItem('tawa-sets-v1') || 'null'); return d && d.tracks[0] && d.tracks[0].peaks; }, null, { timeout: 15000 });
  const pk = await s6.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).tracks[0].peaks);
  ok(pk.length === 48 && pk.some((v) => v > 0), 'a preview: 48 peaks, not silent (' + pk.slice(0, 8) + '…)');
  ok(await s6.locator('svg.pk').count() === 1, 'its waveform in the row');
  const size = await s6.evaluate(() => new Promise((ok) => { const r = indexedDB.open('tawa-sets'); r.onsuccess = () => { const q = r.result.transaction('previews').objectStore('previews').getAll(); q.onsuccess = () => ok(q.result.map((x) => x.size)); }; }));
  ok(size.length === 1 && size[0] > 20000 && size[0] < 400000, 'kept in IndexedDB: ' + size[0] + ' bytes');
  await s6.click('svg.pk'); await s6.waitForTimeout(500);
  ok(await s6.evaluate(() => !$('player').paused), 'a click plays it');
  /* rehearsal, WAV */
  await s6.click('#recbtn'); await s6.waitForTimeout(1000);
  ok((await s6.textContent('#recbtn')).startsWith('■ REC'), 'recording: ' + await s6.textContent('#recbtn'));
  await s6.locator('tbody tr').first().locator('td.nm').click(); await s6.keyboard.press('Enter');
  await s6.waitForTimeout(2000);
  await s6.click('#recbtn'); await s6.waitForTimeout(800);
  const wav = await s6.evaluate(async () => { const dir = await (await navigator.storage.getDirectory()).getDirectoryHandle('rec'); const out = {};
    for await (const [n, h] of dir.entries()) { const f = await h.getFile(); out[n] = n.endsWith('.json') ? JSON.parse(await f.text()) : { size: f.size, head: Array.from(new Uint8Array(await f.slice(0, 44).arrayBuffer())) }; } return out; });
  const wn = Object.keys(wav).find((n) => n.endsWith('.wav')), w = wav[wn], meta = wav[wn + '.json'];
  const u32 = (o) => w.head[o] | w.head[o + 1] << 8 | w.head[o + 2] << 16 | w.head[o + 3] * 16777216;
  ok(String.fromCharCode(...w.head.slice(0, 4)) === 'RIFF' && u32(40) === w.size - 44 && u32(24) === 44100, 'a WAV, its header right: ' + w.size + ' bytes');
  ok(w.size > 2.5 * 176400 && w.size < 3.6 * 176400, 'about 3 seconds of 44.1 kHz stereo 16 bits: ' + (w.size / 176400).toFixed(2) + ' s');
  ok(meta.markers.length === 1 && meta.markers[0].name === 'Avec aperçu' && meta.markers[0].t > 0.8 && meta.markers[0].t < 1.6, 'a marker at the sound sent: ' + JSON.stringify(meta.markers));
  ok(await s6.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')).history.slice(-1)[0].rec) === wn, 'the history knows the recording');
  await s6.click('nav a[data-view="recs"]'); await s6.waitForSelector('.recs .r');
  ok(await s6.locator('.recs .r').count() === 1 && (await s6.textContent('.recs .r small')).includes('WAV'), 'the recordings view: ' + await s6.textContent('.recs .r small'));
  const [lab] = await Promise.all([s6.waitForEvent('download'), s6.click('.recs button:text("Repères (Audacity)")')]);
  const lt = require('fs').readFileSync(await lab.path(), 'utf8');
  ok(/^\d+\.\d{3}\t\d+\.\d{3}\tAvec aperçu\n$/.test(lt), 'Audacity labels: ' + JSON.stringify(lt));
  const [wd] = await Promise.all([s6.waitForEvent('download'), s6.click('.recs button:text("Télécharger")')]);
  ok(require('fs').statSync(await wd.path()).size === w.size, 'the WAV downloaded whole');
  if (shots) await s6.screenshot({ path: shots + '/sets_enregistrements.png' });
  /* Opus */
  await s6.click('nav a[data-view="params"]'); await s6.click('button[data-k="tawa-sets-recfmt"][data-to="opus"]');
  await s6.click('#recbtn'); await s6.waitForTimeout(2500); await s6.click('#recbtn'); await s6.waitForTimeout(800);
  await s6.click('nav a[data-view="recs"]'); await s6.waitForTimeout(500);
  ok(await s6.locator('.recs .r').count() === 2 && (await s6.textContent('.recs .r small')).includes('Opus'), 'an Opus recording too: ' + await s6.textContent('.recs .r small'));
  await s6.locator('.recs .r').first().locator('button:text("Supprimer")').click(); await s6.waitForTimeout(500);
  ok(await s6.locator('.recs .r').count() === 1, 'deleted');
  /* export with the previews, into another browser */
  await sw(s6, 'tawa-exprev', true);
  const [ex] = await Promise.all([s6.waitForEvent('download'), s6.click('#export')]);
  const ej = JSON.parse(require('fs').readFileSync(await ex.path(), 'utf8'));
  ok(Object.keys(ej.previews || {}).length === 1, 'the export carries the preview');
  await c6.close();
  const c7 = await b.newContext(); await c7.addInitScript(fake);
  const s7 = await c7.newPage(); s7.on('pageerror', (e) => errs.push(e.message)); await s7.goto(url);
  await s7.setInputFiles('#import', { name: 'x.json', mimeType: 'application/json', buffer: Buffer.from(JSON.stringify(ej)) }); await s7.waitForTimeout(500);
  await s7.click('svg.pk'); await s7.waitForTimeout(500);
  ok(await s7.evaluate(() => !$('player').paused), 'imported elsewhere: the preview plays');
  await c7.close();

  ok(!errs.length, 'no page errors ' + errs.join(' | '));
  await b.close();
  console.log(fails ? fails + ' FAILED' : 'all passed');
  process.exit(fails ? 1 : 0);
})();
