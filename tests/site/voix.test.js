// SPDX-License-Identifier: MPL-2.0
// TAWA sets' VOIX page against the fake FM-1 (fake.js, level 8): sh tests/site/run.sh
const { chromium } = require('playwright');
const fake = require('./fake.js');
const port = process.argv[2] || '8766', shots = process.argv[3] || '', url = `http://127.0.0.1:${port}/sets.html`;
let fails = 0;
const ok = (c, what) => { console.log((c ? 'ok   ' : 'FAIL ') + what); if (!c) fails++; };
/* a WAV, 44.1 kHz stereo: `quiet` s of silence, `sec` of a voice-like buzz, `quiet` again */
function wav(sec, quiet, f) {
  const R = 44100, n = Math.round((sec + 2 * quiet) * R), b = Buffer.alloc(44 + 4 * n);
  b.write('RIFF', 0); b.writeUInt32LE(36 + 4 * n, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(R, 24); b.writeUInt32LE(4 * R, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(4 * n, 40);
  for (let i = 0; i < n; i++) { const t = i / R - quiet, v = t >= 0 && t < sec ? 9000 * ((t * f) % 1 - 0.5) * (1 + 0.8 * Math.sin(25 * t)) : 0; b.writeInt16LE(Math.round(v), 44 + 4 * i); b.writeInt16LE(Math.round(v), 46 + 4 * i); }
  return b;
}
const file = (name, sec, f, quiet = 0.5) => ({ name, mimeType: 'audio/wav', buffer: wav(sec, quiet, f) });

(async () => {
  const b = await chromium.launch(), errs = [];
  const open = async () => { const c = await b.newContext({ viewport: { width: 1240, height: 1700 }, deviceScaleFactor: shots ? 2 : 1 }); await c.addInitScript(fake); const p = await c.newPage(); p.on('pageerror', (e) => errs.push(e.message)); p.on('dialog', (d) => d.accept()); await p.goto(url); return p; };
  const p = await open(), DB = () => p.evaluate(() => JSON.parse(localStorage.getItem('tawa-sets-v1')));
  const conn = async () => { await p.evaluate(() => { fm.level = 8; fm.step = 255; }); await p.click('#connect'); await p.waitForSelector('#state.on'); };
  const pad = (i) => p.locator('.pad').nth(i), cell = (q) => p.locator('button.st').nth(q), knob = (n) => p.locator(`.kn[aria-label="${n}"]`);
  const fm = (f) => p.evaluate(f);
  await conn();
  await p.click('#capture'); await p.fill('#f-name', 'Desert cat'); await p.click('#f-ok'); await p.waitForTimeout(100);
  await p.click('nav a[data-view="voix"]'); await p.waitForSelector('.pad');
  ok(await p.locator('.pad.vide').count() === 8 && await p.isDisabled('#v-send'), 'eight empty places, nothing to send');

  /* files in, cut to what sounds */
  await pad(0).locator('input[type=file]').setInputFiles(file('Bienvenue.wav', 0.8, 140)); await p.waitForSelector('.pad.on');
  await pad(1).locator('input[type=file]').setInputFiles(file('Attention, ça va taper.wav', 2, 110)); await p.waitForFunction(() => document.querySelectorAll('.pad:not(.vide)').length === 2);
  let d = await DB();
  ok(d.voices[0].name === 'Bienvenue' && Math.abs((d.voices[0].b - d.voices[0].a) / 16000 - 0.87) < 0.03, 'the silences cut: 0.8 s and its margins kept, ' + ((d.voices[0].b - d.voices[0].a) / 16000).toFixed(2) + ' s');
  ok((await p.textContent('.gauge p')).startsWith('2,9 s sur 14,6 s'), 'the gauge: ' + await p.textContent('.gauge p'));

  /* knobs: the arrows, a drag; baked or live */
  await knob('HAUTEUR').focus(); await p.keyboard.press('ArrowDown'); await p.keyboard.press('ArrowDown');
  await knob('SATUR.').focus(); await p.keyboard.press('PageUp');
  ok(await p.evaluate(() => document.activeElement.getAttribute('aria-label')) === 'SATUR.', 'the focus stays on the knob turned');
  const bx = await knob('ÉCHO').boundingBox(); await p.mouse.move(bx.x + 30, bx.y + 30); await p.mouse.down(); await p.mouse.move(bx.x + 30, bx.y + 3, { steps: 5 }); await p.mouse.up();
  await p.click('.seg[aria-label="Départ"] button:text("À la mesure")'); await p.waitForTimeout(150);
  d = await DB();
  ok(d.voices[1].set[0] === -2 && d.voices[1].sat === 45 && d.voices[1].set[2] === 45 && d.voices[1].set[5] === 8, 'pitch −2, saturation 45, echo 45, on the bar: ' + JSON.stringify([d.voices[1].set, d.voices[1].sat]));
  ok(JSON.stringify(await fm(() => fm.vset[1])) === '[254,19,45,80,60,8]', 'the settings on the FM-1 as they turn');

  /* the cut: its end dragged to the left */
  const sv = await p.locator('svg.big').boundingBox(), v1 = d.voices[1], X = (i) => sv.x + i / v1.len * sv.width;
  await p.mouse.move(X(v1.b) - 1, sv.y + 90); await p.mouse.down(); await p.mouse.move(X(v1.a + 24000), sv.y + 90, { steps: 6 }); await p.mouse.up();
  d = await DB();
  ok(d.voices[1].a === v1.a && Math.abs(d.voices[1].b - v1.a - 24000) < 120, 'FIN dragged: 1.5 s kept, ' + ((d.voices[1].b - d.voices[1].a) / 16000).toFixed(2));

  /* sent: refused while it plays, then whole */
  await fm(() => { fm.step = 0; }); await p.waitForTimeout(900); await p.click('#v-send'); await p.waitForTimeout(100);
  ok((await p.textContent('#msg')).includes('Arrête la musique') && await fm(() => !fm.bank), 'refused while the FM-1 plays');
  await fm(() => { fm.step = 255; }); await p.waitForTimeout(900); await p.click('#v-send'); await p.waitForFunction(() => $('v-send').textContent.includes('Sur le FM-1'), null, { timeout: 20000 });
  const bank = await fm(() => fm.bank), B = Buffer.from(bank), z = require('zlib'), crc = z.crc32 ? z.crc32(B.subarray(16)) : null;
  ok(B.toString('latin1', 0, 4) === 'TVO1' && (crc === null || B.readUInt32LE(4) === crc) && B.readUInt32LE(8) === B.length - 16, `the bank whole: ${B.length} bytes, its checksum right`);
  const e1 = 16 + 160, off = B.readUInt32LE(e1), n1 = B.readUInt32LE(e1 + 4);
  ok(B.toString('latin1', e1 + 12, e1 + 36).replace(/\0+$/, '') === 'ATTENTION, CA VA TAPER' && B.readUInt32LE(e1 + 8) === 16000 && off + (n1 + 1 >> 1) === B.length && n1 === d.voices[1].b - d.voices[1].a, 'the second voice: its name, 16 kHz, its data where it says');
  /* what the FM-1 will hear: the ADPCM decoded, loud, never clipped, silent at both ends */
  const pk = await p.evaluate(() => { const r = bake(voice(1)); let m = 0, s = 0; for (const x of r.pcm) { m = Math.max(m, Math.abs(x)); s += x * x; } return [m / 32768, Math.sqrt(s / r.n) / 32768, Math.abs(r.pcm[0]) / 32768, Math.abs(r.pcm[r.n - 1]) / 32768]; });
  ok(pk[0] > 0.75 && pk[0] < 0.99 && pk[1] > 0.25 && pk[2] < 0.02 && pk[3] < 0.05, 'levelled and saturated: peak, level, ends ' + pk.map((x) => x.toFixed(2)).join(' '));

  /* the steps: placed, a condition, a setting of its own, on the FM-1 at once */
  await cell(6 * 16 + 8).click(); await p.waitForTimeout(60);
  await p.click('.seg[aria-label="Joue"] button:text("1 tour sur 2")');
  await p.selectOption('select[aria-label="Ajouter un réglage à ce pas"]', { label: 'Hauteur' });
  await p.locator('.chip input').fill('-5'); await p.waitForTimeout(100);
  await pad(0).locator('.pn').click(); await cell(3 * 16 + 2).click(); await p.waitForTimeout(100);
  ok(JSON.stringify(await fm(() => fm.vs)) === JSON.stringify([50, 0, 128, 128, 128, 128, 104, 9, 251, 128, 128, 128]) || JSON.stringify(await fm(() => fm.vs)) === JSON.stringify([104, 9, 251, 128, 128, 128, 50, 0, 128, 128, 128, 128]), 'two steps on the FM-1: ' + JSON.stringify(await fm(() => fm.vs)));
  d = await DB(); ok(d.tracks[0].vs.length === 24, 'kept with the sound');
  ok(await p.locator('button.st.go').count() === 2 && await p.locator('button.st.in').count() > 10, 'the grid shows them and how long they last');
  await p.locator('button:text("▶ Avec le son qui joue")').click(); await p.waitForTimeout(100);
  ok(JSON.stringify(await fm(() => fm.hits[0])) === '[0,1]', 'heard over what the FM-1 plays');
  if (shots) { await fm(() => { fm.step = 4; fm.barn = 6; }); await cell(6 * 16 + 8).click(); await p.waitForTimeout(900); await p.screenshot({ path: shots + '/sets_voix.png', fullPage: true }); await fm(() => { fm.step = 255; }); }

  /* a knob and REC on the FM-1: its setting taken, its steps asked about */
  await fm(() => { fm.vset[0][0] = 3; fm.vs = fm.vs.concat([0, 1, 128, 128, 128, 128]); fm.vrev++; }); await p.waitForTimeout(1000);
  d = await DB();
  ok(d.voices[0].set[0] === 3 && d.tracks[0].vs.length === 24 && (await p.textContent('.lock')).includes('3 autres pas'), "the FM-1's TUNE taken, its steps shown, not taken by themselves");
  await p.click('button:text("Garder ceux du FM-1")'); d = await DB();
  ok(d.tracks[0].vs.length === 36 && await p.locator('button.st.go').count() === 3, 'taken when asked');
  await cell(0).click(); await p.click('button:text("Enlever ce pas")'); await p.waitForTimeout(80);
  ok(await fm(() => fm.vs.length) === 12, 'a step taken away, on the FM-1 too');

  /* with the sound: sent, kept on a key */
  await fm(() => { fm.b[8] = 9; fm.vs = []; fm.vrev++; }); await p.waitForTimeout(900);
  await p.click('nav a[data-view="all"]'); await p.locator('tbody tr').first().click(); await p.keyboard.press('Enter'); await p.waitForTimeout(400);
  ok(await fm(() => fm.vs.length) === 12, 'its steps go with it');
  await p.click('nav a[data-view="keys"]'); await p.waitForSelector('.key select'); await p.locator('.key select').nth(2).selectOption({ label: 'Desert cat' }); await p.waitForTimeout(300);
  ok(await fm(() => fm.vkeys[3].length) === 12, "and onto GENERATOR's key 3");

  /* there after a reload; exported, imported elsewhere */
  const raw = await fm(() => fm.raw);
  await p.reload(); await conn(); await p.click('nav a[data-view="voix"]'); await p.waitForSelector('svg.big');
  ok(await p.locator('.pad:not(.vide)').count() === 2 && !(await p.textContent('.pads')).includes('perdu'), 'still there after a reload');
  const [ex] = await Promise.all([p.waitForEvent('download'), p.click('#export')]), j = JSON.parse(require('fs').readFileSync(await ex.path(), 'utf8'));
  const q = await open(); await q.setInputFiles('#import', { name: 'x.json', mimeType: 'application/json', buffer: Buffer.from(JSON.stringify(j)) }); await q.waitForTimeout(500);
  await q.click('nav a[data-view="voix"]'); await q.waitForSelector('svg.big');
  const [ka, kb] = [await p.evaluate(() => vBank().crc), await q.evaluate(() => vBank().crc)];
  ok(ka === kb && await q.evaluate(() => db.tracks[0].vs.length) === 24, 'imported elsewhere: the same bank to the byte, the steps too');
  await q.evaluate(() => { voice(0).b = voice(0).len; voices()[2] = { ...voice(1), id: 'x' }; vSrc.set('x', new Int16Array(16000 * 14).fill(9000)); voices()[2].a = 0; voices()[2].b = voices()[2].len = 16000 * 14; draw(); });
  ok(await q.isDisabled('#v-send') && (await q.textContent('.gauge p')).includes('trop long'), 'too long: not sent, said so');

  if (process.env.FRAMES) require('fs').writeFileSync(process.env.FRAMES, raw.concat(await fm(() => fm.raw)).join('\n') + '\n');
  ok(!errs.length, 'no page errors ' + errs.join(' | '));
  await b.close();
  console.log(fails ? fails + ' FAILED' : 'all passed');
  process.exit(fails ? 1 : 0);
})().catch((e) => { console.log('FAIL ' + e.stack); process.exit(1); });
