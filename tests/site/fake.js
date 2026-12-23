// SPDX-License-Identifier: MPL-2.0
// the fake FM-1 on Web MIDI the site's tests put in the page (addInitScript)
/* the FM-1: INFO, NOW, PLAY, KEY, KEEP, FREE, QUEUE (level 2: fm.level), SCENE and the glide (level 3), KIT and HOLD (level 4: fm.kd, fm.kk, fm.mine), SCREEN (level 5), the switches kept (level 7: fm.own), what it plays in `fm.b`; its bar clock moved
   by the test (fm.bars(n)); fm.real: a drop waits for its build (else a sound sent is in at once, as the older checks
   expect); every frame the page sent in fm.raw (replayed in the simulator by run.sh). Level 8: the
   voices, zone 1: fm.bank as the page wrote it, fm.vset, fm.vs (what plays), fm.vkeys, fm.vrev */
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
  /* the voices (level 8) */
  const u32 = (u, i) => (u[i] | u[i + 1] << 8 | u[i + 2] << 16 | u[i + 3] << 24) >>> 0, le = (x) => [x & 255, x >>> 8 & 255, x >>> 16 & 255, x >>> 24];
  fm.bank = null; fm.vset = Array.from({ length: 8 }, () => [0, 0, 0, 0, 0, 0]); fm.vs = []; fm.vh = []; fm.vkeys = {}; fm.vrev = 1; fm.hits = []; fm.vs1 = null;
  const voice = (cmd, u) => { const say = (code, d = []) => setTimeout(() => inp.onmidimessage({ data: Uint8Array.from([0xf0, 0x7d, 0x43, 0x48, 0x50 | cmd, code, ...pack7(d), 0xf7]) }), 1);
    if (cmd === 1) return say(0, [...le(118784), ...le(fm.bank ? fm.bank.length : 0), ...(fm.bank ? fm.bank.slice(4, 8) : [0, 0, 0, 0]), 24, ...fm.vset.flat()]);
    if (cmd >= 2 && cmd <= 4 && fm.step !== 255) return say(1);
    if (cmd === 2) { fm.w = Array(u32(u, 0)).fill(0); fm.bank = null; return say(0); }
    if (cmd === 3) { u.slice(4).forEach((x, i) => (fm.w[u32(u, 0) + i] = x)); return say(0); }
    if (cmd === 4) { u.slice(0, 16).forEach((x, i) => (fm.w[i] = x)); fm.bank = fm.w; return say(0); }
    if (cmd === 7) { fm.vset[u[0]] = u.slice(1, 7); return say(0); }
    if (cmd === 8) { const s = u[0] ? fm.vkeys[u[0]] || [] : fm.vs; return say(0, [u[0], s.length / 6, ...s]); }
    if (cmd === 9) { const s = u.slice(2, 2 + 6 * u[1]); if (u[0]) fm.vh = s; else { fm.vs = s; fm.vrev = fm.vrev + 1 & 255; } return say(0); }
    if (cmd === 10) { fm.hits.push(u.slice(0, 2)); return say(0); }
    say(2); };
  const steps = () => { fm.vs = fm.vh; fm.vh = []; fm.vrev = fm.vrev + 1 & 255; };
  const out = { name: 'TAWA FM-1', state: 'connected', send(d) {
    const cmd = d[4] & 15, u = unpack7(Array.from(d.slice(5, d.length - 1)));
    fm.sent.push([cmd, ...u]); fm.raw.push(Array.from(d, (x) => x.toString(16).padStart(2, '0')).join('').toUpperCase());
    if (d[4] >> 4 === 1) { if (fm.level >= 8) voice(cmd, u); return; }
    if (cmd === 1) answer(1, 0, [1, 1, 16, 12, 1, fm.tempo & 255, fm.tempo >> 8, 0, 0, ...(fm.level >= 2 ? [fm.level] : [])]);
    else if (cmd === 2) answer(2, 0, [...fm.b, fm.tempo & 255, fm.tempo >> 8, ...(fm.level >= 2 ? [fm.barn & 255, fm.barn >> 8, fm.step, fm.pc === 1 ? 2 : 0, fm.pc, Math.max(0, left()), ...(fm.level >= 3 ? [fm.gl] : []), ...(fm.level >= 8 ? [fm.vrev, fm.barn & 7, 0] : [])] : [])]);
    else if (cmd === 7 && fm.level >= 2) {
      steps();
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
    else if (cmd === 5) { fm.keys[u[0]] = u.slice(1, 29); fm.vkeys[u[0] + 1] = fm.vh; fm.vh = []; answer(5, 0, []); }
    else if (cmd === 6) { fm.keys[u[0]] = null; answer(6, 0, []); }
    else answer(cmd, 2, []);
  } };
  navigator.requestMIDIAccess = async () => ({ outputs: new Map([['o', out]]), inputs: new Map([['i', inp]]), onstatechange: null });
  window.wakes = 0;
  Object.defineProperty(navigator, 'wakeLock', { value: { request: async () => { window.wakes++; return { release: async () => {} }; } } });
}
module.exports = fake;
