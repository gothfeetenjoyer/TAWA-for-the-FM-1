// ALL NIGHTER · démo. Le FM-1 branché en USB, Chrome, https://strudel.cc : colle tout, Ctrl+Entrée.
// (Sous Windows : ferme FL Studio et la page VOX, un seul programme à la fois parle au FM-1.)
setcpm(150/4)
const fm1 = 'ALL NIGHTER FM-1'

$: note("36*4").midichan(10).midi(fm1)                                  // kick
$: note("~ 42").fast(4).midichan(10).midi(fm1)                          // hats sur les contretemps
$: note("~ 39").fast(2).midichan(10).midi(fm1)                          // clap sur 2 et 4
$: note("<[~ 33 33 33]*4 [~ 33 33 36]*4>").midichan(1).midi(fm1)        // basse roulante (canal 1)
$: note("45 57 45 48 45 60 45 51").fast(2)                              // acid (canal 2)
  .velocity("<0.7 1 0.7 0.85>*4")                                       //   au-dessus de 100/127 : accent
  .ccn(41).ccv(sine.slow(16).range(0.2, 0.9))                           //   CC 41 = CUTOFF de l'acid, qui s'ouvre
  .midichan(2).midi(fm1)
$: note("<60 ~ ~ ~>").midichan(3).midi(fm1)                             // ta voix 1, toutes les 4 mesures
