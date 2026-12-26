# CompMix - historique des modifications

## 1.4.0 (26 déc. 2026)
- Nouveau moteur de compression en mode simple : courbe à genou doux (environ 3,2:1), attaque très rapide, retour en trois temps, détection sur l'entrée.
- Peak Reduction règle maintenant un seuil : 0 = 0 dB, 100 = -60 dB.
- Gain : 0 dB au milieu, de -INF à +36 dB.
- Le détecteur ignore l'extrême grave ; Sidechain HPF le relève encore.
- Mode simple sans coloration ; les lampes et le suréchantillonnage 4X ne servent plus qu'en multibande (aucune latence en mode simple).
- En multibande, Peak Reduction de chaque bande décale son seuil de -20 à +20 dB.

## 1.3.1 (25 déc. 2026)
- Une taille de fenêtre changée à la main (menu Plugin Size ou coin tiré à la souris) vaut tant que la session est ouverte, même si la fenêtre est fermée puis rouverte. Elle n'est plus enregistrée : à la réouverture du projet, la fenêtre est à la taille par défaut.

## 1.3.0 (25 déc. 2026)
- La fenêtre s'ouvre tout de suite à la bonne taille : la taille par défaut choisie, jamais une autre avant.
- Une taille changée dans une fenêtre (menu Plugin Size ou coin tiré à la souris) est gardée, à la taille exacte, et enregistrée avec le projet.
- Default Size : une taille par défaut pour ce plugin (This Plugin) ou pour tous les plugins NINE HANDS | DSP (All My Plugins). Le dernier choix gagne : il s'applique à toutes les fenêtres, dans tous les projets.
- Un preset rappelé ou une annulation ne change jamais la taille d'une fenêtre.

## 1.2.1 (25 déc. 2026)
- Barre de presets : les flèches ◀ ▶ restent toujours affichées, même pendant un réglage, et un clic agit aussi à ce moment-là.
- Le menu des presets s'ouvre centré sur la barre.
- L'écran des presets n'est plus jamais vide.
- Taille par défaut de la fenêtre : elle est gardée dans tous les cas (projet rouvert, chaîne ou preset rappelé), et les fenêtres déjà ouvertes la suivent.
- Le nom du preset est visible dès l'ouverture de la fenêtre.
- Menus communs avec une majuscule à chaque mot.

## 1.2.0 (25 déc. 2026)
- Entrée sidechain externe : la cellule peut écouter un autre signal (Settings > External sidechain), avec le filtre et l'accentuation des aigus du détecteur.
- Écran Graph : spectre avant traitement (surface) et après (trait) ; glisser verticalement dans une bande règle son Peak Reduction, la molette aussi, double-clic pour revenir à 0 ; la bande survolée s'éclaire et son décalage s'affiche sous sa réduction.
- En multibande, chaque bande écoute sa propre sortie : Sidechain HPF et HF Emphasis ne servent plus qu'en mode simple (la bande grave n'est plus empêchée de compresser).
- Changement de preset sans état intermédiaire : chaque réglage passe directement à sa valeur.
- Program Change MIDI : charge le preset d'usine correspondant.
- Ctrl / Alt + clic sur un potard : valeur par défaut.
- Ligne d'état : noms des réglages avec une majuscule à chaque mot.
- Après un preset (flèches, menu, fichier, Program Change) : son nom s'affiche sans étoile ni ligne d'état ; un réglage fait apparaître l'étoile.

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

