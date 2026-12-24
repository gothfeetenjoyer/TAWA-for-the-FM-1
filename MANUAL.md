# TAWA : mode d'emploi

TAWA transforme le M-VAVE FM-1 en machine à teuf générative : un kick qui tape à la noire, une basse qui roule
contre lui, une ligne d'acid 303, des charleys, des claps et des caisses claires. Tout part d'une graine (le *seed*)
et tout bouge tout seul : toutes les 8 mesures quelques notes changent, le filtre de l'acid dérive. Le kick peut varier
aussi, et les drops tombent quand tu veux. Toi, tu tournes quatre potards et tu appuies sur seize touches.

## Démarrer en une minute

1. Allume le FM-1 : l'écran de départ, puis HOME.
2. **PLAY** : ça joue. En haut de l'écran, la ligne d'info dit la tonalité, le groove de la basse, le son de l'acid,
   le pattern et la track ; en dessous, le *roll* montre ce qui joue (kick, charleys, clap, basse, acid), le passé
   en clair, ce qui arrive en sombre.
3. **K1 ENERGY** : de maigre à plein (la basse passe d'offbeat à gallop à des doubles croches qui roulent, les
   charleys et les claps suivent).
4. **K2 ACID** : la 303 d'étouffée à hurlante.
5. **Touche blanche 16, DROP** : une montée dès le temps suivant, puis le drop.
6. **Touche blanche 1, NEW TRACK** : un nouveau morceau à la prochaine barre de mesure.

## HOME : quatre pages

Appuie sur **HOME** pour passer de PERFORM à GENERATOR, à SYNTH puis à VOICE, et revenir.

### PERFORM

| Potard | Ce qu'il fait |
| --- | --- |
| K1 ENERGY | l'énergie : le groove de la basse, les charleys, les claps, la saturation |
| K2 ACID | cutoff, résonance et enveloppe de l'acid ensemble |
| K3 FILTER | un filtre DJ sur la basse et l'acid (à gauche passe-bas, à droite passe-haut) |
| K4 DRUM FLT | le même sur la batterie |

### GENERATOR

| Potard | Ce qu'il fait |
| --- | --- |
| K1 MUTATION | combien ça change toutes les 8 mesures, et jusqu'où dérive le filtre de l'acid |
| K2 BASS | le filtre et le punch de la basse |
| K3 KEY | la tonalité |
| K4 KICK VAR | le kick varie : OFF (toujours droit), une variation toutes les 8, 4 ou 2 mesures |

**KICK VAR** : tes quatre kicks restent en place, et des kicks s'ajoutent au bout de la phrase, sur le dernier temps (les
deux derniers au plus) : un ou deux sur les mesures de passage, un roulement de quatre sur la 16e. Le reste de la mesure
joue exactement comme sans variation, et la basse se tait seulement sous les kicks ajoutés. Jamais de pause : pour couper
le kick, c'est **BREAKDOWN**. Avec une caisse claire tribale, les kicks ajoutés passent entre ses coups ; avec une basse
BOUNCE, le kick peut sortir du temps (3-3-2, tribal). Plus ENERGY est basse, moins ils saturent. Chaque morceau a les
siennes, toujours les mêmes. LOCK les arrête, et un kick que tu as écrit toi-même dans SEQ reste le tien. Sur OFF, le
kick joue exactement comme avant. Le réglage reste quand tu changes de morceau ; SAVE le garde.

**ALGORITHM** sur HOME choisit le groove de la basse : AUTO (selon l'énergie), ROLL, OFFBEAT, GALLOP, BOUNCE. Sur
GENERATOR il choisit le son de la basse (SYNTH, REESE, FM BASS) ; **SEL + ALGORITHM** le son de l'acid (303, RAVE
FOLD, FM LEAD, SUPERSAW).

