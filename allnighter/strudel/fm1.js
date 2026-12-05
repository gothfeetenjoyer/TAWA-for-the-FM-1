// SPDX-License-Identifier: MPL-2.0
// ALL NIGHTER · le kit Strudel. Tu écris ton Strudel comme d'habitude et tu l'entoures de fm1(...) : c'est le FM-1 qui
// joue, sans retard (les sons, leurs mutes, leurs filtres sont dans la machine).
//
// En haut de ton code Strudel :
//   await (async () => { (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1.js')).text()); })();
//
// Les noms de sons :
//   bd kick · sd snare rim · cp clap · hh ch hat · oh openhat      la batterie (canal 10)
//   bass    note("a1 a1 c2").s("bass")                             la basse (canal 1), notes tenues = legato
//   acid    note("a2 a3").s("acid")  (.velocity(1) : accent)       l'acid (canal 2), notes liées = glisse
//   vox     s("vox:3")  = ta voix 4 (0 = la 1re)                   VOX 1 (canal 3) ; vox2 : VOX 2 (canal 4)
// Les potards du FM-1 depuis Strudel : .ccn(FM1CC.acid.cutoff).ccv(sine.range(0.2, 0.9)) ; FM1CC.filter, FM1CC.echo.
// Un son que le FM-1 n'a pas ne joue pas (aucune erreur). Autre nom de port : FM1_PORT = '...' après le chargement.
var FM1_PORT = 'ALL NIGHTER FM-1';
var FM1_DRUMS = { bd: 36, kick: 36, sd: 38, snare: 38, rim: 38, cp: 39, clap: 39, hh: 42, ch: 42, hat: 42, oh: 46, openhat: 46 };
var FM1CC = (function () {
  var tracks = { kick: ['level', 'pitch', 'tail', 'drive'], snare: ['level', 'tune', 'decay', 'tone'],
                 clap: ['level', 'tune', 'decay', 'tone'], hats: ['level', 'tune', 'decay', 'tone'],
                 bass: ['level', 'filter', 'drive', 'sound'], acid: ['level', 'cutoff', 'echo', 'sound'],
                 vox: ['level', 'pitch', 'length', 'echo'], vox2: ['level', 'pitch', 'length', 'echo'] };
  var cc = { filter: 74, echo: 75, mute: {} }, t = 0;
  for (var name in tracks) {
    cc[name] = {};
    for (var k = 0; k < 4; k++) cc[name][tracks[name][k]] = 20 + 4 * t + k;
    cc.mute[name] = 52 + t;                        // .ccv(1) coupe la piste, .ccv(0) la remet
    t++;
  }
  return cc;
})();
function fm1(pat, port) {
  return pat.fmap(function (v) {
    var o = Object.assign({}, v), s = String(v.s == null ? '' : v.s).toLowerCase(), n = Number(v.n) || 0;
    if (s in FM1_DRUMS) { o.note = FM1_DRUMS[s]; o.midichan = 10; }
    else if (s === 'bass' || s === 'acid') {
      o.midichan = s === 'bass' ? 1 : 2;
      if (o.note == null) o.note = v.n != null ? v.n : (s === 'bass' ? 33 : 45);
      if (s === 'acid' && v.velocity == null) o.velocity = 0.7;   // (0,9 par défaut serait toujours un accent)
    }
    else if (s === 'vox' || s === 'vox2') { o.midichan = s === 'vox' ? 3 : 4; o.note = 60 + (((n | 0) % 16) + 16) % 16; }
    else if (o.note == null || s) { o.note = 0; o.midichan = 16; o.velocity = 0; }   // (rien à jouer : un CC seul passe)
    delete o.s; delete o.n;
    return o;
  }).midi(port || FM1_PORT);
}
