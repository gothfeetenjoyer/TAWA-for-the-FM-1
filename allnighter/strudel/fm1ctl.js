// SPDX-License-Identifier: MPL-2.0
// ALL NIGHTER 2 · le kit contrôleur. Le PC fait le son (Strudel, tes samples), le FM-1 le mixe et le joue, à la main.
//
// En haut de ton code Strudel (une seule ligne ; elle ne recharge pas le kit s'il est déjà là, donc elle marche aussi
// sans internet une fois chargée) :
//   await (async () => { globalThis.FM1 || (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1ctl.js')).text()); })();
//
// Puis :
//   $: FM1.piste(1, 'KICK', s("bd*4"))                         une piste : son orbit, sa tranche de console sur le FM-1
//   $: FM1.piste(2, 'HATS', { A: s("~ hh"), B: s("hh*16") })   jusqu'à 8 variations A..H, choisies sur le FM-1 (à la mesure)
//   .lpf(FM1.k(3, 1, 'CUT').range(300, 5000))                  un potard « macro » du FM-1 (piste 3, potard 1), 0..1
//   FM1.pads(['bd:3', 'hey', { s: 'cp', room: .5 }])           les 16 pads du FM-1 (page PADS)
//   $: FM1.sections([intro, montee, drop])                    OCT- / OCT+ : la section, toutes les 4 mesures ({ every: 1 } : à la mesure)
//
// Deux chemins. Le DIRECT : volumes, mutes, solos, filtres, envois d'écho et de réverb, kills, ROLL, TAPE STOP,
// BLACKOUT agissent dans le moteur audio du navigateur, à l'instant, sur le son qui joue déjà (une tranche de console
// branchée sur chaque orbit de Strudel). Le MUSICAL : variations, sections, macros passent par Strudel (il prépare
// ses notes 0,1 s à l'avance) et tombent à la mesure.
//
// Le plan MIDI (le FM-1 vers le PC) : piste n sur le canal n (1..8) : CC 7 VOLUME, 74 FILTRE (64 ouvert, en dessous
// passe-bas, au-dessus passe-haut), 13 ÉCHO, 91 RÉVERB, 16..19 MACRO 1..4, 20 MUTE, 21 SOLO, 22 VARIATION (0..7),
// 24 MUTE À LA MESURE, 25 LFO. Canal 16 : CC 1 FILTRE, 2 ÉCHO (retour), 3 RÉVERB (retour), 4 DRIVE, 5 ÉCHO TEMPS,
// 6 ÉCHO RETOUR, 8 RÉVERB TAILLE, 9 LFO VITESSE, 10..13 PADS VOLUME, PITCH, DÉCOUPE, ÉCHO, 30..40 les touches noires
// (127 tenue), 102 SECTION, 103 VARIATION, 110 PLAY, 111 REC ; notes 36..51 les pads.
// Le PC vers le FM-1 : SysEx F0 7D 41 4E, puis 10 bonjour, 11 un nom, 12 les vumètres, 13 la mesure, 14 un texte.
(function () {
  'use strict';
  var G = globalThis;
  if (G.FM1 && G.FM1.__st) return;                    // déjà là : on garde tout (le MIDI, la console, l'état)

  var VERSION = '2.1';
  var NT = 8, PADS_T = 9, ORB0 = 100;                 // les pistes 1..8 sur les orbits 101..108 ; les pads : 109
  var log = function (m) { try { (G.logger || console.log)('[fm1] ' + m); } catch (e) { console.log('[fm1] ' + m); } };
  var clamp = function (v, a, b) { return v < a ? a : v > b ? b : v; };

  // ------------------------------------------------------------------------------------------------------ l'état ---
  function trackState() {
    return { level: 100, filter: 64, echo: 0, reverb: 0, macro: [64, 64, 64, 64], mute: 0, solo: 0, lfo: 0,
             req: 0, cur: 0, due: -1, nv: 0, from: 0, nvar: 1, name: '', names: [], mq: -1, kname: ['', '', '', ''] };
  }
  var st = {
    t: [], g: { filter: 64, echo: 100, reverb: 100, drive: 0, etime: 40, efb: 60, rsize: 64, lrate: 50,
                plevel: 100, ppitch: 64, pcut: 127, pecho: 0 },
    keys: 0, section: { req: 0, cur: 0, due: -1, nv: 0, from: 0, every: 4 }, variation: 0,
    pads: [], rec: null, lastPiste: -1e9, evalT: 0, nameTimer: 0,
    clk: { t: 0, cyc: 0, cps: 0.5, seen: -1e9, wall: 0, lastCps: 0 }, playing: false,
    midi: { acc: null, inp: null, out: null, sysex: false, warned: false },
    audio: null, fm1Seen: false
  };
  for (var i = 0; i <= PADS_T; i++) st.t[i] = trackState();
  st.t[PADS_T].name = 'PADS';

  // ---------------------------------------------------------------------------------------------- l'audio direct ---
  var A = null;                                       // les nœuds, quand le moteur de Strudel existe
  function ac() { return G.getAudioContext ? G.getAudioContext() : null; }
  function now() { return A ? A.ctx.currentTime : 0; }
  function setNow(p, v, tc) {                         // tout de suite, lissé (pas de clic), ce qui était prévu oublié
    if (!A) return;
    var t = A.ctx.currentTime;
    if (p.cancelAndHoldAtTime) p.cancelAndHoldAtTime(t); else { p.cancelScheduledValues(t); p.setValueAtTime(p.value, t); }
    p.setTargetAtTime(v, t, tc || 0.006);
  }
  function lvlGain(v) { var x = v / 100; return x * x; }   // 100 = 0 dB, 127 = +4 dB
  function djf(v, lp, hp) {                     // le filtre DJ : 64 ouvert, à gauche passe-bas, à droite passe-haut
    var f1 = 22000, f2 = 10;
    if (v < 62) f1 = 20000 * Math.pow(2, -(64 - v) / 64 * 8);
    else if (v > 66) f2 = 20 * Math.pow(2, (v - 64) / 63 * 9);
    setNow(lp.frequency, f1, 0.012);
    setNow(hp.frequency, f2, 0.012);
  }
  function mk(type, o) {
    var n;
    if (type === 'gain') { n = A.ctx.createGain(); n.channelCount = 2; n.channelCountMode = 'explicit'; n.gain.value = o == null ? 1 : o; }
    else if (type === 'lp' || type === 'hp') { n = A.ctx.createBiquadFilter(); n.type = type === 'lp' ? 'lowpass' : 'highpass';
      n.frequency.value = type === 'lp' ? 22000 : 10; n.Q.value = 0.9; }
    return n;
  }
  function buildStrip(i) {
    var s = { in: mk('gain'), hp: mk('hp'), lp: mk('lp'), lfo: mk('lp'), lvl: mk('gain', lvlGain(st.t[i].level)),
              gate: mk('gain'), echo: mk('gain', 0), rev: mk('gain', 0), an: A.ctx.createAnalyser(), out: mk('gain') };
    s.an.fftSize = 256;
    s.in.connect(s.hp); s.hp.connect(s.lp); s.lp.connect(s.lfo); s.lfo.connect(s.lvl); s.lvl.connect(s.gate);
    s.gate.connect(s.out); s.gate.connect(s.echo); s.gate.connect(s.rev); s.gate.connect(s.an);
    s.echo.connect(A.echoIn); s.rev.connect(A.revIn);
    A.strips[i] = s;
    applyTrack(i);
    return s;
  }
  function curve(k) {                                 // le drive : une tangente douce
    var n = 1024, c = new Float32Array(n), j;
    for (j = 0; j < n; j++) { var x = j / (n - 1) * 2 - 1; c[j] = Math.tanh(k * x) / Math.tanh(k); }
    return c;
  }
  function impulse(sec) {                             // la réverb : un bruit qui s'éteint, en stéréo
    var r = A.ctx.sampleRate, n = Math.max(1, Math.floor(r * sec)), b = A.ctx.createBuffer(2, n, r), ch, j;
    for (ch = 0; ch < 2; ch++) {
      var d = b.getChannelData(ch);
      for (j = 0; j < n; j++) d[j] = (Math.random() * 2 - 1) * Math.pow(1 - j / n, 3.2);
    }
    return b;
  }
  function buildMaster() {
    var c = A.ctx;
    A.sum = mk('gain');                               // ce que Strudel envoie (ses orbits, nos tranches comprises)
    A.black = mk('gain');                             // BLACKOUT : le sec coupé, les retours sonnent encore
    A.echoIn = mk('gain'); A.revIn = mk('gain');
    A.throwG = mk('gain', 0);                         // ECHO THROW : tout part dans l'écho
    A.echoD = c.createDelay(4); A.echoFb = mk('gain', 0.5); A.echoLp = mk('lp'); A.echoHp = mk('hp'); A.echoRet = mk('gain', 1);
    A.echoLp.frequency.value = 3200; A.echoHp.frequency.value = 180;
    A.echoIn.connect(A.echoD); A.echoD.connect(A.echoLp); A.echoLp.connect(A.echoHp); A.echoHp.connect(A.echoFb);
    A.echoFb.connect(A.echoD); A.echoHp.connect(A.echoRet);
    A.conv = c.createConvolver(); A.revRet = mk('gain', 1);
    A.revIn.connect(A.conv); A.conv.connect(A.revRet);
    A.eqIn = mk('gain');
    A.sum.connect(A.black); A.black.connect(A.eqIn); A.black.connect(A.throwG); A.throwG.connect(A.echoIn);
    A.echoRet.connect(A.eqIn); A.revRet.connect(A.eqIn);
    A.eqL = c.createBiquadFilter(); A.eqL.type = 'lowshelf'; A.eqL.frequency.value = 220;
    A.eqM = c.createBiquadFilter(); A.eqM.type = 'peaking'; A.eqM.frequency.value = 1100; A.eqM.Q.value = 0.6;
    A.eqH = c.createBiquadFilter(); A.eqH.type = 'highshelf'; A.eqH.frequency.value = 4200;
    A.mHp = mk('hp'); A.mLp = mk('lp');
    A.dDry = mk('gain', 1); A.dWet = mk('gain', 0); A.shaper = c.createWaveShaper(); A.shaper.curve = curve(3); A.shaper.oversample = '2x';
    A.fx = mk('gain');
    A.eqIn.connect(A.eqL); A.eqL.connect(A.eqM); A.eqM.connect(A.eqH); A.eqH.connect(A.mHp); A.mHp.connect(A.mLp);
    A.mLp.connect(A.dDry); A.mLp.connect(A.shaper); A.shaper.connect(A.dWet); A.dDry.connect(A.fx); A.dWet.connect(A.fx);
    // ROLL : une ligne à retard qui se reboucle sur la dernière fraction de temps ; TAPE STOP : une ligne qui ralentit
    A.dry = mk('gain', 1); A.rollIn = mk('gain', 1); A.rollD = c.createDelay(4); A.rollFb = mk('gain', 0); A.rollOut = mk('gain', 0);
    A.tapeD = c.createDelay(3); A.tapeOut = mk('gain', 0);
    A.fx.connect(A.dry); A.fx.connect(A.rollIn); A.rollIn.connect(A.rollD); A.rollD.connect(A.rollFb); A.rollFb.connect(A.rollD);
    A.rollD.connect(A.rollOut); A.fx.connect(A.tapeD); A.tapeD.connect(A.tapeOut);
    A.lim = c.createDynamicsCompressor(); A.lim.threshold.value = -1; A.lim.knee.value = 0; A.lim.ratio.value = 20;
    A.lim.attack.value = 0.002; A.lim.release.value = 0.12;
    A.dry.connect(A.lim); A.rollOut.connect(A.lim); A.tapeOut.connect(A.lim);
    A.out = mk('gain'); A.lim.connect(A.out); A.out.connect(c.destination);
    A.an = c.createAnalyser(); A.an.fftSize = 512; A.out.connect(A.an);
    applyGlobal(); reverbSize(true);
  }
  function hookOutput(o) {                            // la sortie de Strudel passe désormais par notre master
    if (!o || o.__fm1) return;
    var init = Object.getPrototypeOf(o).initializeAudio;
    o.initializeAudio = function () { init.call(this); this.__hooked = null; hookDest(this); };
    o.__fm1 = true;
    hookDest(o);
  }
  function hookDest(o) {
    if (!o.destinationGain || o.__hooked === o.destinationGain) return;
    try { o.destinationGain.disconnect(); } catch (e) {}
    o.destinationGain.connect(A.sum);
    o.__hooked = o.destinationGain;
  }
  function stripFor(orbit) {
    var n = Number(orbit) - ORB0;
    return n >= 1 && n <= PADS_T ? (A.strips[n] || buildStrip(n)) : null;
  }
  function hookController(ctl) {                      // chaque orbit d'une piste, branché sur sa tranche
    if (!ctl || ctl.__fm1) return;
    var get = Object.getPrototypeOf(ctl).getOrbit;
    ctl.getOrbit = function (n, channels) {
      if (this.nodes[n] == null) {
        var s = stripFor(n), o = this.output, cd = o.connectToDestination;
        if (s) o.connectToDestination = function (input, ch) { input.connect(s.in); cd(s.out, ch); };
        try { return get.call(this, n, channels); } finally { o.connectToDestination = cd; }
      }
      return get.call(this, n, channels);
    };
    Object.keys(ctl.nodes || {}).forEach(function (n) {   // les orbits déjà là
      var s = stripFor(n);
      if (s) { var orb = ctl.nodes[n]; try { orb.output.disconnect(); } catch (e) {} orb.output.connect(s.in);
               ctl.output.connectToDestination(s.out); }
    });
    ctl.__fm1 = true;
    hookOutput(ctl.output);
  }
  var broke = false;
  function audio() {                                  // le moteur prêt (et rebranché si Strudel l'a refait)
    if (broke) return null;
    try { return audioUp(); } catch (e) {             // (Strudel a changé son moteur : le son continue, sans console)
      broke = true;
      log('le contrôle direct ne marche pas avec cette version de Strudel (' + e.message + ') : le son continue');
      return null;
    }
  }
  function audioUp() {
    var c = ac();
    if (!c || !G.getSuperdoughAudioController) return null;
    if (!A || A.ctx !== c) {
      A = { ctx: c, strips: [] };
      buildMaster();
      for (var i = 1; i <= PADS_T; i++) buildStrip(i);
      log('console branchée (retard de sortie du navigateur : ' +
          Math.round(((c.outputLatency || 0) + (c.baseLatency || 0)) * 1000) + ' ms)');
    }
    var ctl = G.getSuperdoughAudioController();
    if (ctl !== A.ctl) { A.ctl = ctl; hookController(ctl); }
    hookOutput(ctl.output);
    return A;
  }

  function gateOf(i) {
    var t = st.t[i], any = 0, j;
    if (i === PADS_T) return 1;
    for (j = 1; j <= NT; j++) any |= st.t[j].solo;
    return any ? (t.solo ? 1 : 0) : (t.mute ? 0 : 1);
  }
  function applyTrack(i) {
    var s = A && A.strips[i], t = st.t[i];
    if (!s) return;
    setNow(s.lvl.gain, lvlGain(i === PADS_T ? st.g.plevel : t.level));
    djf(i === PADS_T ? 64 : t.filter, s.lp, s.hp);
    setNow(s.echo.gain, Math.pow((i === PADS_T ? st.g.pecho : t.echo) / 127, 1.5));
    setNow(s.rev.gain, Math.pow(t.reverb / 127, 1.5));
    setNow(s.gate.gain, gateOf(i), 0.004);
    if (!t.lfo) setNow(s.lfo.frequency, 22000, 0.02);
  }
  function applyGates() { for (var i = 1; i <= NT; i++) if (A && A.strips[i]) setNow(A.strips[i].gate.gain, gateOf(i), 0.004); }
  var ETIME = [0.25, 0.5, 0.75, 1, 1.5, 2], ENAME = ['1/16', '1/8', '3/16', '1/4', '3/8', '1/2'];
  var LBARS = [0.25, 0.5, 1, 2, 4, 8];
  function beat() { return 1 / (st.clk.cps * 4 || 2); }   // un temps, en secondes (un cycle = une mesure de 4 temps)
  function applyGlobal() {
    if (!A) return;
    var g = st.g;
    djf(g.filter, A.mLp, A.mHp);
    setNow(A.echoRet.gain, lvlGain(g.echo));
    setNow(A.revRet.gain, lvlGain(g.reverb));
    setNow(A.dWet.gain, g.drive / 127); setNow(A.dDry.gain, 1 - 0.6 * g.drive / 127);
    applyEcho();
  }
  function applyEcho() {
    if (!A) return;
    var thr = st.keys >> 2 & 1;
    setNow(A.echoD.delayTime, clamp(ETIME[Math.floor(st.g.etime * 6 / 128)] * beat(), 0.01, 3.9), 0.08);   // (un temps qui glisse : une bande)
    setNow(A.echoFb.gain, thr ? 0.78 : st.g.efb / 127 * 0.85, 0.02);
  }
  var revTimer = 0;
  function reverbSize(at) {
    clearTimeout(revTimer);
    revTimer = setTimeout(function () { if (A) A.conv.buffer = impulse(0.4 + st.g.rsize / 127 * 5.6); }, at ? 0 : 150);
  }

  // --------------------------------------------------------------------------------- les touches noires (direct) ---
  var BK = ['LOW-PASS', 'HIGH-PASS', 'ECHO THROW', 'ROLL 1/4', 'ROLL 1/8', 'ROLL 1/16', 'TAPE STOP', 'KILL LOW',
            'KILL MID', 'KILL HIGH', 'BLACKOUT'];
  function gridNext(t) {                              // le prochain double-croche après t (l'horloge de Strudel)
    var c = st.clk, s16 = 1 / (c.cps * 16);
    if (!c.cps || !c.t) return t;
    var k = Math.ceil((t - c.t) / s16 - 1e-6);
    return c.t + k * s16;
  }
  function blackKey(k, on) {
    var was = st.keys >> k & 1, t, c;
    if (was === on) return;
    st.keys = on ? st.keys | 1 << k : st.keys & ~(1 << k);
    if (!audio()) return;
    t = now(); c = A.ctx;
    switch (k) {
      case 0: case 1: {                               // les balayages : 2 temps vers le bas (ou le haut)
        var p = k === 0 ? A.mLp.frequency : A.mHp.frequency;
        if (on) { p.cancelScheduledValues(t); p.setValueAtTime(Math.max(p.value, 20), t);
                  p.exponentialRampToValueAtTime(k === 0 ? 260 : 2600, t + 2 * beat()); }
        else djf(st.g.filter, A.mLp, A.mHp);
        break;
      }
      case 2: setNow(A.throwG.gain, on ? 1 : 0, 0.01); setNow(A.echoRet.gain, on ? Math.max(1, lvlGain(st.g.echo)) : lvlGain(st.g.echo)); applyEcho(); break;
      case 3: case 4: case 5: roll(on, [1, 0.5, 0.25][k - 3] * beat()); break;
      case 6: tape(on); break;
      case 7: setNow(A.eqL.gain, on ? -40 : 0, 0.004); break;
      case 8: setNow(A.eqM.gain, on ? -40 : 0, 0.004); break;
      case 9: setNow(A.eqH.gain, on ? -40 : 0, 0.004); break;
      case 10:
        setNow(A.black.gain, on ? 0 : 1, 0.003);
        setNow(A.echoIn.gain, on ? 0 : 1, 0.003); setNow(A.revIn.gain, on ? 0 : 1, 0.003);
        break;
    }
    if (on) say(BK[k]);
  }
  var rollOn = 0;
  function roll(on, len) {
    var t;
    if (on) {
      rollOn++;
      t = Math.max(gridNext(now() + 0.003), now() + 0.003);   // (sur la grille : la boucle commence sur un temps)
      A.rollD.delayTime.cancelScheduledValues(t); A.rollD.delayTime.setValueAtTime(clamp(len, 0.02, 3.9), t);
      A.rollFb.gain.cancelScheduledValues(t); A.rollFb.gain.setValueAtTime(1, t);
      A.rollIn.gain.cancelScheduledValues(t); A.rollIn.gain.setTargetAtTime(0, t, 0.002);
      A.rollOut.gain.cancelScheduledValues(t); A.rollOut.gain.setTargetAtTime(1, t, 0.002);
      A.dry.gain.cancelScheduledValues(t); A.dry.gain.setTargetAtTime(0, t, 0.002);
    } else if (--rollOn <= 0) {
      rollOn = 0;
      setNow(A.rollOut.gain, 0, 0.004); setNow(A.dry.gain, (st.keys >> 6 & 1) ? 0 : 1, 0.004);
      setNow(A.rollIn.gain, 1, 0.004); setNow(A.rollFb.gain, 0, 0.004);
    }
  }
  function tape(on) {
    var t = now(), T = clamp(2 * beat(), 0.4, 1.5), n = 64, cv = new Float32Array(n), j;
    if (on) {
      for (j = 0; j < n; j++) { var x = j / (n - 1) * T; cv[j] = x * x / (2 * T); }   // la vitesse de 1 à 0 en T
      A.tapeD.delayTime.cancelScheduledValues(t); A.tapeD.delayTime.setValueAtTime(0, t);
      A.tapeD.delayTime.setValueCurveAtTime(cv, t + 0.001, T);
      A.tapeOut.gain.cancelScheduledValues(t); A.tapeOut.gain.setTargetAtTime(1, t, 0.002);
      A.tapeOut.gain.setTargetAtTime(0, t + T * 0.9, 0.03);
      A.dry.gain.cancelScheduledValues(t); A.dry.gain.setTargetAtTime(0, t, 0.002);
    } else {
      setNow(A.tapeOut.gain, 0, 0.003); setNow(A.dry.gain, rollOn ? 0 : 1, 0.003);
      A.tapeD.delayTime.cancelScheduledValues(0); A.tapeD.delayTime.setValueAtTime(0, t + 0.02);
    }
  }

  // ------------------------------------------------------------------------------------- l'horloge et le musical ---
  function lfoTick(t, cyc) {                          // les LFO des pistes, calés sur la mesure (rampes d'un 16e)
    var bars = LBARS[Math.floor(st.g.lrate * 6 / 128)], i, s, d, ph, f;
    for (i = 1; i <= NT; i++) {
      s = A.strips[i]; d = st.t[i].lfo / 127;
      if (!s || !d) continue;
      ph = ((cyc + 1 / 16) / bars) % 1;
      f = 22000 * Math.pow(2, -d * 6 * (0.5 - 0.5 * Math.cos(2 * Math.PI * ph)));
      s.lfo.frequency.linearRampToValueAtTime(f, t + 1 / (st.clk.cps * 16));
    }
  }
  function tick(hap, t, cps) {                        // chaque double-croche de Strudel, à l'heure de l'audio
    var cyc = Number(hap.whole ? hap.whole.begin : hap.part.begin), step = Math.round(cyc * 16), c = st.clk,
        clean = hap.value && hap.value.fm1clock === 'c';
    if (clean) c.cleanWall = performance.now();
    else if (performance.now() - (c.cleanWall || -1e9) < 1500) return;   // (celle des pistes : en secours seulement)
    if (step <= c.seen && (step >= c.seen - 2 || step > c.seen - 64 && performance.now() - c.wall < 40)) return;
    if (step < c.seen) landAll(-1);                   // (une fois par 16e, même empilée ; loin en arrière, après un
                                                      // silence : Strudel est reparti du début)
    c.seen = step; c.t = t; c.cyc = step / 16; c.cps = cps || c.cps; c.wall = performance.now();
    if (!st.playing) { st.playing = true; applyEcho(); }
    if (step % 16 === 0) landAll(Math.floor(step / 16));
    if (!audio()) return;
    var s16 = step % 16, bar = Math.floor(step / 16), i, tr;
    if (s16 === 0) {                                  // une barre de mesure : les mutes en attente tombent pile dessus
      for (i = 1; i <= NT; i++) {
        tr = st.t[i];
        if (tr.mq >= 0) { tr.mute = tr.mq; tr.mq = -1; var s = A.strips[i];
          if (s) { s.gate.gain.cancelScheduledValues(t - 0.004); s.gate.gain.setTargetAtTime(gateOf(i), t - 0.004, 0.002); } }
      }
      if (Math.abs(c.lastCps - c.cps) > 1e-6) { c.lastCps = c.cps; applyEcho(); }
    }
    lfoTick(t, step / 16);
    var vars = [];
    for (i = 1; i <= NT; i++) vars.push(st.t[i].cur & 7);
    sendAt(t, sx(0x13, [s16, bar & 127, bar >> 7 & 127, Math.round(cps * 2400) & 127, Math.round(cps * 2400) >> 7 & 127,
                              st.section.cur & 127].concat(vars)));
    recTick(step);
  }
  // Une variation, une section : demandée, elle tombe sur la première barre de mesure que Strudel n'a pas encore
  // envoyée au son (l'horloge le dit), jamais selon l'ordre des lectures : l'éditeur de strudel.cc lit le motif
  // 2 mesures en avance pour ses dessins (punchcard, scope), et ces lectures-là ne décident rien.
  function ask(o, v, every) {
    o.req = v;
    if (!st.playing) { o.cur = v; o.due = -1; return; }          // (à l'arrêt : tout de suite)
    var e = every || 1, next = Math.floor(st.clk.seen / 16) + 1;
    o.due = Math.ceil(next / e) * e; o.nv = v; o.from = next - 1;
  }
  function latch(o, cyc) {                            // (une lecture avant la demande : Strudel est reparti du début)
    return o.due >= 0 && (cyc >= o.due || cyc < o.from) ? o.nv : o.cur;
  }
  function land(o, bar) { if (o.due >= 0 && (bar < 0 || bar >= o.due)) { o.cur = o.nv; o.due = -1; } }
  function landAll(bar) { for (var i = 1; i <= NT; i++) land(st.t[i], bar); land(st.section, bar); }
  function macro(v) { return v <= 64 ? v / 128 : 0.5 + (v - 64) / 126; }   // 0..1, le milieu du potard (64) : 0,5
  var CLEAN = { fm1clock: 'c' }, EMB = { fm1clock: 'e' };
  function clockPat(v) { return G.pure(v).segment(16).onSchedule(tick, true); }
  function onEval() {                                 // (Strudel évalue : les noms à renvoyer, l'horloge à brancher)
    var t = performance.now(), P = G.Pattern && G.Pattern.prototype;
    if (t - st.lastPiste > 2500) st.evalT = t;        // (un nouveau code : ce qu'il ne nomme plus s'efface)
    st.lastPiste = t;
    clearTimeout(st.nameTimer);
    st.nameTimer = setTimeout(sendNames, 250);
    if (P && P.p && !P.p.__fm1) {                     // l'horloge propre : une étiquette à elle, dès que ton code en a
      var orig = P.p, busy = false;                   // (Strudel refait .p à chaque évaluation : on la reprend)
      P.p = function (id) {
        var r = orig.call(this, id);
        if (!busy && typeof id === 'string' && !(id.charAt(0) === '_' || id.charAt(id.length - 1) === '_')) {
          busy = true;
          try { orig.call(clockPat(CLEAN), 'fm1clock'); } catch (e) {}
          busy = false;
        }
        return r;
      };
      P.p.__fm1 = true;
    }
    audio();
  }
  function name7(s, n) {                              // ce que l'écran du FM-1 sait écrire
    s = String(s == null ? '' : s);
    if (s.normalize) s = s.normalize('NFD');
    return s.replace(/[\u0300-\u036f]/g, '').toUpperCase().replace(/[^ -~]/g, '').slice(0, n);
  }

  // ------------------------------------------------------------------------------------------------- les pads ---
  function padValue(p) {
    if (p == null) return null;
    if (typeof p === 'string') { var m = p.split(':'); return m.length > 1 ? { s: m[0], n: Number(m[1]) || 0 } : { s: p }; }
    return Object.assign({}, p);
  }
  function padHit(k) {
    var v = padValue(st.pads[k]);
    if (!v || !audio() || !G.superdough) return;
    var g = st.g, t = now() + 0.004, dur = g.pcut >= 124 ? 4 : 0.03 + Math.pow(g.pcut / 127, 2) * 2;
    v.orbit = ORB0 + PADS_T;
    v.speed = (v.speed == null ? 1 : v.speed) * Math.pow(2, (g.ppitch - 64) / 64);
    if (g.pcut < 124) { v.clip = 1; v.release = v.release == null ? 0.02 : v.release; }
    try { G.superdough(v, t, dur, st.clk.cps || 0.5); } catch (e) { log('pad ' + (k + 1) + ' : ' + e.message); }
    if (st.rec) st.rec.hits.push({ k: k, t: t - ((A.ctx.outputLatency || 0) + (A.ctx.baseLatency || 0)) });
  }
  function recStart() {                               // REC : la mesure suivante, tes pads, en mini-notation
    st.rec = { hits: [], from: -1, armed: true };
    say('REC...');
  }
  function recTick(step) {
    var r = st.rec;
    if (!r) return;
    if (r.from < 0) { if (step % 16 === 15) r.from = step + 1; return; }
    if (step < r.from + 16) return;
    st.rec = null;
    var c = st.clk, s16 = 1 / (c.cps * 16), cells = [], j;
    for (j = 0; j < 16; j++) cells.push([]);
    r.hits.forEach(function (h) {                     // l'heure entendue -> la double-croche la plus proche
      var pos = Math.round(c.cyc * 16 + (h.t - c.t) / s16) - r.from;
      if (pos >= 0 && pos < 16) {
        var p = padValue(st.pads[h.k]), nm = p ? (p.s || 'pad') + (p.n ? ':' + p.n : '') : 'pad';
        if (cells[pos].indexOf(nm) < 0) cells[pos].push(nm);
      }
    });
    var mini = cells.map(function (x) { return !x.length ? '~' : x.length === 1 ? x[0] : '[' + x.join(',') + ']'; }).join(' ');
    var line = 's("' + mini + '")';
    log('REC : ' + line);
    try { navigator.clipboard.writeText(line).catch(function () {}); } catch (e) {}
    say(r.hits.length ? 'REC COPIE' : 'REC VIDE');
  }

  // ---------------------------------------------------------------------------------------- PLAY (au mieux) ---
  function play(on) {
    var b = Array.prototype.slice.call(document.querySelectorAll('button')), want = on ? /play/i : /stop/i, i;
    if (G.strudelMirror && G.strudelMirror.toggle) { G.strudelMirror[on ? 'evaluate' : 'stop'] ? G.strudelMirror[on ? 'evaluate' : 'stop']() : G.strudelMirror.toggle(); return; }
    for (i = 0; i < b.length; i++)
      if (want.test((b[i].title || '') + ' ' + (b[i].getAttribute('aria-label') || '') + ' ' + b[i].textContent)) { b[i].click(); return; }
    if (!on && G.hush) G.hush();
  }

  // ------------------------------------------------------------------------------------------------- le MIDI ---
  function sx(cmd, data) { return [0xF0, 0x7D, 0x41, 0x4E, cmd].concat(data.map(function (b) { return b & 127; }), [0xF7]); }
  function send(d) { var o = st.midi.out; if (o && (st.midi.sysex || d[0] !== 0xF0)) try { o.send(d); } catch (e) {} }
  function sendAt(t, d) {                             // à l'heure de l'audio t (le battement de l'écran, pile)
    var o = st.midi.out;
    if (!o || !st.midi.sysex || !A) return;
    var ts = A.ctx.getOutputTimestamp ? A.ctx.getOutputTimestamp() : null, at = 0;
    if (ts && ts.performanceTime) at = ts.performanceTime + (t - ts.contextTime) * 1000;
    try { at > performance.now() ? o.send(d, at) : o.send(d); } catch (e) {}
  }
  function say(txt) { send(sx(0x14, Array.prototype.map.call(name7(txt, 24), function (ch) { return ch.charCodeAt(0); }))); }
  function sendNames() {
    var i, k, j, t;
    for (i = 1; i <= PADS_T; i++) {
      t = st.t[i];
      if (i !== PADS_T && (t.at || 0) < st.evalT) { t.name = ''; t.nvar = 1; t.kname = ['', '', '', '']; }
      send(sx(0x11, [i - 1, t.nvar].concat(Array.prototype.map.call(name7(t.name, 10), function (c) { return c.charCodeAt(0); }))));
      for (k = 0; k < 4; k++)
        send(sx(0x11, [32 + (i - 1) * 4 + k, 0].concat(Array.prototype.map.call(name7(t.kname[k], 8), function (c) { return c.charCodeAt(0); }))));
    }
    for (j = 0; j < 16; j++) {
      var p = padValue(st.pads[j]);
      send(sx(0x11, [16 + j, 0].concat(Array.prototype.map.call(name7(p ? (p.s || '') + (p.n ? ':' + p.n : '') : '', 8),
                                                         function (c) { return c.charCodeAt(0); }))));
    }
  }
  var TRK = { 7: 'level', 74: 'filter', 13: 'echo', 91: 'reverb' };
  var GLB = { 1: 'filter', 2: 'echo', 3: 'reverb', 4: 'drive', 5: 'etime', 6: 'efb', 8: 'rsize', 9: 'lrate',
              10: 'plevel', 11: 'ppitch', 12: 'pcut', 13: 'pecho' };
  function onMidi(e) {
    var d = e.data, s = d[0] & 0xF0, ch = (d[0] & 15) + 1, c = d[1], v = d[2];
    if (!st.fm1Seen) { st.fm1Seen = true; log('le FM-1 parle'); }
    if (d[0] === 0xF0) { if (d[4] === 0x50) log('FM-1 : ALL NIGHTER ' + (d[5] | 0) + '.' + (d[6] | 0)); return; }
    if (s === 0x90 && ch === 16 && v > 0 && c >= 36 && c < 52) { padHit(c - 36); return; }
    if (s !== 0xB0) return;
    audio();
    if (ch >= 1 && ch <= NT) {
      var t = st.t[ch];
      if (TRK[c]) { t[TRK[c]] = v; applyTrack(ch); }
      else if (c >= 16 && c <= 19) t.macro[c - 16] = v;
      else if (c === 20) { t.mute = v >= 64 ? 1 : 0; t.mq = -1; applyGates(); }
      else if (c === 21) { t.solo = v >= 64 ? 1 : 0; applyGates(); }
      else if (c === 22) ask(t, v & 7);
      else if (c === 24) t.mq = v >= 64 ? 1 : 0;
      else if (c === 25) { t.lfo = v; applyTrack(ch); }
    } else if (ch === 16) {
      if (GLB[c]) {
        st.g[GLB[c]] = v;
        if (c >= 10 && c <= 13) applyTrack(PADS_T); else if (c === 8) reverbSize(); else applyGlobal();
      }
      else if (c >= 30 && c <= 40) blackKey(c - 30, v >= 64 ? 1 : 0);
      else if (c === 102) ask(st.section, v, st.section.every);
      else if (c === 103) st.variation = v;
      else if (c === 110 && v >= 64) play(!st.playing);
      else if (c === 111 && v >= 64) recStart();
    }
  }
  function portOk(p) { var n = (p.name || '') + ' ' + (p.manufacturer || ''); return G.FM1_PORT ? n.indexOf(G.FM1_PORT) >= 0 : /ALL NIGHTER|FM-1/i.test(n); }
  function bind() {
    var acc = st.midi.acc, inp = null, out = null;
    if (!acc) return;
    acc.inputs.forEach(function (p) { if (!inp && portOk(p)) inp = p; });
    acc.outputs.forEach(function (p) { if (!out && portOk(p)) out = p; });
    if (inp !== st.midi.inp) {
      if (st.midi.inp) st.midi.inp.removeEventListener('midimessage', onMidi);
      if (inp) inp.addEventListener('midimessage', onMidi);
      st.midi.inp = inp;
    }
    if (out !== st.midi.out) {
      st.midi.out = out;
      if (out) { log('FM-1 trouvé : ' + out.name); send(sx(0x10, [2, 0])); setTimeout(sendNames, 300); }
    }
    if (!inp && !st.midi.warned) { st.midi.warned = true; log('pas de FM-1 « ALL NIGHTER » branché (le son marche quand même)'); }
  }
  function midiStart() {
    if (!navigator.requestMIDIAccess) { log('ce navigateur n\'a pas le MIDI (prends Chrome ou Edge)'); return; }
    var go = function (acc, sysex) { st.midi.acc = acc; st.midi.sysex = sysex; acc.addEventListener('statechange', bind); bind(); };
    navigator.requestMIDIAccess({ sysex: true }).then(function (a) { go(a, true); }, function () {
      log('SysEx refusé : le FM-1 marche, mais son écran ne saura pas ce qui joue');
      navigator.requestMIDIAccess().then(function (a) { go(a, false); }, function (e) { log('MIDI refusé : ' + e); });
    });
  }
  setInterval(function () {                           // les vumètres, 20 fois par seconde ; Strudel arrêté ?
    if (st.playing && performance.now() - st.clk.wall > 600) { st.playing = false; st.clk.seen = -1e9; landAll(-1); send(sx(0x13, [0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])); }
    if (!A || !st.midi.out || !st.midi.sysex) return;
    var buf = new Float32Array(256), m = [], i;
    function peak(an) {
      var b = an.fftSize === 256 ? buf : new Float32Array(an.fftSize), j, p = 0;
      an.getFloatTimeDomainData(b);
      for (j = 0; j < b.length; j++) p = Math.max(p, Math.abs(b[j]));
      return p > 1e-4 ? clamp(Math.round((20 * Math.log10(p) + 48) / 48 * 127), 0, 127) : 0;
    }
    for (i = 1; i <= PADS_T; i++) m.push(A.strips[i] ? peak(A.strips[i].an) : 0);
    m.push(peak(A.an));
    send(sx(0x12, m));
  }, 50);

  // ------------------------------------------------------------------------------------------- ce que tu écris ---
  function trackNo(n) { n = Math.round(Number(n)); if (!(n >= 1 && n <= NT)) throw new Error('fm1 : piste 1 à 8, pas ' + n); return n; }
  var fm1 = {
    __st: st, version: VERSION,
    piste: function (n, nom, pats) {
      onEval();
      n = trackNo(n);
      if (pats === undefined) { pats = nom; nom = ''; }
      var t = st.t[n], p;
      t.at = performance.now();
      t.name = nom || ('PISTE ' + n);
      if (pats && typeof pats === 'object' && !(pats instanceof G.Pattern) && !Array.isArray(pats)) {
        var keys = Object.keys(pats).slice(0, 8), list = keys.map(function (k) { return G.reify(pats[k]); });
        t.nvar = list.length; t.names = keys;
        p = G.signal(function (c) { return clamp(latch(t, Math.floor(Number(c) + 1e-9)), 0, list.length - 1); }).segment(1).pick(list);
      } else if (Array.isArray(pats)) {
        t.nvar = Math.min(8, pats.length); t.names = [];
        var l2 = pats.slice(0, 8).map(G.reify);
        p = G.signal(function (c) { return clamp(latch(t, Math.floor(Number(c) + 1e-9)), 0, l2.length - 1); }).segment(1).pick(l2);
      } else { t.nvar = 1; p = G.reify(pats); }
      return G.stack(p.orbit(ORB0 + n), clockPat(EMB));   // (l'horloge de secours, si ton code n'a pas d'étiquette)
    },
    k: function (n, potard, nom) {                    // un potard macro du FM-1 (0..1), pour n'importe quel paramètre
      onEval();
      n = trackNo(n);
      var k = clamp(Math.round(Number(potard) || 1), 1, 4) - 1;
      if (nom) { st.t[n].kname[k] = String(nom); st.t[n].at = Math.max(st.t[n].at || 0, st.evalT); }
      return G.signal(function () { return macro(st.t[n].macro[k]); });
    },
    pads: function (list) { onEval(); st.pads = (list || []).slice(0, 16); return G.silence; },
    sections: function (list, opt) {                  // OCT- / OCT+ : la section, toutes les 4 mesures (ou every)
      onEval();
      var every = Math.max(1, Math.round((opt && opt.every) || 4)), l = list.map(G.reify), o = st.section;
      o.every = every;
      return G.signal(function (c) { return clamp(latch(o, Math.floor(Number(c) + 1e-9)), 0, l.length - 1); }).segment(1).pick(l);
    },
    section: function () { return G.signal(function () { return st.section.cur; }); },
    variation: function () { return G.signal(function () { return macro(st.variation); }); },
    hello: function () { send(sx(0x10, [2, 0])); }, // (redemande l'état du FM-1)
    node: function () { return audio() && A.out; }, // la sortie, après tout (pour un oscilloscope, un enregistreur)
    state: st
  };
  G.FM1 = fm1;
  midiStart();
  audio();
  log('kit ALL NIGHTER ' + VERSION + ' chargé');
})();
