// ALL NIGHTER · un set qui avance quand TU le décides : OCT+ / OCT- sur le FM-1 = la section (CC 102, canal 16).
// Le reste se joue sur la machine : mutes, potards, touches noires, scènes. Colle tout sur https://strudel.cc
await (async () => { (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1.js')).text()); })();
setcpm(150/4)
const fm = await midin(FM1_PORT)                                        // ce qui vient du FM-1
const section = fm(102).mul(127).round().segment(1)                     // 0, 1, 2 … 5

const kick  = s("bd*4")
const hats  = s("~ hh").fast(4)
const roll  = s("hh*16").velocity(perlin.range(0.4, 1))
const clap  = s("~ cp").fast(2)
const open  = s("~ oh").fast(2)
const snare = s("~ ~ ~ sd ~ ~ sd sd ~ sd sd sd sd sd sd sd")
const roul  = note("<[~ a1 a1 a1]*4 [~ a1 a1 g1]*4>").s("bass")
const acid  = note("a2 a3 a2 c3 a2 e3 a2 bb2").fast(2).s("acid").velocity("<0.7 1>*8")

$: fm1(section.pick([
  hats,                                                       // 0  intro : les hats seuls
  stack(kick, hats, s("<vox:0 ~ ~ ~>")),                      // 1  le kick arrive, une voix
  stack(kick, hats, clap, roul),                              // 2  la basse
  stack(kick, roll, clap, roul, acid.ccn(FM1CC.acid.cutoff).ccv(saw.slow(8).range(0.1, 0.8))),   // 3  ça monte
  stack(roll, snare, s("vox:2*2")),                           // 4  le break, le roulement
  stack(kick, roll, clap, open, note("[~ a1 c2 a1]*4").s("bass"), acid, s("<vox:0 ~ vox:3 ~>")),  // 5  le drop
]))
