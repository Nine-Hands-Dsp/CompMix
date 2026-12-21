# CompMix — historique des correctifs et décisions de design

Document partagé avec PreMix (dépôt `Nine-Hands-Dsp/PreMix`) pour garder les deux VST **cohérents**. Le rendu de CompMix est dérivé de celui de PreMix ;
les correctifs communs ont été appliqués aux deux (voir §4). Les deux historiques sont alignés.

## 1. Erreurs de mockup corrigées (décisions)
| Sujet | Décision | PreMix |
|---|---|---|
| Décalage des SVG fournis (cadre déplacé : (0 ; 243,7) puis (6,33 ; 1370,15)) | Compensé à chaque fichier | idem |
| `VINTAGE` / `BUS` à 91 % d'échelle | 100 %, centrés sur leur bouton | fait |
| `GR` à 91 % dans le mockup CompMix | 100 %, centré (confirmé) | — |
| **Règle : tous les textes à 100 % de taille** (aucune échelle horizontale). `GAIN` à 90 % ; `MULTI` sous la LED à 95 % avec une police de 25,22 px | `GAIN` à 100 % ; `MULTI` à 100 % en 24 px (comme les autres petits libellés) | fait : `INPUT` (90 %) passé à 100 % |
| Texte `MIX` pas au même endroit que PreMix | Aligné sur PreMix : (2501,55 ; 508,32) | fait (strictement identique) |
| Potards `MIX` et `OUTPUT` trop à droite | Décalés de −50 px (x = 2525), textes inclus | fait : `MIX` / `HIGH` à x = 2525 |

## 2. Correctifs de rendu communs aux deux VST
- **Découpes du boîtier : 3 px visibles** (écran preset, LED, boutons), noires, avec highlights (bas/droite plus marqués). Éléments encastrés sans ombre portée.
- **Ombres des potards** : −20 % de taille, fondu progressif après la moitié ; trois couches (contact, portée, pénombre).
- **Graduations des potards** : début à 15 % du rayon au-delà du potard ; distance texte↔trait mesurée sur l'encre (≈ 13 px, constante) ; numéros en Orbitron Regular ; traits plus courts et plus fins de 10 % ; petits potards = mêmes angles et proportions, sans numéros.
- **Boutons** : plastique `#18181e`, bevel rond de 6 px, face plate, découpe de 3 px ; texte éteint `#9b9da0`, allumé blanc avec très léger glow.
- **Potards** : pack à 4 calques (couronne, centre, indicateur tournent ; reflet fixe) → planches de 129 images (image 64 = 0° = 50 %).
- **LED** : image fournie ; gauche (POWER) allumée avec halo diffus tiré de sa couleur ; droite éteinte (−2,3 stops en lumière linéaire, facteur 0,2 ; teinte et détails conservés).
- **Jauges** : piste `#1c1c1c` en creux (12 px grands potards, 6 px petits), arc à bouts ronds à 50 % par défaut, **une seule couleur** (pas de cœur plus clair) + halo léger de la même couleur ; liserés de la gorge conservés (gorge de profondeur voulue par le design).
- **VU-mètre** : bevel plat de 20 px ; graduation courbée sur l'arc (échelle uniforme + rotation rigide, aucune déformation) ; numéros +30 % ; aiguille de la largeur des traits majeurs −10 %, pivot au centre du cercle, pointe au sommet des traits majeurs, rognée à la zone d'affichage, derrière la forme noire du logo ; plastique transparent (roughness 0,2) ; rouge `#E52323` après le zéro (bande, traits, +1 / +2 / +3).
- **Boutons : état pressé** (proposition **E « A + D »** retenue, tant que le clic est maintenu avant le relâchement) : bevel aplati (×0,55), plastique plus sombre (×0,80, reflets ×0,25, face ×0,93), ombre de la paroi de la découpe sur le haut et la gauche du bouton, texte descendu de 1 px et à mi-chemin du gris vers le blanc avec un début de halo (45 % si le bouton est éteint, 30 % s'il est allumé). Livré en deux sprites par bouton : `PressOff` / `PressOn`. Animation suggérée : fondu de 90 ms à l'appui, 170 ms au relâchement.
- **Ombre de l'aiguille** (historique des itérations : décalée floue → parallèle avec vide = largeur → partant du pivot avec un angle → **version finale, identique sur les deux VST** : parallèle à l'aiguille, décalée partout du décalage maximal de la pointe, noire à 40 %, flou 0,9 px).
- **Artefact dans les coins du VU** (diagonale en haut à droite, bas à gauche, bas à droite) : l'occlusion du bevel sur l'écran est calculée par arête. Corrigé sur les deux VST.
- **Centrage des textes** : tous les textes du boîtier et des boutons sont centrés sur leur **encre** (pas sur la boîte du texte) sur l'élément auquel ils se rapportent (potard, LED, groupe de boutons ; boutons : centre de la face en x et y). Écarts mesurés sur l'image finale : 0 à 1 px (précision du pixel). Le logo « NINE HANDS | DSP » est centré sur la forme noire (0,01 px).
- **Texte 100 %** : polices 24 px (petits libellés), 48 px (grands libellés), 20 px (boutons), 18 px (VU).

