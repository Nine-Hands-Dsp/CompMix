# CompMix — NINE HANDS | DSP

Compresseur optique VST3 (Windows et macOS) dans l'esprit du LA-2A et de LALA d'Analog Obsession : cellule optique T4 modélisée (attaque d'environ 10 ms, relâchement en deux temps qui dépend de la durée de la compression), étages à lampes, et un mode multibande 4 bandes à graphique : un bouton MULTI dédouble la fenêtre en hauteur.

<p align="center">
  <a href="https://github.com/Nine-Hands-Dsp/CompMix/releases/latest/download/CompMix-VST3-Windows.zip"><img alt="Télécharger pour Windows" src="https://img.shields.io/badge/%E2%AC%87%20T%C3%A9l%C3%A9charger-Windows-0078D6?style=for-the-badge"></a>
  <a href="https://github.com/Nine-Hands-Dsp/CompMix/releases/latest/download/CompMix-VST3-macOS.zip"><img alt="Télécharger pour macOS" src="https://img.shields.io/badge/%E2%AC%87%20T%C3%A9l%C3%A9charger-macOS-111111?style=for-the-badge&logo=apple&logoColor=white"></a>
  <br>
  <a href="https://github.com/Nine-Hands-Dsp/CompMix/releases/latest/download/CompMix-Notice.pdf"><img alt="Télécharger la notice (PDF)" src="https://img.shields.io/badge/%F0%9F%93%96%20Notice-PDF-919496?style=for-the-badge"></a>
  <br>
  <a href="https://github.com/Nine-Hands-Dsp/CompMix/releases/latest"><img alt="Dernière version" src="https://img.shields.io/github/v/release/Nine-Hands-Dsp/CompMix?label=derni%C3%A8re%20version&color=2f8fff"></a>
</p>

## Fonctions

- **Rack LA-2A** : GAIN (gain de sortie de l'étage à lampes, 50 = 0 dB) et PEAK REDUCTION (gain du détecteur), commutateur COMP / LIMIT, VU à aiguille en réduction de gain ou en niveau de sortie (+4 / +10).
- **Cellule T4 modélisée** : détection en contre-réaction comme sur l'original, attaque d'environ 10 ms, relâchement rapide sur la première moitié puis lent (de 1 à environ 10 s) avec effet mémoire, courbe très douce (environ 3:1 en Compress, environ 7:1 en Limit).
- **Lampes 12AX7 / 12BH7 et transformateur** : harmonique 2 discrète à niveau normal, saturation douce quand on pousse le GAIN, suréchantillonnage 4x (bouton 4x OS).
- **Réglages en plus, comme LALA** : HF (sensibilité du détecteur aux aigus, version élargie du réglage R37), SC HPF (passe-haut du détecteur, de Off à 500 Hz), MIX (compression parallèle, sans décalage de phase) et OUTPUT (-12 à +12 dB).
- **Mode multibande** (bouton MULTI) : 4 bandes, une cellule T4 par bande. Coupures déplaçables à la souris sur le graphique, phase minimale (Linkwitz-Riley, sans latence) ou phase linéaire (somme parfaite, 42,7 ms de latence à 48 kHz). Par bande : PEAK RED. (écart par rapport au PEAK REDUCTION général), GAIN, MIX, COMP / LIMIT, SOLO, BYPASS.
- Presets d'usine, sauvegarde et chargement de vos presets (`Documents/Nine Hands DSP/CompMix`).
- MIDI Learn sur tous les réglages (aucun CC par défaut), fenêtre redimensionnable de 60 à 150 %, réglage Glow.

## Installation

Les boutons ci-dessus téléchargent toujours la dernière version.

- **Windows** : décompresser et copier `CompMix.vst3` dans `C:\Program Files\Common Files\VST3`.
- **macOS** : décompresser et copier `CompMix.vst3` dans `~/Library/Audio/Plug-Ins/VST3` (le plugin est signé ad hoc ; au premier lancement, autoriser si besoin dans Réglages Système > Confidentialité et sécurité).

Dans Reaper, le plugin apparaît sous le nom **CompMix (NINE HANDS | DSP)**.

## Compilation

JUCE 8.0.15 (récupéré par CMake) :

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

`tools/render` compile le moteur et l'interface sous Linux : il mesure la courbe statique, les temps d'attaque et de relâchement, la distorsion et la reconstruction multibande, puis exporte des captures.

## Historique

| Version | Changements |
|---|---|
| 1.0.4 | Menu Plugin size : sous-menu « Default size » pour choisir la taille d'ouverture des nouvelles fenêtres (60 / 75 / 100 %, commune à toutes les instances) ; ligne d'état sans scintillement (son opacité oscillait entre 100 et 89 % à chaque image) ; chiffres à chasse fixe, le texte ne bouge plus quand une valeur change. |
| 1.0.3 | Lumière de façade à 45° en haut à gauche sur tous les éléments : ombres portées douces vers le bas à droite et occlusion de contact (potards, VU, boutons, voyants, panneau de bande), creux éclairés côté bas droit (sélecteurs, barre de presets, écran, vitre du VU, fentes des oreilles). |
| 1.0.2 | Nouveau potard de la série rack (aluminium anodisé noir, anneau lumineux, valeur en pastille). |
| 1.0.1 | Cellule optique affinée : moins de distorsion dans le grave sous forte compression (50 Hz : 0,21 % au lieu de 0,74 %), relâchement de la première moitié recalé sur le LA-2A (~60 ms), lampes avec plus de réserve ; changement de mode sans clic ; moteur plus léger. |
| 1.0.0 | Première version : cellule optique T4, lampes, COMP / LIMIT, HF, SC HPF, MIX, OUTPUT, suréchantillonnage 4x, mode multibande 4 bandes (phase minimale ou linéaire), presets, MIDI Learn, anti-gel v2. |
