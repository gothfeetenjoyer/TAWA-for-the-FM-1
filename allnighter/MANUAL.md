# ALL NIGHTER — mode d'emploi

**Nuit d'extase.** Le FM-1 devient le module de sons de [Strudel](https://strudel.cc) : Strudel écrit le set et envoie
des notes par USB, le FM-1 les joue avec les sons de TAWA et garde tout le contrôle live, façon Digitakt. Sans Strudel,
**PLAY** lance SOLO : le générateur de TAWA joue tout seul. La première note de Strudel arrête SOLO, qui ne revient
qu'avec PLAY. Il ne joue jamais par-dessus Strudel.

Installation : https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/ (choisir ALL NIGHTER). TAWA et ALL NIGHTER gardent
chacun leurs sauvegardes.

## Les 8 pistes

| Touche blanche | Piste | K1 | K2 | K3 | K4 |
|---|---|---|---|---|---|
| 1 | KICK | LEVEL | PITCH | TAIL | DRIVE |
| 2 | SNARE | LEVEL | TUNE | DECAY | TONE |
| 3 | CLAP | LEVEL | TUNE | DECAY | TONE |
| 4 | HATS | LEVEL | TUNE | DECAY | TONE |
| 5 | BASS | LEVEL | FILTER | DRIVE | SOUND (SAW, REESE, FM) |
| 6 | ACID | LEVEL | CUTOFF | ECHO | SOUND (303, RAVE, FM, SUPER) |
| 7 | VOX 1 | LEVEL | PITCH | LENGTH | ECHO |
| 8 | VOX 2 | LEVEL | PITCH | LENGTH | ECHO |

Sur **LIVE** (HOME), une touche **tapée** coupe ou remet la piste. **Maintenue**, elle laisse ses 4 potards à K1-K4.
Lâchée sans avoir tourné de potard, elle coupe la piste.

## Les boutons

| Bouton | |
|---|---|
| **PLAY** | SOLO marche / arrêt |
| **HOME** | LIVE : les pistes, ce qui joue |
| **EDIT** | TRACK : une piste à la fois (touches 1-8 ou ALGORITHM pour la choisir) |
| **SEQ** | SCENES : 16 scènes |
| **ARP** | VOX : tes 16 voix (touches 1-16 pour les écouter) |
| **ENV** | SOLO : le générateur |
| **FX** | FX : filtre, écho, et le plan des touches noires |
| **GLO** | MIDI : ce que Strudel doit envoyer, et ce qui arrive |
| **SAVE** | Garde tout (réglages, scènes) |
| **REC** | Tap tempo (tape 3 fois en rythme) |
| **LFO** | Le filtre qui respire sur 2 mesures (profondeur : LIVE K3) |
| **OCT- / OCT+** | La SECTION envoyée à Strudel (CC 102) : ton set passe à la partie suivante |
| **SEL** + touche blanche | Rappeler une scène ; maintenir 1,5 s : la garder |
| **SELECT** (encodeur) | Change de page |
| **PRESET** (encodeur) | Le kick : HARDTEK, TEKNO A, KICKBASS D#, BOUNCE F#, 909 DRIVE, 909, ROTTERDAM, GABBER |
| **ALGORITHM** (encodeur) | LIVE : la VARIATION envoyée à Strudel (CC 103). TRACK : la piste. SOLO : le groove de la basse |

**Potards sur LIVE** (aucune piste maintenue) : K1 FILTER (à gauche passe-bas, à droite passe-haut), K2 ECHO, K3 LFO,
K4 TEMPO. **FX** : K1 FILTER, K2 ECHO, K3 TIME (1/8, 3/16, 1/4, 3/8), K4 FEEDBACK. **SOLO** : K1 ENERGY, K2 ACID, K3 KEY,
K4 GROOVE. **VOX** : les potards de VOX 1.

**Touches blanches 9-16** (sauf SCENES et VOX) : des pads pour jouer à la main : KICK, SNARE, CLAP, HATS, puis tes voix
1 à 4.

**SOLO** (ENV) : touche 1 NEW TRACK, 2 NEW BASS, 3 NEW ACID, 4 NEW DRUMS. Toutes les 8 mesures, quelques notes changent.
De temps en temps, une de tes voix tombe.

## Les touches noires (maintenues)

