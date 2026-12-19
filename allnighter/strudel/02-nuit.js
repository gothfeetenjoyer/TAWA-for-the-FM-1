// ALL NIGHTER 2 · un set en sections : OCT+ / OCT- sur le FM-1 choisit la partie (elle tombe toutes les 4 mesures).
// Le reste se joue sur la machine : mutes, solos, filtres, variations, scènes et morph (PRESET), touches noires.
await (async () => { globalThis.FM1 || (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1ctl.js')).text()); })();
setcpm(150/4)

const kick  = s("bd*4").bank('RolandTR909')
const hats  = s("~ hh").fast(4).bank('RolandTR909')
const roll  = s("hh*16").bank('RolandTR909').gain(perlin.range(.4, 1))
const snare = s("~ ~ ~ sd ~ ~ sd sd ~ sd sd sd sd sd sd sd").bank('RolandTR909')
const roul  = note("<[~ a1 a1 a1]*4 [~ a1 a1 g1]*4>").s("sawtooth").lpf(600).decay(.12).sustain(0)
const acid  = note("a2 a3 a2 c3 a2 e3 a2 bb2").fast(2).s("sawtooth").lpf(FM1.k(4, 1, 'CUT').range(300, 4000)).lpq(15).decay(.15).sustain(0)

// les pistes du FM-1 (chacune sa tranche : mute, solo, filtre, écho, réverb) ...
$: FM1.piste(1, 'KICK',  FM1.sections([silence, kick, kick, silence, kick]))
$: FM1.piste(2, 'HATS',  { A: hats, B: roll })
$: FM1.piste(3, 'BASS',  FM1.sections([silence, silence, roul, silence, roul]))
$: FM1.piste(4, 'ACID',  FM1.sections([silence, silence, silence, acid, acid]))
$: FM1.piste(5, 'SNARE', FM1.sections([silence, silence, silence, snare, silence]))
// ... et ce qui est hors du FM-1 joue normalement
$: s("<~ ~ ~ crash>").bank('RolandTR909').slow(4).gain(.6)
