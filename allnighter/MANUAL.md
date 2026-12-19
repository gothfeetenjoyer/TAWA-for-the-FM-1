# ALL NIGHTER 2 — mode d'emploi

**Nuit d'extase.** Le PC fait **tout le son** avec [Strudel](https://strudel.cc) et **tes samples**, sans limite de
place. Le FM-1 devient une **machine de performance façon Digitakt** : 8 pistes avec mutes, solos, filtres, envois
d'écho et de réverb, 4 macros chacune, des variations de motifs, 16 scènes et un morph entre deux, des effets de
performance sur les touches noires, 16 pads, et un écran qui montre ce qui joue. Tout ça s'active avec **une ligne** en
haut de ton code Strudel.

Le FM-1 ne fait plus de son lui-même (pour une machine autonome, sans PC, il y a TAWA).

## Démarrer

1. Installe ALL NIGHTER depuis https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/ (Chrome ou Edge). TAWA et
   ALL NIGHTER gardent chacun leurs sauvegardes.
2. Branche le FM-1 en USB. Sous Windows, ferme l'onglet d'installation et FL Studio : un seul programme à la fois
   parle au FM-1.
3. Ouvre https://strudel.cc dans Chrome et mets cette ligne tout en haut de ton code :

   ```js
   await (async () => { globalThis.FM1 || (0, eval)(await (await fetch('https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/fm1ctl.js')).text()); })();
   ```

4. **Ctrl+Entrée.** Chrome demande d'autoriser les appareils MIDI : accepte (avec les messages « SysEx », c'est ce
   qui permet à l'écran du FM-1 de savoir ce qui joue). L'écran du FM-1 dit **STRUDEL OK**.
5. Joue. Le son sort du PC.

La ligne ne recharge pas le kit s'il est déjà là : elle marche même sans internet une fois chargée. Pour prendre une
nouvelle version du kit, recharge la page de Strudel.

Deux modèles à coller : [`strudel/01-demo.js`](strudel/01-demo.js) (tout joue) et
[`strudel/02-nuit.js`](strudel/02-nuit.js) (un set en sections que tu fais avancer avec OCT+).

## Ton code

```js
setcpm(175/4)                                   // un cycle = une mesure de 4 temps
samples('github:ton-pseudo/tes-sons')           // tes samples (ou l'onglet « sounds » de strudel.cc : un dossier de ton PC)

$: FM1.piste(1, 'KICK', s("kick*4"))            // la piste 1 du FM-1 s'appelle KICK
$: FM1.piste(2, 'HATS', {                       // jusqu'à 8 variations (A à H), choisies sur le FM-1
     A: s("~ hh").fast(4),
     B: s("hh*16").gain(perlin.range(.5, 1)),
   })
$: FM1.piste(3, 'ACID', note("a1 a2 a1 c2").s("sawtooth")
     .lpf(FM1.k(3, 1, 'CUT').range(300, 5000)))  // le potard 1 de la piste 3, nommé CUT sur l'écran
FM1.pads(['kick:3', 'hey', 'siren', 'crash'])   // les pads (jusqu'à 16)
```

