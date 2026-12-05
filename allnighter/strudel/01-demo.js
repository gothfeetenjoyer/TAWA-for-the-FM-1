// ALL NIGHTER · démo. Le FM-1 branché en USB, Chrome, https://strudel.cc : colle tout, Ctrl+Entrée.
// (Sous Windows : ferme l'onglet d'installation, la page VOX et FL Studio : un seul programme à la fois parle au FM-1.)
await (async () => { (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1.js')).text()); })();
setcpm(150/4)

$: fm1(stack(
  s("bd*4"),                                              // kick
  s("~ hh").fast(4),                                      // hats sur les contretemps
  s("~ cp").fast(2),                                      // clap sur 2 et 4
  note("<[~ a1 a1 a1]*4 [~ a1 a1 c2]*4>").s("bass"),      // basse roulante
  note("a2 a3 a2 c3 a2 e3 a2 bb2").fast(2).s("acid")      // acid
    .velocity("<0.7 1 0.7 0.85>*4")                       //   au-dessus de 0,8 : accent
    .ccn(FM1CC.acid.cutoff).ccv(sine.slow(16).range(0.2, 0.9)),   //   son filtre qui s'ouvre
  s("<vox:0 ~ ~ ~>"),                                     // ta voix 1, toutes les 4 mesures
))
