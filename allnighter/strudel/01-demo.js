// ALL NIGHTER 2 · démo. Le FM-1 branché en USB (firmware ALL NIGHTER), Chrome, https://strudel.cc : colle tout, Ctrl+Entrée.
// Le son sort du PC. Le FM-1 mixe : HOME (MIX) mutes, solos, filtres ; EDIT les variations ; touches noires les effets.
// (Sous Windows : ferme l'onglet d'installation et FL Studio, un seul programme à la fois parle au FM-1.)
await (async () => { globalThis.FM1 || (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1ctl.js')).text()); })();
setcpm(175/4)
// samples('github:ton-pseudo/tes-sons')       // tes samples (ou l'onglet « sounds » de strudel.cc : un dossier de ton PC)

FM1.pads(['bd:3', 'cp', 'oh', 'rim', 'crash', 'sd:2', 'hh:4', 'perc'])    // ARP (PADS) : les 16 touches les jouent

$: FM1.piste(1, 'KICK', s("bd*4").bank('RolandTR909').gain(1.2))
$: FM1.piste(2, 'HATS', {
     A: s("~ hh").fast(4).bank('RolandTR909'),
     B: s("hh*16").bank('RolandTR909').gain(perlin.range(.4, 1)),
     C: s("[~ hh]*4, ~ oh ~ oh").bank('RolandTR909'),
   })
$: FM1.piste(3, 'CLAP', { A: s("~ cp ~ cp").bank('RolandTR909'), B: s("~ cp ~ [cp cp]").bank('RolandTR909'), C: silence })
$: FM1.piste(4, 'BASS', note("[~ a1 a1 a1]*4").s("sawtooth").lpf(FM1.k(4, 1, 'CUT').range(150, 1500)).lpq(8).decay(.12).sustain(0))
$: FM1.piste(5, 'ACID', {
     A: note("a2 a3 a2 c3 a2 e3 a2 bb2").fast(2).s("sawtooth")
          .lpf(FM1.k(5, 1, 'CUT').range(300, 5000)).lpq(FM1.k(5, 2, 'RESO').range(2, 22)).decay(.15).sustain(0),
     B: note("a2*16").add(note("<0 12 7 3>")).s("sawtooth").lpf(FM1.k(5, 1, 'CUT').range(300, 5000)).lpq(18).decay(.1).sustain(0),
   })
$: FM1.piste(6, 'NAPPE', note("<a3 f3 c4 e3>").s("supersaw").slow(2).lpf(1800).attack(.5).release(2).gain(.5))