Les touches blanches de GENERATOR sont **tes morceaux** (1 à 15) : un clic sur une touche vide garde le morceau qui
joue, un clic sur une touche pleine le rejoue (à la barre suivante), tenir 2 s écrase l'ancien, un double clic
l'efface. La touche 16, **BACK**, revient au morceau d'avant (quatre en mémoire). Tout est gardé dans le FM-1 au
prochain STOP.

### SYNTH : sculpter l'acid et la basse

Trois onglets, que tu changes avec **ALGORITHM** : ACID, BASS et MOD. Les réglages s'ajoutent par-dessus les
macros (ENERGY, ACID, BASS) : le milieu ne change rien.

| Onglet | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| ACID | CUTOFF | RESO | ENV MOD | DECAY |
| BASS | CUTOFF | PUNCH | DECAY | DRIVE |
| MOD | RATE | DEPTH | DEST | SHAPE |

**MOD** est un LFO calé sur le tempo. RATE va de 1/16 à 32 mesures ; DEPTH 0 le coupe ; DEST choisit ce qu'il
bouge (ACID CUT, ACID RESO, ACID ENV, BASS CUT) ; SHAPE sa forme (SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM).

**NEW TRACK** tire tous ces réglages au hasard avec le reste. **NEW ACID** et **NEW BASS** changent les notes mais
gardent le son. Un morceau gardé sur GENERATOR, et SAVE, gardent aussi la page SYNTH.

### VOICE : tes voix