## 3. Spécificités CompMix
- Textes du boîtier et logo CompMix (+ sous-titre « OPTICAL LEVELING AMPLIFIER »).
- 7 boutons (COMP, LIMIT, GR, +4, +10, MULTI, 4X), allumés par défaut : **COMP, GR, 4X** ; découpes des emplacements supprimés retirées. Groupes exclusifs : MODE (COMP / LIMIT), METER (GR / +4 / +10).
- **Graduation des grands potards** (GAIN, PEAK REDUCTION) : 11 positions tous les 27° de −135° à +135°, numéros 0 / 20 / 40 / 60 / 80 / 100, mineurs entre les majeurs ; style (distances, longueurs, épaisseurs, police) inchangé.
- LED champagne (gauche allumée avec halo `#ffdd8c`, droite éteinte).
- **Jauge : couleur unique `#FFCC61`** (arc et halo).
- **VU** : fond champagne clair `#C9B078` → `#F7E6B0` avec halo central bas ; **haut plus sombre et uniforme** `#786340` (reflets du verre atténués sur l'écran, pleine intensité sur le bevel interne, avec masque) ; graduation, numéros, « VU », « GAIN REDUCTION » (décalé de −5 px) et **aiguille en noir `#131316`** ; zone après le 0, ses traits et +1 / +2 / +3 en rouge `#E52323` ; logo « NINE HANDS | DSP » en blanc sur la forme noire.

## 4. Statut d'alignement avec PreMix (tout appliqué)
| Élément | CompMix | PreMix |
|---|---|---|
| Potards de droite à x = 2525 (potards, jauges, graduations, ombres, textes) | fait | fait |
| Jauge d'une seule couleur + halo de même teinte | fait (`#FFCC61`) | fait (`#004DFE`) |
| Correctif des coins du VU | fait | fait |
| Centrage de l'encre des textes (boîtier + boutons) | fait | fait |
| Tous les textes à 100 % | fait | fait (`INPUT`, `VINTAGE`, `BUS`) |
| Ombre de l'aiguille parallèle, décalage max, noire 40 %, flou 0,9 px | fait | fait |
| Rouge du VU `#E52323` (+1 / +2 / +3 inclus) | fait | fait |

## 5. Différences volontairement conservées entre PreMix et CompMix
| | PreMix | CompMix |
|---|---|---|
| Graduation des grands potards | −24 … +24, 13 positions / 22,5° | 0 … 100, 11 positions / 27° |
| Couleur des jauges / halo | `#004DFE` | `#FFCC61` |
| LED | bleues | champagne |
| Fond du VU | bleu sombre, halo bleu en bas | champagne clair, haut plus sombre uniforme |
| Graduation, numéros, textes du VU | blancs | noirs `#131316` |
| Aiguille | blanche | noire `#131316` |
| Reflets du verre | pleine intensité partout | atténués sur l'écran, pleine intensité sur le bevel |
| Boutons | 11 | 7 |

## 6. Décisions confirmées
- Tous les textes à 100 % de taille ; `GR` à 100 %.
- Le « 0 » barré d'Orbitron est conservé.
- Le halo et les liserés de la gorge des jauges sont conservés.
- Ombre de l'aiguille identique sur les deux VST ; graduations des potards de PreMix inchangées.

## 7. Points restant ouverts
- Le texte du preset sera réalisé par l'intégrateur (non dessiné dans le design).
- Structure d'intégration dans le dépôt à ajuster par la personne qui le gère. Git LFS : proposition détaillée avec son motif dans `PULL_REQUEST.md`, à la discrétion de l'intégrateur (rien d'activé par défaut).
