# CompMix — extension « Graph » : historique et décisions de design

Cette vue hérite de **toutes** les règles du design CompMix principal (voir `design/docs/HISTORIQUE_DES_CORRECTIFS_FR.md` du dépôt) : découpes de 3 px, bevel plat,
plastique des boutons, états pressés (proposition E), jauges d'une seule couleur `#FFCC61` + halo, potards en images pré-calculées (reflet fixe),
textes à 100 % de taille et centrés sur leur **encre**, graduations proportionnelles. Spécificités de l'extension :

## Fond et écrans
- **Fond** : aplat, sans texture. Parti de `#2A2B30` (moyenne de la texture d'alu), assombri à **`#212226`** en gardant la teinte (≈ 21 % plus sombre ; teinte 228° / 230°, à 2° près à cause des valeurs entières).
- **Grand écran** (graphique) : affichage 3199 × 667 px en (200,5 ; 105), coins intérieurs vifs, bevel interne plat de 20 px, rayon extérieur 19,18 px, découpe de 3 px (rayon 22,18 px), fond noir pur.
- **Petit écran** (infos) : affichage 270 × 122 px en (190,5 ; 875), coins intérieurs **vifs** (le mockup les a rendus carrés), bevel de 10 px, rayon extérieur 9,95 px, découpe de 3 px (rayon 12,95 px). Textes d'exemple : « HIGH MID » (24 px, `#FFCC61`), « 900 Hz - 5.2 kHz » (18 px, blanc), « -0.0 dB » (20 px, `#FFCC61`), centrés sur l'encre.
- **Reflets du verre** : géométrie d'origine de CompMix, ancrée au coin haut-gauche de chaque écran. **Grand écran : uniquement dans le bevel** (l'affichage reste noir pur, 0 pixel différent de zéro). **Petit écran : reflet complet.** Un reflet diffus unique avait été essayé pour le grand écran puis abandonné (le bevel d'origine était préféré).
- **Reflet « haché »** (résolu) : sur le noir, les dégradés très faibles tombaient sur des paliers de 1 niveau/255 (≈ 50 paliers visibles à contraste ×8). Un tramage de ±1 niveau, appliqué seulement là où il y a du reflet, les supprime ; il est reproduit dans l'alpha du calque de verre.

## Potards et boutons
- **3 potards** de 95 px de diamètre (rayon 47,5) : PEAK RED., GAIN, MIX ; centres (1178,76 ; 912,5), (1586,64 ; 912,5), (1994,51 ; 912,5). Jauges de **3 px** (piste `#1c1c1c`, arc `#FFCC61`, halo et gorge à l'échelle), graduations proportionnelles sans épaisseur minimale (≈ 1,5 px), sans numéros. Ombres portées de CompMix, à l'échelle.
- **4 boutons** (SOLO et BYPASS ont été supprimés) : COMP (2679,5) et LIMIT (2830,5) — groupe MODE ; LIN (3132,5) et MIN (3283,5) — groupe PHASE. Allumés par défaut : COMP et LIN. Même plastique, bevel rond de 6 px et découpe de 3 px que CompMix ; texte éteint `#9b9da0`.
- **États pressés** : proposition E (« A + D »), identique à CompMix.
- **Textes** : libellés (24 px) sous leur potard / groupe de boutons ; mesure sur le rendu : 0 à 0,3 px (libellés), 0 à 0,5 px (boutons, précision du pixel).

## Décalage des mockups
Chaque SVG fourni déplace son cadre : le décalage est compensé à chaque fois (ici (6,33 ; 1370,15) px). Les positions viennent du dernier mockup (`Compmix_Graph_Mockup_v005_Adaptation.svg`).

## Points restant ouverts
- Contenu réel des écrans (graphique, textes) : à réaliser par l'intégrateur ; seuls des textes d'exemple sont fournis.
- Bascule de vue par le bouton MULTI de CompMix : à réaliser par l'intégrateur.
- Git LFS : proposition détaillée avec son motif dans `PULL_REQUEST.md`, à la discrétion de l'intégrateur (rien d'activé par défaut).
