# TAWA, mode d'emploi

**La machine à teuf générative pour le M-VAVE FM-1.** Un kick à la noire, une basse qui roule contre lui, une ligne
d'acid, des charleys, des claps, et tes voix par-dessus. Tout part d'une graine (un numéro) et bouge tout seul. Toi, tu
joues : quatre potards, seize touches, et des gestes à tenir.

![La façade du FM-1, numérotée de 1 à 7](docs/img/manuel/facade.png)

| | |
| --- | --- |
| **1** Écran | en haut la page et le BPM, puis ce qui joue, et en bas le nom des quatre potards |
| **2** KNOB1 à KNOB4 | les potards **K1 à K4** : ils règlent, dans l'ordre, les quatre noms écrits en bas de l'écran |
| **3** Boutons | les pages (HOME, EDIT, SEQ...), **PLAY**, **REC**, **SAVE**, et **SEL**, à tenir avec un autre |
| **4** SELECT, PRESETS, ALGORITHM | sur HOME : le tempo, le pattern, le groove. Ailleurs : les onglets, les presets, les parties d'une page |
| **5** MASTER | le volume général |
| **6** Touches noires | 11 effets, à tenir |
| **7** Touches blanches | 16 gestes pour changer ou secouer le morceau |

## Sommaire

1. [Premiers pas](#1-premiers-pas)
2. [Comment ça marche](#2-comment-ça-marche)
3. [HOME : les quatre pages](#3-home--les-quatre-pages)
4. [Les touches](#4-les-touches)
5. [Les drops](#5-les-drops)
6. [Le kick et la batterie](#6-le-kick-et-la-batterie)
7. [Les autres boutons](#7-les-autres-boutons)
8. [Sept techniques pour dynamiser un set](#8-sept-techniques-pour-dynamiser-un-set)
9. [TAWA sets : tes sons sur l'ordinateur](#9-tawa-sets--tes-sons-sur-lordinateur)
10. [Installer, sauvegarder](#10-installer-sauvegarder)
11. [Si quelque chose cloche](#11-si-quelque-chose-cloche)
12. [Fiche technique](#12-fiche-technique)

## 1. Premiers pas

1. Allume le FM-1 et attends HOME.
2. **PLAY** : ça joue.
3. **K1 ENERGY**, doucement de gauche à droite : de maigre à plein.
4. **K2 ACID** : la 303, d'étouffée à hurlante.
5. **Touche blanche 1, NEW TRACK** : un nouveau morceau à la mesure suivante. Recommence jusqu'à en aimer un.
6. **Touche blanche 16, DROP** : une montée, puis le drop.
7. Pour garder ce morceau : **HOME** une fois (page GENERATOR), puis une touche blanche éteinte. Il est rangé dessus.

Le FM-1 enregistre tout au prochain STOP. **SAVE** le fait tout de suite.

**BEGINNER ou EXPERT.** Un FM-1 neuf démarre en BEGINNER, avec l'essentiel. **GLO**, onglet SETUP, K3 MODE : EXPERT ouvre le
reste (quatre effets au lieu de deux, tous les onglets, la mesure de la charge).

## 2. Comment ça marche

![Le trajet du son : la graine donne la basse, l'acid et la batterie, le kick et la voix s'ajoutent](docs/img/manuel/son.png)

- **La graine** écrit la basse, l'acid et la batterie. La même graine rejoue toujours la même musique.
- **Toutes les 8 mesures**, quelques notes changent (**MUTATION** règle combien) et le filtre de l'acid dérive. Les
  changements repartent toujours du morceau d'origine : il ne se perd pas en route.
- **Rien ne casse le morceau sans toi** : ni pause de kick ni drop automatique au départ.
- **En haut de HOME**, une ligne donne la tonalité, le groove de la basse, le son de l'acid et le pattern. À droite, le
  compteur : **6.4** veut dire mesure 6, temps 4. En dessous, le *roll* montre ce qui joue : le passé en clair, la suite
  en sombre.

## 3. HOME : les quatre pages

**HOME** passe de l'une à l'autre.

![Les quatre pages de HOME : PERFORM, GENERATOR, SYNTH, VOICE](docs/img/manuel/pages.png)

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| **PERFORM** | ENERGY | ACID | FILTER | DRUM FLT |
| **GENERATOR** | MUTATION | BASS | KEY | KICK VAR |
| **SYNTH**, ACID | CUTOFF | RESO | ENV MOD | DECAY |
| **SYNTH**, BASS | CUTOFF | PUNCH | DECAY | DRIVE |
| **SYNTH**, MOD | RATE | DEPTH | DEST | SHAPE |
| **VOICE** | TUNE | FILTER | ECHO | LEVEL |

### PERFORM, pour jouer

- **ENERGY** : le groove de la basse, les charleys, les claps et la saturation, ensemble.
- **ACID** : cutoff, résonance et enveloppe, ensemble.
- **FILTER** : un filtre de DJ sur la basse et l'acid. À gauche il étouffe, à droite il ne garde que les aigus, au
  milieu il ne fait rien.
- **DRUM FLT** : le même sur la batterie.
- **ALGORITHM** : le groove de la basse, AUTO (selon l'énergie), ROLL, OFFBEAT, GALLOP ou BOUNCE.

### GENERATOR, pour composer

- **MUTATION** : combien ça change toutes les 8 mesures, et jusqu'où dérive le filtre de l'acid.
- **BASS** : le filtre et le punch de la basse. **KEY** : la tonalité. **KICK VAR** : voir [le kick](#6-le-kick-et-la-batterie).
- **ALGORITHM** : le son de la basse (SYNTH, REESE, FM BASS). **SEL + ALGORITHM** : celui de l'acid (303, RAVE FOLD, FM
  LEAD, SUPERSAW).
- **Les touches blanches sont tes morceaux**, 1 à 15 :

| Geste | |
| --- | --- |
| un clic sur une touche éteinte | y garde le morceau qui joue |
| un clic sur une touche allumée | le rejoue, à la mesure suivante |
| tenir 2 secondes | remplace l'ancien par celui qui joue |
| un double clic | l'efface |
| touche 16, **BACK** | le morceau d'avant (quatre en mémoire) |

### SYNTH, pour sculpter

**ALGORITHM** change d'onglet : ACID, BASS, MOD. Ces réglages s'ajoutent à ceux de PERFORM et GENERATOR ; au milieu, ils
ne changent rien.

**MOD** est un LFO calé sur le tempo. RATE va de 1/16 à 32 mesures, DEPTH à 0 le coupe, DEST choisit ce qu'il bouge
(ACID CUT, ACID RESO, ACID ENV, BASS CUT), SHAPE sa forme (SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM).

**NEW TRACK** tire tous ces réglages au hasard. **NEW ACID** et **NEW BASS** changent les notes et gardent le son.

### VOICE, pour parler

Huit voix à toi, jouées par-dessus la musique. Tu les découpes et tu les envoies depuis [TAWA sets](#les-voix). Rien ne
se place tout seul : une voix part quand tu la joues ou quand tu as posé un pas.

| | |
| --- | --- |
| Touches blanches 1 à 8 | jouent les voix (9 à 16 gardent leur rôle, BREAKDOWN et DROP compris) |
| **R8, R16, R32** tenues | répètent la dernière voix jouée depuis son début, en rythme ; relâchées, elle finit sa phrase |
| K1 TUNE | la hauteur, de -12 à +12 demi-tons (plus haut, c'est aussi plus rapide) |
| K2 FILTER, K3 ECHO, K4 LEVEL | son filtre, sa part d'écho, son volume |
| **REC** allumé | jouer une voix écrit un pas à cet endroit (8 mesures de 16 pas, 24 pas au plus) |
| **SEL + REC** | efface les pas de la voix choisie |

- **Sur les autres pages, SEL + touches 1 à 8** jouent les voix.
- Une seule voix parle à la fois. Pendant ce temps, la basse, l'acid et les charleys reculent un peu.
- Les pas vont avec le morceau : gardés avec lui, partis avec NEW TRACK. Les répétitions de R8, R16 et R32 ne
  s'enregistrent pas.
- Les voix restent dans le FM-1 quand tu l'éteins. **WIPE MEMORY les efface.**

## 4. Les touches

![Le rôle de chaque touche blanche et noire](docs/img/manuel/touches.png)

### Les blanches

| Touche | Nom | |
| --- | --- | --- |
| 1 | NEW TRACK | un morceau neuf : acid ou pas, groove, batterie, potards, tonalité, page SYNTH |
| 2 | NEW ACID | une autre ligne d'acid, le reste gardé |
| 3 | NEW BASS | une autre ligne de basse |
| 4 | NEW DRUMS | d'autres charleys et claps |
| 5 à 8 | ACID, BASS, HATS, CLAP | allumée : ça joue ; éteinte : coupé (CLAP coupe aussi la caisse claire) |
| 9 | ACID +12 | tenue : l'acid une octave au-dessus |
| 10 | SQUELCH | tenue : toutes les notes accentuées, le filtre balayé depuis le bas, ça couine |
| 11 | SLIDE | tenue : chaque note glisse dans la suivante |
| 12 | FILL | tenue : roulement de caisse claire et de charleys, puis la batterie revient comme avant |
| 13 | KICK VAR | un appui : une variation du kick dans cette mesure (passé la moitié, la suivante) ; tenue : une mesure sur deux |
| 14 | LOCK | allumée : plus aucune variation, la musique reste comme elle est |
| 15 | BREAKDOWN | tenue : le kick et la basse coupés, l'acid et les charleys restent |
| 16 | DROP | la montée, puis le drop |

### Les noires

| Touche | |
| --- | --- |
| **R8 R16 R32** | un roulement de kick, de plus en plus serré (sur la page VOICE : la voix répétée) |
| **DUB** | l'écho, sur la basse, l'acid, les charleys et le clap, jamais sur le kick |
| **ARP** (deux touches) | un effet sur tout le son ; la page ARP choisit lequel |
| **TRI, X4, X2** | le kick en triolets, à chaque double croche, doublé |
| **FLT** | un filtre jeté sur la basse et l'acid |
| **KIL** | les kicks coupés |

**DUB en détail.** Tant que tu tiens, la basse et l'acid reculent et leurs répétitions passent devant. Relâchée, elles
s'éteignent en 3 secondes environ. Touche tenue : K1 TIME, K2 FEEDBACK (combien ça dure), K3 TONE, K4 MIX (la force).

### Les combinaisons utiles

| | |
| --- | --- |
| **SEL + K1 à K4** | DRIVE, SCREAM, D+ SCREECH, DISTO : la saleté du kick |
| **SEL + ENV** | DROP, depuis n'importe quelle page |
| **SEL + PRESETS** (HOME) | change de kick |
| **SEL + SELECT** | le filtre de la batterie, depuis n'importe quelle page |
| **LFO tenu + K1, K2, K3** | les volumes : synthés, kick, batterie |
| **HOME + PLAY** | repart de la mesure 1 |
| **SEL + SAVE** | annule, ou refait |

## 5. Les drops

![Trois façons de jouer DROP : un appui, tenue, deux appuis](docs/img/manuel/drops.png)

| Geste sur la touche 16 | |
| --- | --- |
| un appui | la montée part au temps suivant, le drop tombe au début d'un groupe de 2 mesures (1,4 à 4,1 s à 175 BPM) |
| tenue | la montée dure tant que tu tiens, le drop tombe à la mesure d'après |
| un deuxième appui | le drop tombe à la mesure suivante |

Après le drop, le même son revient. Il ne change que si tu le demandes : NEW TRACK tapé pendant la montée arrive
sur le drop.

La montée se fait avec ce qui joue : le roulement part du rythme de ton kick, l'acid s'ouvre sur son propre riff, le
souffle finit sur la tonalité, et ENERGY règle sa densité et le silence juste avant le drop.

**Dans ENV (SONG)**, SELECT change d'onglet :

- **BUILD**, K1 STYLE : AUTO (celui qui va avec ce qui joue), ROLL, ACID, STUTTER, FILTER, SILENCE, TAPE.
- **DROP**, K1 : la longueur des montées automatiques. K3 **AUTO DROP** : OFF au départ, ou un drop toutes les 32, 64 ou
  128 mesures. PARTY : toutes les 64, avec un nouveau morceau un drop sur deux.
- **DROP BANK** garde huit drops.

## 6. Le kick et la batterie

**Changer de kick** : SEL + PRESETS sur HOME, ou PRESETS sur la page EDIT. Quatre kicks samplés (HARDTEK, TEKNO A, KICKBASS
D#, BOUNCE F#), puis les 909 du synthé. KICKBASS et BOUNCE suivent la tonalité du morceau.

**Le sculpter** : EDIT. SELECT change d'onglet, ALGORITHM de partie. Sur un kick samplé : DRIVE, DISTO, TAIL (sa longueur),
P DROP (sa hauteur). Encore **EDIT** : la caisse claire, les charleys, le clap.

**KICK VAR** (GENERATOR, K4) fait varier le kick toutes les 8, 4 ou 2 mesures. Sur OFF, il reste droit.

- Tes quatre kicks restent en place. D'autres s'ajoutent au bout de la phrase, sur le dernier temps.
- Jamais de pause : couper le kick, c'est toi, avec BREAKDOWN.
- Les variations vont avec le morceau : sur une basse BOUNCE, elles peuvent sortir du temps ; avec une caisse claire
  tribale, elles passent entre ses coups. Plus ENERGY est basse, moins elles saturent.
- Le réglage reste quand tu changes de morceau. LOCK les arrête.

**Écrire ta batterie** : SEQ. Le générateur écrit ses charleys, ses claps et ses caisses claires dans le pattern qui joue.
Change un pas et cette batterie devient la tienne : plus rien n'y touche, jusqu'à **NEW DRUMS** ou **NEW TRACK**.

## 7. Les autres boutons

Un appui ouvre la page, **HOME** en sort. **SELECT** change d'onglet.

![Les pages EDIT, SEQ, ENV, LFO, FX et ARP](docs/img/manuel/menus.png)

| Bouton | Page | |
| --- | --- | --- |
| **EDIT** | SOUNDS | le son du kick ; encore EDIT : la batterie |
| **SEQ** | PATTERN | les pas de la batterie, et GROOVE (le swing) |
| **ENV** | SONG | les morceaux enchaînés, les montées, les drops |
| **LFO** | MIX | les volumes, le DUCK (combien le kick fait reculer la basse et l'acid), le haut-parleur |
| **FX** | EFFECTS | jusqu'à quatre effets à la suite |
| **ARP** | ARP | seize effets sur tout, un par touche blanche |
| **GLO** | SYSTEM | le MIDI, le tempo tapé, l'écran, les lumières, RESET |

## 8. Sept techniques pour dynamiser un set

Pas besoin de tout faire. Prends-en une, joue-la dix minutes, puis ajoute la suivante. Sur les dessins, le trait blanc
est le moment où tout revient.

### Compte en 8

![Une grille de 32 mesures en quatre phrases de 8](docs/img/manuel/t-compter.png)

La musique de teuf respire par phrases de 8 mesures, et TAWA aussi. Regarde le compteur en haut à droite de HOME : une
phrase commence à **1, 9, 17, 25, 33**... Change quelque chose sur le 1, fais ton geste sur la 8.

**Le bon moment pour DROP** : pendant la **7e mesure** d'une phrase. Il tombe pile sur le 1 d'après. Pendant la 8e, c'est
trop tard, il tombe deux mesures plus loin.

*Perdu dans les mesures ? HOME + PLAY repart de 1.*

### Enlève, puis remets

![Charleys, clap et acid remis un par un toutes les 8 mesures, puis DROP](docs/img/manuel/t-remettre.png)

Coupe HATS, CLAP et ACID (touches 7, 8, 5). Il reste le kick et la basse. Remets un élément toutes les 8 mesures, puis
DROP. Chaque retour s'entend parce que tu avais laissé de la place.

*L'erreur classique : tout remettre d'un coup.*

### La montée à deux mains

![ENERGY et FILTER qui montent pendant 8 mesures, puis DROP](docs/img/manuel/t-montee.png)

Mets FILTER (K3) à gauche, puis ramène-le doucement au milieu pendant 8 mesures, pendant qu'ENERGY (K1) monte. DROP pendant
la 7e. FILTER doit être revenu **au milieu** au moment du drop, sinon il tombe à plat.

### La fausse fin

![BREAKDOWN tenue deux mesures, NEW ACID juste avant la reprise](docs/img/manuel/t-fausse-fin.png)

Tiens BREAKDOWN les deux dernières mesures d'une phrase. Pendant la dernière, tape **NEW ACID** : le kick revient avec une
autre ligne d'acid. Lâche **juste avant** le temps, sinon tu perds le premier kick.

*Variante : une voix à la place de NEW ACID.*

### Changer de son dans l'écho

![DUB tenue pendant que le son suivant arrive](docs/img/manuel/t-echo.png)

Sur GENERATOR, tiens DUB pendant la 7e mesure. Pendant la 8e, tape la touche du morceau suivant : il arrive sur le 1, et
l'écho de l'ancien cache la couture. Lâche DUB une demi-mesure après.

*Depuis l'ordinateur, c'est pareil : **Envoyer** à la place de la touche. Choisis un son bien noté.*

### Fais parler l'acid

![SQUELCH à la 4e mesure, ACID +12 puis SLIDE à la 8e](docs/img/manuel/t-acid.png)

Laisse tourner le riff trois mesures, et réponds sur la quatrième : SQUELCH, ou ACID +12 puis SLIDE. Une mesure suffit. Tenue
trop longtemps, la réponse devient le riff et on ne l'entend plus.

### Répète une voix

![R8, R16, R32 tenues sous BREAKDOWN, puis la phrase entière avec le kick](docs/img/manuel/t-voix.png)

Sur VOICE, tape une voix. Main droite sur BREAKDOWN, main gauche R8, puis R16, puis R32, une seule à la fois. Lâche tout
juste avant le temps : le kick revient et la phrase se finit. Tourne K1 TUNE pendant la répétition pour la faire monter.

## 9. TAWA sets : tes sons sur l'ordinateur

<https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/sets.html>, dans **Chrome ou Edge**, le FM-1 branché en USB. La page
garde tes sons avec un nom, les range en playlists et les renvoie au FM-1 d'un clic. Un son ne pèse que 28 octets : gardes-en
autant que tu veux.

### Commencer

1. **Connecter le FM-1**, puis lance un son qui te plaît.
2. **Capturer ce son** (touche `C`) et donne-lui un nom. Le BPM se note tout seul.
3. **+ Nouvelle playlist**, puis **+** sur un son pour l'y ajouter. Change l'ordre avec ↑ ↓ ou en glissant.
4. Choisis un son (`↑` `↓`). **Envoyer** (`Entrée`) le fait arriver à la mesure suivante, **Au drop** (`D`) sur un drop.
5. **Exporter** de temps en temps : tout est gardé dans le navigateur, et ce fichier est ta sauvegarde.

### Le son à suivre

Dès qu'un son joue, **À suivre** en propose un autre, pris dans l'onglet ouvert (Tous les sons, ou la playlist). D'abord un
son compatible pas encore joué ; si aucun ne l'est, celui qui a la meilleure note. Jamais celui qui joue. Clique sur un son
pour choisir toi-même.

**La note sur 100** compte le kick, la tonalité et le tempo, puis l'énergie, l'acid et le groove. À partir de 75, c'est
compatible, et la page dit pourquoi. À côté de la tonalité, un rond plein veut dire « la même », un rond vide « une quinte
d'écart ». **Compatibles** ne garde que ces sons-là.

**⇄ Adapter** (`A`) envoie le son avec la tonalité, le kick et le tempo de ce qui joue. Le son gardé n'est pas modifié.

### Préparer un set

- **Tags et couleurs** (✎ sur un son) : un clic sur un tag filtre la liste.
- **Courbe du set** : les barres montrent l'énergie de chaque son, la ligne le BPM.
- **Playlist intelligente** : elle se remplit selon tes règles (BPM, énergie, tonalité, groove, acid, kick, tag). **Figer**
  en fait une playlist normale.
- **⚙ sur une ligne de playlist** : comment le son arrive (à la mesure, au drop, en fondu sur 2 à 16 mesures), le style de
  son drop, sa durée en mesures.
- **Enchaînement auto** : chaque son part quand le précédent a fait sa durée. Le FM-1 compte les mesures et affiche « NEXT
  IN 3 ». Un son sans durée s'arrête là, c'est toi qui envoies le suivant. NEW TRACK ou STOP le met en pause.
- **Variantes** : **Autre acid**, **Autre basse**, **Autre batterie** essaient une autre prise ; **Garder la variante**
  l'ajoute.
- **États** : Intro, Peak, Break, Comme gardé, ou les tiens (**+ État**), pour changer un son qui joue sans le perdre.
- **Banque de touches** : 15 sons d'une playlist chargés d'un coup sur les touches de GENERATOR.

### Les voix

1. Onglet **Voix**. Dépose un mp3 ou un wav sur un emplacement, ou enregistre-toi au micro.
2. Tire **DÉBUT** et **FIN** sur la forme d'onde. Les huit voix ensemble font **14,6 secondes** au plus (116 Ko) ; ton
   fichier de départ peut être plus gros.
3. Règle, écoute, puis **Envoyer au FM-1**, musique arrêtée.

HAUTEUR, FILTRE, ÉCHO, RECUL SON et VOLUME changent tout de suite sur le FM-1. FONDU, SATUR. et DÉCLIN sont dans la voix :
renvoie-la pour les entendre. **Touche** : une fois, tant que tenue, ou en boucle. **Départ** : tout de suite, au temps, ou à la
mesure.

**Les pas** : 8 mesures de 16 pas, pour chaque son. Clique une case pour y poser la voix choisie, reclique pour la régler : à
chaque tour, un sur deux, un sur quatre, une chance sur deux, et une hauteur, un filtre, un écho ou un volume pour ce pas
seulement. Les pas joués sur le FM-1 s'affichent ici, et la page te demande avant de les garder.

### Pendant le set

- **Scène** : le son en cours, le suivant et deux gros boutons, pour un téléphone posé à côté du FM-1.
- **📺 Écran** : l'écran du FM-1 en grand, avec le son suivant à côté. L'image entière arrive en 3 ou 4 secondes, puis suit ;
  la grande forme d'onde bouge environ une fois par seconde. Le son du FM-1 ne ralentit pas.
- **● REC** : enregistre ce qui sort du FM-1, avec un repère à chaque son envoyé. Chrome demande l'accès au micro : c'est le
  FM-1. WAV (environ 635 Mo par heure) ou Opus (environ 60 Mo). Télécharge les fichiers que tu veux garder. Sur Android,
  écoute le début : Chrome peut prendre le micro du téléphone.
- **Historique** : chaque son envoyé, avec l'heure. **En faire une playlist**, ou **Copier la tracklist**.
- **Sans réseau** : menu ⋮ de Chrome, « Installer la page ». Ouverte une fois avec du réseau, elle marche ensuite sans.

### S'entraîner, partager, régler

- **🎯 Entraînement** : la page propose un son compatible et compte jusqu'à la prochaine phrase. Envoie-le au bon moment,
  elle tient le score.
- **Partager** : un lien et un QR code avec toute la playlist, sans les voix ni ta batterie. **Exporter** les emporte.
- **◉ Aperçu 8 s** : pour réécouter un son sans le FM-1.
- **Paramètres** : prendre ou non le BPM du son, garder coupé ce que tu as coupé, garder ta batterie et ton kick avec chaque
  son, toujours adapter, et le poids de chaque critère de la note.

## 10. Installer, sauvegarder

1. Branche le FM-1 en USB et ouvre <https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/> dans Chrome ou Edge.
2. Choisis TAWA et suis la page.

Tes morceaux et tes voix restent d'une version de TAWA à l'autre. Exporte quand même tes sets avant. Le firmware d'origine de
M-VAVE se remet de la même façon ([docs/FLASHING.md](docs/FLASHING.md)). À tes risques, comme tout firmware maison.

## 11. Si quelque chose cloche

| Ce qui se passe | À regarder |
| --- | --- |
| Il manque l'acid, la basse, les charleys ou le clap | leur touche (5 à 8) est éteinte |
| Le morceau ne bouge plus | **LOCK** (touche 14) est allumée |
| La batterie ne varie plus | tu l'as changée dans SEQ, elle est à toi ; **NEW DRUMS** la rend au générateur |
| Le son est étouffé ou tout maigre | **FILTER** ou **DRUM FLT** n'est pas au milieu |
| Des drops partent seuls | ENV, onglet DROP, K3 **AUTO DROP** sur OFF |
| Le drop tombe à côté de la phrase | appuie pendant la 7e mesure, pas la 8e |
| Le premier kick manque après BREAKDOWN | tu lâches un peu tard : lâche juste avant le temps |
| Une voix ne part pas | l'emplacement est vide, ou elle attend le temps ou la mesure (réglage Départ) |
| La page refuse d'envoyer les voix | arrête la musique : le FM-1 ne peut pas écrire sa mémoire en jouant |
| La page ne voit pas le FM-1 | il faut Chrome ou Edge ; sous Windows, un seul programme à la fois prend son MIDI : désactive son port MIDI dans FL Studio (le son USB continue de marcher) |
| Le son grésille | éteins un effet de FX ; en EXPERT, GLO, onglet MIDI, K3 **METER** affiche la charge |

## 12. Fiche technique

| | |
| --- | --- |
| Son | 44,1 kHz, stéréo |
| Générateur | basse, acid, charleys, clap, caisse claire, depuis une graine ; variations toutes les 8 mesures |
| Basse | SYNTH, REESE, FM BASS |
| Acid | 303, RAVE FOLD, FM LEAD, SUPERSAW |
| Kicks | 4 samplés, et ceux du synthé |
| Morceaux | 15 dans le FM-1, sans limite dans TAWA sets |
| Voix | 8, 14,6 s en tout, une à la fois ; 24 pas sur 8 mesures par morceau |
| Drops | 7 styles de montée, 8 en mémoire |
| Bluetooth | non |

**Le look, « La chair qui danse »** : sang séché, bois pourri, écorce, une relique par page. GLO, onglet SETUP, K1 **BOUNCE** : le
fond respire sur le kick.

**Crédits.** TAWA est construit sur LOAF BREAKER de FLEXOR, lui-même sur CHOPPAH de Laurens Profittlich, sur fm1-base de
Charles Vestal et felucca-bsp, tiré de Felucca de Leo Kuroshita (Hügelton Instruments). La basse, l'acid, le générateur, les
voix, la page SYNTH et le look sont propres à TAWA. Le dessin de la façade vient de fm1-base. Police Rubik Wet Paint (SIL OFL
1.1). Licence MPL-2.0.