Huit voix à toi (des mots, des cris, un bout de texte), jouées par-dessus la musique. Tu les découpes et tu les envoies
depuis la page **TAWA sets**, onglet **Voix** (voir « Tes sets sur l'ordinateur », 27). Rien ne se place tout seul : une
voix part quand tu la joues ou quand tu as posé un pas.

| Sur la page VOICE | |
| --- | --- |
| Touches blanches 1 à 8 | jouent les voix (9 à 16 restent les gestes habituels, BREAKDOWN et DROP compris) |
| K1 TUNE | la hauteur, de -12 à +12 demi-tons (plus haut, c'est aussi plus rapide) |
| K2 FILTER | au milieu rien ; à gauche passe-bas, à droite passe-haut |
| K3 ECHO | combien part dans l'écho |
| K4 LEVEL | son volume |
| R8, R16, R32 (touches noires 1 à 3) | tenues : la voix choisie repart de son début, en rythme, encore et encore ; relâchées, elle finit sa phrase |
| REC allumé | jouer une touche écrit un pas à cet endroit (8 mesures de 16 pas, 24 pas au plus) |
| SEL + REC | efface les pas de la voix choisie |

Les potards règlent la dernière voix jouée. **Sur les autres pages, SEL + touches 1 à 8** jouent les voix. Une seule voix
parle à la fois : la suivante coupe celle d'avant. Pendant qu'elle parle, la basse, l'acid et les charleys reculent un peu
(RECUL SON, sur la page Voix), jamais le kick.

Les pas vont avec le morceau : gardés sur ses touches de GENERATOR et par BACK, partis avec NEW TRACK. Les voix
elles-mêmes restent dans le FM-1 quand tu l'éteins ; **WIPE MEMORY les efface**.

## Les seize touches blanches (pages de jeu)

| Touche | Nom | |
| --- | --- | --- |
| 1 | NEW TRACK | un morceau neuf : acid ou pas, groove de la basse, charleys, caisse claire, clap, potards, tonalité, page SYNTH |
| 2 | NEW ACID | une autre ligne d'acid, le reste gardé |
| 3 | NEW BASS | une autre ligne de basse |
| 4 | NEW DRUMS | d'autres charleys et claps |
| 5 | ACID | on / off (allumée : on) |
| 6 | BASS | on / off |
| 7 | HATS | on / off |
| 8 | CLAP | clap et caisse claire on / off |
| 9 | ACID +12 | tenue : l'acid une octave au-dessus |
| 10 | SQUELCH | tenue : toutes les notes accentuées, le filtre balayé depuis le bas, ça couine |
| 11 | SLIDE | tenue : chaque note glisse dans la suivante, sans perdre de niveau |
| 12 | FILL | tenue : roulement de caisse claire et de charleys ; relâchée, la batterie revient comme avant |
| 13 | KICK VAR | un appui : une variation du kick, une forte, choisie pour le son qui joue, dans la mesure en cours (passé la moitié, la suivante), même si le potard KICK VAR est sur OFF ; tenue : une mesure sur deux |
| 14 | LOCK | allumée : la musique figée (pas de variation) |
| 15 | BREAKDOWN | tenue : kick et basse coupés, l'acid et les charleys restent |
| 16 | DROP | la montée, puis le drop |

**Les touches noires** : R8 R16 R32 font rouler le kick, DUB, deux touches ARP (seize effets sur tout), TRI X4 X2
(le kick en triolets, à chaque double croche, doublé), FLT (un filtre jeté sur la basse et l'acid), KIL (les kicks
coupés tant que tenue).

**L'écho (la touche noire DUB)** prend la basse, l'acid, les charleys et le clap, jamais le kick. Il est aussi fort que la
musique et s'efface sous chaque kick. Tant que tu tiens, la basse et l'acid reculent et leurs répétitions passent devant ;
relâchée, elles s'éteignent en 3 secondes environ.
**DUB tenue** : K1 TIME, K2 FEEDBACK (combien ça dure), K3 TONE, K4 MIX (la force de l'écho). Pour une transition :
tiens-la, fais arriver le son suivant, relâche quand il est là.

## Les drops

La touche **DROP** (touche blanche 16, ou SEL + ENV) :

| Geste | |
| --- | --- |
| un appui | la montée part au temps suivant, le drop tombe sur un groupe de 2 mesures (1,4 à 4,1 s à 175 BPM) |
| touche tenue | la montée continue tant que tu tiens, le drop tombe à la mesure d'après |
| un deuxième appui pendant la montée | le drop tombe à la mesure suivante |

Après le drop, c'est le même son qui revient : l'acid, la basse et la batterie ne changent que si tu le demandes (une
touche NEW, un autre son). Aucun drop ne part tout seul tant qu'AUTO DROP (SONG › DROP, K3) est sur OFF,
son réglage de départ.

La montée se fait avec ce qui joue : le roulement part du rythme de ton kick, l'acid s'ouvre sur son propre riff (coupé,
il reste coupé), le souffle qui monte finit sur la tonalité du son, et l'énergie règle la densité du roulement et la
longueur du silence avant le drop.

Dans **SONG** : onglet **BUILD**, K1 choisit le style de la montée ; **DROP BANK** garde huit drops ; **DROP** K1 la
longueur des montées d'AUTO DROP et des sets (2, 4 ou 8 mesures...), K3 **AUTO DROP** : off, un drop toutes les 32, 64
ou 128 mesures (PARTY : toutes les 64, et un nouveau morceau un drop sur deux).

| Style | |
| --- | --- |
| AUTO | celui qui va avec le son : ACID si l'acid joue, ROLL si l'énergie est haute, FILTER sinon |
| ROLL | la caisse claire roule et se resserre ; si CLAP est coupée, c'est le kick qui roule |
| ACID | l'acid s'ouvre puis monte d'une octave |
| STUTTER | tout bégaie, de plus en plus court |
| FILTER | tout joue, le filtre et le souffle montent |
| SILENCE | une coupure nette avant le drop |
| TAPE | la bande ralentit et s'arrête |

La page SONG commence vide. PLAY sur cette page joue ton morceau si tu en as écrit un ; si la musique joue déjà, PLAY
l'arrête, comme partout.

## La batterie et SEQ

Le générateur écrit ses charleys, claps et caisses claires dans le pattern qui joue. Si tu modifies la batterie dans
SEQ, elle est à toi : les variations, les drops et les potards n'y touchent plus, jusqu'à NEW DRUMS ou NEW TRACK.
Le kick n'est jamais touché : quatre à la noire seulement si le pattern n'en a pas.

**Les kicks** (KICK › PRESET, ou SEL + PRESETS sur HOME) : HARDTEK, TEKNO A, KICKBASS D#, BOUNCE F# (ceux qui ont une
tonalité suivent celle du morceau), puis les 909 du synthé. EDIT sur un kick samplé : DRIVE, DISTO, TAIL (sa
longueur), P DROP (sa hauteur).

## Tes sets sur l'ordinateur

La page **TAWA sets** (<https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/sets.html>, dans Chrome ou Edge, le FM-1
branché en USB) garde tes sons avec un nom, dans des playlists, et les envoie au FM-1 d'un clic. Un son TAWA ne pèse
que 28 octets (la graine et les réglages : la même graine rejoue la même musique), donc la page en garde autant que tu
veux.

1. **Connecter le FM-1**, puis lance un son qui te plaît sur le FM-1.
2. **Capturer ce son** (ou la touche `C`) : donne-lui un nom. Le BPM est noté tout seul, tu peux ajouter une note.
3. **+ Nouvelle playlist** pour un set ; le bouton **+** d'un son l'y ajoute (ou glisse le son sur la playlist).
   Change l'ordre avec ↑ ↓ ou en glissant.
4. Pendant le set : choisis un son (`↑` `↓`), **Envoyer** (`Entrée` ou `Espace`) le fait arriver à la prochaine barre
   de mesure, **Au drop** (`D`) lance une montée et le fait arriver sur le drop. Le son à suivre est proposé tout
   seul (voir 12) ; ceux déjà joués sont cochés. Le nom du son s'affiche en haut de HOME sur le FM-1.
5. **Paramètres** (à gauche, ⚙) : tous les réglages de la page, gardés dans le navigateur.
   **Prendre le BPM du son** (allumé au départ) : le FM-1 prend le BPM enregistré avec le son ; éteint, il garde le sien.
   **Garder mes sons coupés** (allumé au départ) : ce que tu as coupé avec ACID, BASS, HATS ou CLAP reste coupé quand un
   son arrive, et ce qui joue continue de jouer. Tu rallumes toi-même. Éteint, ACID et BASS reviennent comme le son a
   été gardé. Les autres réglages sont expliqués à leur place plus bas (12, 19, 20, 24).
6. **Touches du FM-1** : les 15 touches de GENERATOR. Mets-y un son, ou garde ceux qui n'ont pas de nom. La page dit
   quelle banque de playlist y est (voir 15).
7. Tout est gardé dans le navigateur : **Exporter** de temps en temps (un fichier), **Importer** pour le remettre ou
   le passer à quelqu'un. Sous Exporter, la page dit depuis quand tu n'as pas exporté.
8. **Tags et couleur** : dans la fenêtre d'un son (✎), écris des tags séparés par des virgules (« warm-up, peak,
   tribe ») et choisis une couleur. Les tags s'affichent en boutons au-dessus de la liste : un clic n'y laisse que
   les sons qui ont ce tag.
9. **Historique** : chaque son envoyé est noté, avec l'heure. Un set s'arrête après 30 minutes sans envoi. Pour
   chaque set : **En faire une playlist** (pour le rejouer) et **Copier la tracklist**.
10. **Scène** : un plein écran pour le live, sur un téléphone posé à côté du FM-1. Le son en cours, le suivant, ↑ ↓
    pour changer le suivant, et deux gros boutons, Envoyer et Au drop. L'écran ne s'éteint pas tant que la scène est
    ouverte.
11. **Sans réseau** : dans Chrome, menu ⋮, « Installer la page » (ou « Ajouter à l'écran d'accueil » sur Android).
    Ouverte une fois avec du réseau, la page marche ensuite sans, en free party. Quand il y a du réseau, elle s'ouvre
    toujours dans sa dernière version.
12. **La note sur 100** dit si un son suit bien celui qui joue sur le FM-1. Elle compte le kick, la tonalité, le tempo
    (si le FM-1 prend celui du son), puis l'énergie, l'acid et le groove. Sous « À suivre », la page dit pourquoi :
    « même kick · une quinte d'écart · plus d'énergie ». Le bouton **Compatibles** ne garde que les sons notés 75 et
    plus, les meilleurs en haut ; si aucun n'y arrive, il montre le plus proche : sa note te dit s'il faut l'adapter.
    Dès qu'un son joue, envoyé d'ici ou lancé sur le FM-1, **À suivre** en propose un autre tout seul, pris dans l'onglet
    ouvert (Tous les sons, ou la playlist) : un son compatible, d'abord ceux pas encore joués ; si aucun ne l'est, celui
    qui a la meilleure note. Jamais celui qui joue ni une autre prise de lui. Dans une playlist que tu as rangée, c'est
    le son d'après s'il est compatible. Clique sur un son pour choisir toi-même : il reste jusqu'à ce que tu l'envoies,
    que tu changes d'onglet ou que tu lances un autre son sur le FM-1. Dans **Paramètres**, chaque critère peut être
    ignoré ou compter beaucoup : règle-les à ton oreille. À côté de la tonalité, un rond plein veut dire « la même que ce qui joue », un rond vide « une quinte
    d'écart ».
    **⇄ Adapter** (`A`) envoie le son avec la tonalité, le kick et le tempo de ce qui joue. Ses motifs, sa basse, son acid
    et son énergie restent les siens, et le son gardé n'est pas modifié. Dans **Paramètres** : ce qui est adapté, et
    **Toujours adapter** pour le faire à chaque envoi (tout le set reste alors dans la même tonalité).
13. **Courbe du set** : dans une playlist, les barres montrent l'énergie de chaque son et la ligne le BPM, dans
    l'ordre. Un clic sur une barre choisit le son.
14. **Playlist intelligente** (**+ Playlist intelligente**) : elle se remplit seule selon tes règles (BPM, énergie,
    tonalité, groove, acid, kick, tag). **Règles** pour les changer, **Figer** pour en faire une playlist normale que
    tu peux réordonner.
15. **Banque de touches** : dans une playlist, 15 de ses sons choisis pour les touches de GENERATOR (au départ les 15
    premiers). **Charger sur le FM-1** les y met d'un coup, les touches vides sont vidées. Arrête la musique une fois
    pour qu'elle soit gardée dans le FM-1.
16. **Variantes** : sous « À suivre », **Autre acid**, **Autre basse** et **Autre batterie** gardent la graine du son
    et tirent une autre prise, envoyée à la barre suivante pour l'écouter (comme NEW ACID, NEW BASS et NEW DRUMS sur
    le FM-1). **Garder la variante** l'ajoute comme un nouveau son, juste après l'original.