- **`FM1.piste(n, 'NOM', motif)`** : met le motif sur la piste n (1 à 8) du FM-1. Avec `{ A: ..., B: ... }`, chaque
  lettre est une variation, et la variation choisie sur le FM-1 entre **à la mesure suivante** (pile sur le temps,
  même avec un `punchcard` ou un `scope` dans ton code ; à l'arrêt, tout de suite).
- **`FM1.k(n, potard, 'NOM')`** : un des 4 potards « macro » de la piste n, de 0 à 1. Tu le mets où tu veux : `lpf`,
  `lpq`, `speed`, `n`, `degradeBy`, `room`… (`.range(a, b)` pour l'échelle). Au milieu, là où il démarre, il vaut
  0,5 tout rond : avec `.range(a, b)` centré sur ta valeur, le morceau démarre tel que tu l'as écrit.
- **`FM1.pads([...])`** : les 16 pads de la page PADS. Un nom de sample (`'bd:3'`) ou un objet (`{ s: 'cp', room: .5 }`).
- **`FM1.sections([intro, montee, drop])`** : OCT+ / OCT- choisit la partie, qui change **toutes les 4 mesures**
  (`FM1.sections([...], { every: 1 })` : à la mesure).
- Garde les étiquettes `$:` (ou `nom:`) devant chaque ligne qui joue, comme d'habitude.
- Ce que tu écris sans `FM1.piste` joue normalement, sans tranche sur le FM-1 (le master et les touches noires
  l'atteignent quand même).

## Pourquoi c'est instantané

Le 5 décembre, une première « manette » avait été retirée : le son réagissait trop tard. Strudel prépare ses notes
environ 0,1 s à l'avance, et un son déjà lancé garde ses réglages jusqu'à sa fin.

ALL NIGHTER 2 passe par **deux chemins** :

- **Le chemin direct.** Le kit branche une tranche de console sur chaque piste, directement dans le moteur audio du
  navigateur. Volumes, mutes, solos, filtres, envois d'écho et de réverb, kills, ROLL, TAPE STOP, BLACKOUT agissent **à
  l'instant, sur le son qui joue déjà**.
- **Le chemin musical.** Variations, sections et macros passent par Strudel et tombent **à la mesure**, comme sur une
  Digitakt : le petit retard de Strudel ne s'entend pas.

Mesuré le 19 déc. 2026 avec le vrai moteur de Strudel (1.4) : **3 à 17 ms** par le chemin direct, contre **250 ms à
1,3 s** par l'ancien chemin. S'y ajoute le retard de la carte son du PC : la console de Strudel l'affiche au chargement
(`[fm1] console branchée (retard de sortie du navigateur : … ms)`). Une carte son USB le réduit.

## Les pages

**SELECT** tourne entre les pages ; chaque bouton saute à la sienne.

| Bouton | Page | Touches 1-8 | Touches 9-16 | K1 | K2 | K3 | K4 |
|---|---|---|---|---|---|---|---|
| **HOME** | MIX | tapée : mute ; maintenue : ses potards sur K1-K4 | solo des pistes 1-8 | FILTRE master | ÉCHO (retour) | RÉVERB (retour) | DRIVE master |
| **EDIT** | PISTE | choisir la piste | ses variations A-H | VOLUME | FILTRE | ÉCHO (envoi) | RÉVERB (envoi) |
| **SEQ** | MOTIFS | choisir la piste | ses variations A-H | macro 1 | macro 2 | macro 3 | macro 4 |
| **ARP** | PADS | les 16 pads | | VOLUME | PITCH | DÉCOUPE | ÉCHO |
| **ENV** | MACROS | choisir la piste | mutes 1-8 | macro 1 | macro 2 | macro 3 | macro 4 |
| **FX** | FX | comme MIX | comme MIX | ÉCHO TEMPS | ÉCHO RETOUR | RÉVERB TAILLE | LFO VITESSE |
| **GLO** | SET | les 16 scènes | | MUTES (tout de suite / à la mesure) | MORPH A | MORPH B | MORPH |

- **MIX** : maintiens une touche 1-8 et tourne K1-K4 pour sa tranche. Lâchée sans avoir tourné de potard, elle coupe
  ou remet la piste. Le mute est instantané, ou **à la mesure** si tu l'as réglé sur SET (K1) : la piste clignote
  jusqu'à ce qu'il tombe.
- **FILTRE** (pistes et master) : au milieu OPEN ; à gauche passe-bas, à droite passe-haut, comme un filtre de table DJ.
- **PISTE / MOTIFS** : la variation demandée clignote jusqu'à la mesure suivante. MOTIFS montre les variations de
  toutes les pistes ; une lettre éteinte n'existe pas dans ton code.
- **Les potards ne sautent jamais** : ce sont des encodeurs, ils partent de la valeur en cours.

## Les boutons

| Bouton | |
|---|---|
| **PLAY** | lance ou arrête Strudel (le kit appuie sur son bouton) ; sinon Ctrl+Entrée et Ctrl+. |
| **SAVE** | garde les scènes et réglages dans le FM-1 |
| **REC** | enregistre tes pads pendant la mesure suivante : le kit l'écrit en mini-notation (`s("bd ~ [bd,hey] ~ …")`) dans la console de Strudel et le copie, à coller dans ton code |
| **LFO** | un LFO calé sur le tempo sur le filtre de la piste choisie (ou maintenue) ; sa vitesse : FX K4 |
| **OCT- / OCT+** | la SECTION (`FM1.sections`) |
| **SEL** + touche blanche | rappeler une scène ; maintenue 1,5 s : la garder |
| **PRESET** (encodeur) | le **morph** : tous les réglages glissent de la scène A à la scène B (choisies sur SET) |
| **ALGORITHM** (encodeur) | MIX, PADS, FX, SET : la VARIATION globale (`FM1.variation()`) ; ailleurs : la piste |

## Les touches noires (maintenues, instantanées)

De gauche à droite : **LOW-PASS** (le master se ferme en 2 temps), **HIGH-PASS**, **ECHO THROW** (tout part dans
l'écho), **ROLL 1/4**, **ROLL 1/8**, **ROLL 1/16** (le son bégaie sur la dernière fraction de temps, calé sur la
grille), **TAPE STOP** (le son ralentit et s'arrête), **KILL LOW**, **KILL MID**, **KILL HIGH** (les trois bandes,
comme sur une table DJ), **BLACKOUT** (tout coupé, l'écho et la réverb résonnent : lâche pour le drop).

## Scènes et morph

Une scène garde les mutes, les solos, tous les potards (pistes, macros, master, FX, pads) et les variations. Rappel :
**SEL** + touche (ou une touche sur SET) ; maintenue 1,5 s : elle garde ce qui joue. Seul ce qui change part vers le PC.

Le **morph** : choisis deux scènes sur SET (K2, K3) et tourne **PRESET** : tous les potards glissent de l'une à
l'autre ; les mutes, solos et variations basculent au milieu. Une montée de 16 mesures d'un seul geste.

## L'écran

En haut : la page (ou le dernier réglage), le tempo de Strudel, la mesure et le temps, un point qui bat. **PAS DE PC**
: le kit ne répond pas (Strudel fermé, pas évalué, ou le MIDI refusé dans Chrome). **STOP** : Strudel est arrêté.

Les pistes portent les noms de ton code et un vumètre. Blanc : en solo (ou choisie) ; contour : coupée ; clignotant :
en attente de la mesure.

## Le plan MIDI (pour bricoler)

**Du FM-1 vers le PC.** Piste n sur le canal n (1 à 8) : CC 7 VOLUME, 74 FILTRE (64 ouvert), 13 ÉCHO, 91 RÉVERB,
16-19 MACRO 1-4, 20 MUTE, 21 SOLO, 22 VARIATION (0-7), 24 MUTE À LA MESURE, 25 LFO. Canal 16 : CC 1 FILTRE, 2 ÉCHO, 3
RÉVERB, 4 DRIVE, 5 ÉCHO TEMPS, 6 ÉCHO RETOUR, 8 RÉVERB TAILLE, 9 LFO VITESSE, 10-13 PADS (VOLUME, PITCH, DÉCOUPE,
ÉCHO), 30-40 les touches noires (127 tenue, 0 lâchée), 102 SECTION, 103 VARIATION, 110 PLAY, 111 REC ; notes 36-51 les
pads.

**Du PC vers le FM-1** (SysEx `F0 7D 41 4E …`) : 10 bonjour (le FM-1 répond et renvoie tout son état), 11 un nom, 12
les vumètres, 13 la mesure, 14 un texte. Le kit : [`strudel/fm1ctl.js`](strudel/fm1ctl.js).

## Limites

- **Le son dépend du PC** : Chrome, la carte son, Windows. Pas de PC, pas de son.
- **Un seul programme à la fois** parle au FM-1 sous Windows.
- Les **macros** (`FM1.k`) passent par Strudel : elles agissent sur les notes suivantes (environ 0,1 s), pas sur un son
  déjà lancé. Pour un geste instantané, utilise le filtre, le volume ou les envois de la piste.
- Les **solos** ne touchent que les 8 pistes du FM-1, pas ce que tu écris sans `FM1.piste`.
- Le kit s'appuie sur le moteur interne de strudel.cc (superdough). Si Strudel le change un jour, le son continue,
  seul le contrôle direct tombe ; la console le dira.