De gauche à droite : **LOW-PASS**, **HIGH-PASS**, **ECHO THROW** (tout part dans l'écho), **KILL KICK**,
**KILL BASS**, **KILL ACID**, **KILL DRUMS**, **KILL VOX**, **BREAKDOWN** (kick et basse coupés), **FILL** (roulement de
caisse claire en SOLO), **BLACKOUT** (tout coupé, l'écho résonne : lâche pour le drop).

## Scènes

Une scène garde les mutes, les 32 potards des pistes et les FX. Sur **SCENES** (SEQ), une touche la rappelle ;
maintenue 1,5 s, elle garde ce qui joue. Partout ailleurs : **SEL** + touche. **SAVE** les garde à l'extinction.

## Ce que Strudel envoie

| Canal | Notes | Son |
|---|---|---|
| 10 | 36 kick, 38 snare, 39 clap, 42 hat, 46 hat ouvert | la batterie |
| 1 | toutes | la basse (notes tenues : legato) |
| 2 | toutes | l'acid (vélocité au-dessus de 100 : accent ; notes liées : glisse) |
| 3 | 60 à 75 | VOX 1 : tes voix 1 à 16 |
| 4 | 60 à 75 | VOX 2 : idem |

**CC** (n'importe quel canal) : **20 + 4 × piste + potard**, soit 20-23 KICK, 24-27 SNARE, 28-31 CLAP, 32-35 HATS,
36-39 BASS, 40-43 ACID, 44-47 VOX 1, 48-51 VOX 2. Puis 52-59 les mutes (64 et plus : coupé), 74 FILTER, 75 ECHO.

**Du FM-1 vers Strudel**, canal 16 : CC 102 la SECTION (OCT- / OCT+), CC 103 la VARIATION (ALGORITHM). Une horloge MIDI
(`$: midicmd("clock*96").midi('ALL NIGHTER FM-1')` : 24 par temps quand un cycle fait une mesure) règle le temps de
l'écho ; sans elle, c'est le tempo du FM-1.

**Le kit** : une ligne en haut de ton code, et tu écris ton Strudel comme d'habitude, entouré de `fm1(...)` :

```js
await (async () => { (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1.js')).text()); })();
setcpm(150/4)
$: fm1(stack(
  s("bd*4"), s("~ hh").fast(4), s("~ cp").fast(2),          // bd sd cp hh oh : la batterie du FM-1
  note("[~ a1 a1 a1]*4").s("bass"),                          // bass : la basse ; acid : l'acid
  s("<vox:0 ~ ~ ~>"),                                         // vox:0 à vox:15 (VOX 1), vox2:0… (VOX 2)
))
```

Pour adapter un morceau existant : remplace ses noms de samples par ceux du FM-1 et entoure le tout de `fm1(...)`. Ce
que le FM-1 n'a pas se tait, sans erreur. Les potards depuis Strudel : `.ccn(FM1CC.acid.cutoff).ccv(sine)` (aussi
`FM1CC.filter`, `FM1CC.echo`, `FM1CC.kick.pitch`, `FM1CC.mute.bass`…). Tout se joue dans le FM-1 : ses mutes, ses
touches noires et ses filtres agissent sans retard.

Deux modèles à coller sur strudel.cc : [`strudel/01-demo.js`](strudel/01-demo.js) (tout joue) et
[`strudel/02-nuit.js`](strudel/02-nuit.js) (un set en 6 sections que tu fais avancer avec OCT+).

## Tes voix

Page **VOX** : https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/vox.html (Chrome ou Edge, le FM-1 en USB, la
musique arrêtée).

1. Connecte le FM-1. Sous Windows, ferme d'abord Strudel et FL Studio : un seul programme à la fois parle au FM-1.
2. Pour chaque emplacement : **● Micro** (4 secondes au plus) ou **Fichier** (WAV, MP3, M4A…).
3. La page coupe les silences, met le volume à fond, convertit et envoie. Le FM-1 vérifie le son avant de le garder.

16 emplacements, 3 secondes chacun au plus, environ 10 secondes en tout. **✕** efface une voix, mais sa place ne revient
qu'avec **Tout effacer**.

Pour de bonnes voix : courtes et sèches (cris, « hey », un mot, une phrase), sans réverbération (l'écho du FM-1 en
ajoute), proches du micro sans saturer. Garde ta voix ou celle de tes potes : le dépôt est public.

## Limites

- Une voix de basse, une d'acid, une par piste VOX : une note nouvelle coupe la précédente.
- La synchro par horloge MIDI de Strudel est capricieuse. Les notes, elles, arrivent avec un retard fixe de 6 ms, sans
  à-coups.
- Pas de Bluetooth : 150 à 300 ms de latence avec des écouteurs, et la mémoire va aux voix.
