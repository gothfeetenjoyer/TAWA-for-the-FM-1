// ALL NIGHTER · un set qui avance quand TU le décides : OCT+ / OCT- sur le FM-1 = la section (CC 102, canal 16).
// Le reste se joue sur la machine : mutes, potards, touches noires, scènes. Colle tout sur https://strudel.cc
setcpm(150/4)
const fm1 = 'ALL NIGHTER FM-1'
const fm = await midin(fm1)                                             // les CC qui viennent du FM-1
const section = fm(102).mul(127).round().segment(1)                     // 0, 1, 2 … 5

const kick  = note("36*4")
const hats  = note("~ 42").fast(4)
const roll  = note("42*16").velocity(perlin.range(0.4, 1))
const clap  = note("~ 39").fast(2)
const open  = note("~ 46").fast(2)
const snare = note("~ ~ ~ 38 ~ ~ 38 38 ~ 38 38 38 38 38 38 38")

$: section.pick([
  hats,                                    // 0  intro : les hats seuls
  stack(kick, hats),                       // 1  le kick arrive
  stack(kick, hats, clap),                 // 2
  stack(kick, roll, clap),                 // 3  ça monte
  stack(roll, snare),                      // 4  le break, le roulement
  stack(kick, roll, clap, open),           // 5  le drop
]).midichan(10).midi(fm1)

const roul = note("<[~ 33 33 33]*4 [~ 33 33 31]*4>")
$: section.pick([silence, silence, roul, roul, silence, note("[~ 33 36 33]*4")]).midichan(1).midi(fm1)

const acid = note("45 57 45 48 45 60 45 51").fast(2).velocity("<0.7 1>*8")
$: section.pick([silence, silence, silence, acid.ccn(41).ccv(saw.slow(8).range(0.1, 0.8)), silence, acid])
  .midichan(2).midi(fm1)

$: section.pick([note("<60 ~ ~ ~>"), silence, silence, note("<61 ~>"), note("62*2"), note("<60 ~ 63 ~>")])
  .midichan(3).midi(fm1)                                                // tes voix (page VOX)
