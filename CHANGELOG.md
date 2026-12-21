# CompMix - historique des modifications

## 1.1.0 (21 déc. 2026)
- Nouvelle façade en images (design « CompMix » 3600 x 1080) : panneau, potards rendus image par image (129 positions, reflet fixe en haut à gauche), jauges ambre, boutons COMP / LIMIT, GR / +4 / +10, 4X et MULTI avec leur état appuyé, voyants POWER et MULTI avec halo dosé par Glow, VU-mètre à aiguille dessinée sur le cadran du design.
- Le nom du preset et la ligne d'état s'affichent dans l'écran de presets du design (police Orbitron) ; la ligne d'état remplace le nom sans fondu croisé puis le nom revient.
- Bouton MULTI : ouvre l'écran Graph sous la façade (la fenêtre double de hauteur) et le referme.
- Écran Graph (design « Graph ») : grand écran avec spectre de sortie, réduction de gain de chaque bande et coupures glissables (double-clic = valeur par défaut) ; petit écran avec la bande choisie, sa plage et sa réduction ; potards PEAK RED. / GAIN / MIX de la bande ; boutons COMP / LIMIT de la bande et LIN / MIN (phase des coupures).
- SOLO et BYPASS d'une bande : clic droit sur la bande (grand ou petit écran). Clic sur le petit écran : bande suivante.
- Images préparées à la taille réelle de l'écran dans un fil de fond (bords nets à toutes les tailles, rien de lourd pendant le dessin) et partagées entre les fenêtres ouvertes.
- Deux cibles de ressources distinctes (design/ et design/graph/), chacune dans son espace de noms, car Panel.png et les boutons COMP / LIMIT existent des deux côtés.
- Un réglage fait apparaître l'étoile « modifié » à côté du nom du preset.

## 1.0.8 (20 déc. 2026)
- Nom de fabricant « Nine Hands DSP » au lieu de « NINE HANDS | DSP » : REAPER range désormais le plugin dans le dossier « Nine Hands DSP » (il coupait l'ancien nom au « | » et affichait « NINE HANDS »). Les projets existants retrouvent le plugin normalement.

## 1.0.7 (18 déc. 2026)
- Fusion de la version GitHub et de la version du NAS.
- Repris de GitHub : menu Plugin size > Default size (taille des nouvelles fenêtres), ligne d'état sans scintillement.
- Repris du NAS : vu-mètres sans scintillement (dernière valeur gardée entre deux paquets audio de REAPER), nom du preset affiché tout de suite au changement de preset, taille de fenêtre gardée pour la session seulement, compilation locale sans git (JUCE local ou archive zip).

## 1.0.6 (6 déc. 2026)
- Changement de preset (flèches, menu, A / B, MIDI) : le nom du preset s'affiche tout de suite, sans ligne d'état d'un réglage ni étoile « modifié » (plus de 2 réglages qui bougent dans la même image = changement de preset).

## 1.0.5 (6 déc. 2026)
- Ligne d'état : plus de clignotement en touchant un réglage. Son fondu repartait vers le bas dès qu'il atteignait 100 %, puis remontait (opacité 100 % / 89 % une image sur deux, nom du preset visible en transparence) ; il reste maintenant immobile une fois arrivé.

## 1.0.4 (30 nov. 2026)
- Taille de la fenetre : a chaque ouverture d'un projet, d'une chaine ou d'un preset, la fenetre s'ouvre a la taille par defaut choisie (clic droit > Plugin size > Default size). Une taille choisie pour une seule fenetre reste valable jusqu'a la fermeture de REAPER.

