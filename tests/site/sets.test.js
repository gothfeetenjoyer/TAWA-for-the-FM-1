// SPDX-License-Identifier: MPL-2.0
// TAWA sets against a fake FM-1 (app/ui/main.c set_sysex's answers): sh tests/site/run.sh
const { chromium, devices } = require('playwright');
const port = process.argv[2] || '8766', shots = process.argv[3] || '', url = `http://127.0.0.1:${port}/sets.html`;
let fails = 0;
const ok = (c, what) => { console.log((c ? 'ok   ' : 'FAIL ') + what); if (!c) fails++; };

/* the FM-1: INFO, NOW, PLAY, KEY, KEEP, FREE, what it plays in `fm.b` */
function fake() {
  const pack7 = (b) => { const o = []; for (let i = 0; i < b.length; i += 7) { const g = b.slice(i, i + 7); let h = 0; g.forEach((x, j) => h |= (x >> 7 & 1) << j); o.push(h, ...g.map((x) => x & 127)); } return o; };
  const unpack7 = (s) => { const o = []; for (let i = 0; i < s.length; i += 8) for (let j = 1; j < 8 && i + j < s.length; j++) o.push(s[i + j] | (s[i] >> (j - 1) & 1) << 7); return o; };
  const fm = window.fm = { b: Array.from({ length: 28 }, (_, i) => [0x54, 60, 50, 50, 20, 5, 1, 0, 0x34, 0x12, 4, 0, 0, 0, 5, 0x41][i] || 0), tempo: 1750, keys: Array(15).fill(null), sent: [] };
  const inp = { name: 'TAWA FM-1', onmidimessage: null };
  const answer = (cmd, code, data) => setTimeout(() => inp.onmidimessage && inp.onmidimessage({ data: Uint8Array.from([0xf0, 0x7d, 0x43, 0x48, 0x70 | cmd, code, ...pack7(data), 0xf7]) }), 3);
  const out = { name: 'TAWA FM-1', state: 'connected', send(d) {
    const cmd = d[4] & 15, u = unpack7(Array.from(d.slice(5, d.length - 1)));
    fm.sent.push([cmd, ...u]);
    if (cmd === 1) answer(1, 0, [1, 1, 16, 12, 1, fm.tempo & 255, fm.tempo >> 8, 0, 0]);
    else if (cmd === 2) answer(2, 0, [...fm.b, fm.tempo & 255, fm.tempo >> 8]);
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
  const b = await chromium.launch();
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
  ok(dots.A === 'cd g2' && dots.B === 'cd g1' && dots.C === 'cd g0' && dots.D === 'cd g1', 'compatibility: same key, a fifth, too far, too slow: ' + JSON.stringify(dots));
  await s2.click('.lhead button:text("Compatibles")');
  ok(await s2.locator('tbody tr').count() === 3, 'the Compatibles filter leaves 3 sounds');
  await s2.click('.lhead button:text("Compatibles")');
  await s2.uncheck('#usebpm'); await s2.waitForTimeout(50);
  ok(await s2.evaluate(() => [...document.querySelectorAll('tbody tr')].find((tr) => tr.querySelector('.nm').firstChild.textContent === 'D').querySelector('.cd').className) === 'cd g2', 'BPM du son off: the tempo no longer counts');
  await s2.check('#usebpm');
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

  ok(!errs.length, 'no page errors ' + errs.join(' | '));
  await b.close();
  console.log(fails ? fails + ' FAILED' : 'all passed');
  process.exit(fails ? 1 : 0);
})();