17. **Réglages d'un son dans un set** (⚙ sur une ligne de playlist) : comment il arrive (à la barre suivante ou au
    drop), le style de son drop (TAPE, ACID…) et la longueur de sa montée, et sa **durée** en mesures. Le drop
    et la montée ne servent qu'à ce son : les réglages de DROP sur le FM-1 ne changent pas.
18. **Enchaînement auto** (en haut d'une playlist) : chaque son part tout seul quand le précédent a fait sa durée.
    C'est le FM-1 qui compte les mesures, donc rien ne se décale même si le téléphone se met en veille. La page affiche
    le compte à rebours (« B : drop dans 3 mesures »), en grand en mode Scène, et le FM-1 aussi, en haut de HOME
    (« NEXT IN 3 » ou « DROP IN 3 »). Envoie le premier son, la suite vient seule. Un son sans durée s'arrête là :
    c'est toi qui envoies le suivant. **Pause** arrête l'enchaînement ; NEW TRACK sur le FM-1, ou la musique arrêtée,
    le met en pause aussi. Pendant ce temps, l'autopilote du FM-1 (AUTO DROP) ne lance pas de drop.
    Il faut la dernière version de TAWA sur le FM-1 ; avec une plus ancienne, la page envoie les sons comme avant.
19. **Enregistrer tes répétitions** (**● REC** en haut) : la page enregistre ce qui sort du FM-1 (son entrée audio
    USB), avec un repère à chaque son envoyé. La première fois, Chrome demande l'accès au micro : c'est le FM-1.
    **Enregistrements** (à gauche) : écouter, télécharger, et **Repères (Audacity)** donne un fichier de repères
    (dans Audacity : Fichier › Importer › Étiquettes). Format au choix dans **Paramètres** : WAV (qualité CD, environ
    635 Mo par heure) ou Opus (environ 60 Mo par heure). Les fichiers restent dans le navigateur : télécharge ceux que tu veux garder.
    Sur Android, Chrome peut prendre le micro du téléphone au lieu du FM-1 : écoute le début avant de compter dessus.
20. **Aperçu sonore** : **◉ Aperçu 8 s** pour un son gardé qui joue, ou à chaque capture si tu l'allumes dans
    **Paramètres**. La page garde 8 secondes du son et sa forme d'onde, à côté du nom : un clic la joue, sans le FM-1.
    **Paramètres** › « Mettre les aperçus dans l'export » les ajoute au fichier d'**Exporter**.
21. **Partager** une playlist : un lien et un QR code qui contiennent toute la playlist. Qui l'ouvre peut l'importer
    ; ses propres sons ne sont pas touchés, et un son qu'il a déjà n'est pas doublé.
22. **États d'un son** (sous « Sur le FM-1 ») : des pastilles pour changer le son qui joue sans changer sa graine.
    **Intro** (énergie 30, acid coupé), **Peak** (énergie 100, acid 80), **Break** (énergie 20, basse coupée), **Comme
    gardé** pour revenir. **+ État** garde ce qui joue (énergie, acid, basse, mutation, la page SYNTH, la profondeur du
    LFO) comme un état de ce son, sous le nom que tu choisis ; ✕ l'oublie. L'énergie change à la barre suivante, le reste
    tout de suite.
23. **En fondu** (⚙ d'une ligne de playlist, Arrivée « En fondu », sur 2, 4, 8 ou 16 mesures) : le FM-1 fait glisser
    l'acid, la basse, la mutation et la page SYNTH vers le son suivant pendant ces mesures, l'énergie monte ou descend à
    chaque barre, et le son suivant (sa graine, ses motifs) arrive sur la dernière. L'écran affiche GLIDE et les mesures
    qui restent. Une touche NEW TRACK l'annule.
24. **Ta batterie et ton kick avec le son** : gardés à chaque capture, sauf si tu l'éteins dans **Paramètres** (la
    fenêtre de capture dit ce qui part avec le son). La batterie n'est gardée que si tu l'as faite ou changée dans SEQ ; celle du
    générateur se refait toute seule. Le kick garde ses réglages EDIT (les couches, DRIVE, DISTO, TAIL, P DROP, TUNE…),
    pas ceux du KICK LAB, et ton volume de kick ne bouge pas. À l'envoi, la batterie et le kick arrivent à la même barre
    que le son, et les variations du générateur n'y touchent pas. Un son gardé sans eux joue la batterie du générateur
    et laisse le kick comme il est. Les liens de partage ne les emportent pas ; l'export, si.
25. **🎯 Entraînement** (en haut) : le FM-1 doit jouer. La page te propose au hasard un son compatible (noté 75 et
    plus) avec ce qui joue et pas encore joué (aucun : le plus proche), et compte les mesures jusqu'à la prochaine phrase (toutes les 8 mesures depuis PLAY). Tu
    l'envoies quand tu veux ; la page dit s'il est tombé sur la phrase et tient le score (sons passés, sur la phrase,
    même tonalité), puis en propose un autre. L'enregistrement (● REC) se lance avec, pour réécouter tes enchaînements.
26. **📺 Écran** (en haut) : l'écran du FM-1 en direct, en grand, avec à côté le son en cours (ses états), le
    suivant, Envoyer, Au drop, les variantes et les sons d'après de la liste (un clic en choisit un). Échap ou ✕ Quitter
    pour revenir. La page prend l'image à son rythme, ligne par ligne, seulement quand le FM-1 a de la place pour
    l'envoyer : le son et le FM-1 ne ralentissent pas. L'image entière arrive en 3 ou 4 secondes ; ensuite un texte ou
    une valeur qui change arrive presque tout de suite, mais la grande forme d'onde ne se met à jour qu'environ une fois
    par seconde (le câble MIDI ne peut pas faire plus sans gêner le reste). Si tu
    synchronises FL Studio sur l'horloge MIDI du FM-1, ferme l'écran pendant que tu enregistres.

27. **Voix** (à gauche) : tes huit voix pour la page VOICE du FM-1. **Dépose un son** (mp3, wav…) sur un emplacement ou
    enregistre-toi au micro, tire **DÉBUT** et **FIN** sur la forme d'onde, règle, puis **Envoyer au FM-1**. Il faut
    arrêter la musique pour l'envoi ; le bouton montre où il en est. Les huit ensemble : **14,6 secondes**, 116 Ko
    au plus ; ton fichier de départ, lui, peut être plus gros.
    HAUTEUR, FILTRE, ÉCHO, RECUL SON et VOLUME changent tout de suite sur le FM-1, même en jouant ; FONDU, SATUR. et
    DÉCLIN sont dans la voix : renvoie-la pour les entendre. **Touche** : une fois, tant que tenue, ou en boucle.
    **Départ** : tout de suite, au temps, ou à la mesure.
    **Pas** : 8 mesures de 16 pas, pour chaque son. Clique une case pour y poser la voix choisie, reclique dessus pour la
    régler : à chaque tour, un sur deux, un sur quatre ou une chance sur deux, et une hauteur, un filtre, un écho ou un
    volume pour ce pas seulement. Ils partent avec le son à chaque envoi. Des pas joués sur le FM-1 (REC) s'affichent
    ici, et la page te demande avant de les garder. **Exporter** emporte les voix et les pas ; les liens de partage, non.

Sous Windows, un seul programme à la fois peut utiliser le MIDI du FM-1 : si FL Studio l'a pris, désactive le port
MIDI du FM-1 dans FL Studio (le son USB, lui, continue de marcher).

## Le look : « La chair qui danse »

Rouge sang séché, bois pourri, écorce, une relique par page (les lèvres, le bouddha, les mains, le OM, l'étoile, la
rose, les vagues). **SYSTEM › SETUP, K1 BOUNCE** : le fond respire sur le kick (off par défaut).

## Installer

Ouvre la page d'installation dans Chrome ou Edge, le FM-1 branché en USB :
<https://gothfeetenjoyer.github.io/TAWA-for-the-FM-1/>. Le firmware d'origine de M-VAVE se remet de la même façon
([docs/FLASHING.md](docs/FLASHING.md)). À tes risques, comme tout firmware maison.

## Crédits

TAWA est construit sur LOAF BREAKER de FLEXOR, lui-même sur CHOPPAH de Laurens Profittlich, sur fm1-base de Charles
Vestal et felucca-bsp, tiré de Felucca de Leo Kuroshita (Hügelton Instruments). La basse, l'acid, le générateur, la
page SYNTH et le look sont propres à TAWA. Police Rubik Wet Paint (SIL OFL 1.1). Licence MPL-2.0.
