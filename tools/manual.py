# COMPMIX (NINE HANDS | DSP) - notice PDF en français, illustrée avec le rendu réel du plugin (tools/render).
# Usage : python3 tools/manual.py <dossier des captures (sortie de tools/render)> <fichier PDF de sortie>
import os, sys, re, subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import (BaseDocTemplate, PageTemplate, NextPageTemplate, Frame, Paragraph, Spacer, Image as RLImage,
                                Table, TableStyle, PageBreak, KeepTogether)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHOTS = sys.argv[1]
OUT = sys.argv[2]
VERSION = re.search(r"project\(CompMix VERSION ([0-9.]+)\)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)
TMP = os.path.join(os.path.dirname(os.path.abspath(OUT)), "notice_tmp")
os.makedirs(TMP, exist_ok=True)

FONTS = os.path.join(ROOT, "fonts"); FONTS2 = os.path.join(ROOT, "tools", "fonts_notice")
for n, f, d in (("Pop", "Poppins-Regular", FONTS), ("PopL", "Poppins-Light", FONTS2), ("PopM", "Poppins-Medium", FONTS), ("PopB", "Poppins-Bold", FONTS),
                ("Title", "BarlowCondensed-ExtraBold", FONTS2)):
    pdfmetrics.registerFont(TTFont(n, os.path.join(d, f + ".ttf")))

ACC = colors.HexColor("#2F8FFF"); ACC_L = colors.HexColor("#8FC3FF")        # bleu d'accent de CompMix (Graphite)
DARK = colors.HexColor("#1A1C22"); GREY = colors.HexColor("#646B76"); LIGHT = colors.HexColor("#EAF2FB")
LOGO_PNG = os.path.join(TMP, "nine_hands_logo_blanc.png")
subprocess.run(["rsvg-convert", "-w", "1200", os.path.join(ROOT, "logo", "NineHandsLogoWhite.svg"), "-o", LOGO_PNG], check=True)

def shot(name): return Image.open(os.path.join(SHOTS, name)).convert("RGB")
src = shot("compmix_simple.png")
multi = shot("compmix_multi.png")
k = src.width / 1600.0                                  # repère de l'interface : 1600 unités de large

def annotate(im, marks, name):
    a = im.copy(); dr = ImageDraw.Draw(a)
    fnt = ImageFont.truetype(os.path.join(FONTS, "Poppins-Bold.ttf"), 24)
    for n, x, y in marks:
        cx, cy, r = x * k, y * k, 19
        dr.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(255, 255, 255), outline=(47, 143, 255), width=4)
        dr.text((cx, cy + 1), str(n), font=fnt, fill=(12, 60, 120), anchor="mm")
    p = os.path.join(TMP, name); a.save(p); return p

ann1 = annotate(src, [(1, 560, 50), (2, 160, 170), (3, 420, 215), (4, 640, 175), (5, 1180, 215), (6, 112, 462), (7, 430, 360),
                      (8, 600, 360), (9, 690, 360), (10, 910, 360), (11, 1000, 360), (12, 1170, 360), (13, 1488, 462)], "annotated.png")
ann2 = annotate(multi, [(14, 330, 600), (15, 545, 830), (16, 230, 965), (17, 645, 950), (18, 870, 993), (19, 1185, 948), (20, 1318, 993)], "annotated_multi.png")

def crop_u(im, box): return im.crop(tuple(int(v * k) for v in box))
bars = os.path.join(TMP, "bars.png")
a = crop_u(src, (590, 24, 1010, 76)); b = crop_u(shot("compmix_status.png"), (590, 24, 1010, 76))
st_img = Image.new("RGB", (a.width, a.height * 2 + 12), (255, 255, 255)); st_img.paste(a, (0, 0)); st_img.paste(b, (0, a.height + 12)); st_img.save(bars)
vu = os.path.join(TMP, "vu.png"); crop_u(src, (596, 126, 1004, 364)).save(vu)
solo = os.path.join(TMP, "solo.png"); crop_u(shot("compmix_solo.png"), (50, 520, 1550, 1050)).save(solo)

# ---------- couverture : fenêtre détourée (coins arrondis) sur fond noir, reflet au sol, halo bleu très doux ----------
cutw, cuth = src.size
rmask = Image.new("L", src.size, 0); ImageDraw.Draw(rmask).rounded_rectangle((0, 0, cutw - 1, cuth - 1), radius=int(10 * k), fill=255)
cut = Image.new("RGBA", src.size, (0, 0, 0, 0)); cut.paste(src, (0, 0), rmask)
cw, ch = cut.size
pad = int(cw * 0.10)
canvas = Image.new("RGBA", (cw + 2 * pad, int(ch * 1.30) + pad), (0, 0, 0, 255))
yy, xx = np.mgrid[0:canvas.height, 0:canvas.width].astype(np.float64)
gcx, gcy = canvas.width / 2, pad + ch * 0.45
glow = np.exp(-(((xx - gcx) / (cw * 0.52)) ** 2 + ((yy - gcy) / (ch * 0.7)) ** 2)) * 34
edge = np.clip(np.minimum.reduce([xx, canvas.width - 1 - xx, yy, canvas.height - 1 - yy]) / (pad * 0.9), 0, 1)
glow *= edge ** 2
halo = np.dstack([glow * 0.18, glow * 0.56, glow * 1.0, np.full_like(glow, 255)]).astype(np.uint8)
canvas = Image.alpha_composite(canvas, Image.fromarray(halo, "RGBA"))
refl = cut.transpose(Image.FLIP_TOP_BOTTOM)
ra = np.array(refl).astype(np.float64)
fade = np.clip(1 - np.arange(refl.height) / (refl.height * 0.30), 0, 1) ** 1.6 * 0.22
ra[..., 3] *= fade[:, None]
canvas.alpha_composite(Image.fromarray(ra.astype(np.uint8), "RGBA"), (pad, pad + ch + 6))
canvas.alpha_composite(cut, (pad, pad))
canvas = canvas.crop((0, 0, canvas.width, pad + int(ch * 1.28)))
cover = os.path.join(TMP, "cover_cutout.png"); canvas.convert("RGB").save(cover)
COVER_PAD, COVER_CW, COVER_CH = pad, cw, ch

def img(path, width):
    im = Image.open(path); h = width * im.height / im.width
    return RLImage(path, width=width, height=h)

# ---------- styles ----------
st = {
    "h1": ParagraphStyle("h1", fontName="PopB", fontSize=20, leading=24, textColor=ACC, spaceAfter=8, spaceBefore=4, keepWithNext=1),
    "h2": ParagraphStyle("h2", fontName="PopM", fontSize=13, leading=17, textColor=DARK, spaceAfter=4, spaceBefore=10, keepWithNext=1),
    "p": ParagraphStyle("p", fontName="Pop", fontSize=9.6, leading=14, textColor=DARK, spaceAfter=5),
    "small": ParagraphStyle("small", fontName="Pop", fontSize=8.2, leading=11.5, textColor=GREY, spaceAfter=6),
    "cell": ParagraphStyle("cell", fontName="Pop", fontSize=8.4, leading=11, textColor=DARK),
    "cellb": ParagraphStyle("cellb", fontName="PopM", fontSize=8.4, leading=11, textColor=DARK),
}
def P(t, s="p"): return Paragraph(t, st[s])
def bullets(items): return [P("&bull;&nbsp;&nbsp;" + i) for i in items]
def table(rows, widths, header=True):
    data = [[P(c, "cellb" if (header and r == 0) else "cell") for c in row] for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    style = [("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (-1, -1), 0.3, colors.HexColor("#D5DDE5")),
             ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 3)]
    if header: style += [("BACKGROUND", (0, 0), (-1, 0), LIGHT), ("LINEBELOW", (0, 0), (-1, 0), 0.8, ACC)]
    t.setStyle(TableStyle(style)); return t

W = A4[0] - 36 * mm
f = [NextPageTemplate("p"), Spacer(1, 1), PageBreak()]

# ---------- 1. Présentation ----------
f.append(P("1. Présentation", "h1"))
f += [P("<b>CompMix</b> est un compresseur optique dans l'esprit du <b>Teletronix LA-2A</b>, le « leveling amplifier » à lampes des années 1960 devenu une référence sur les voix et la basse, et de son émulation gratuite <b>LALA</b> d'Analog Obsession, dont il reprend les réglages en plus (HF, filtre du détecteur, MIX)."),
      P("Le son du LA-2A vient de sa <b>cellule optique T4</b> : le signal allume un panneau lumineux, et une photorésistance placée en face atténue le son selon la lumière qu'elle reçoit. Cette cellule réagit lentement et de façon très musicale : attaque d'environ 10 ms, relâchement rapide sur la première moitié puis lent, et d'autant plus lent que la compression a duré longtemps. CompMix modélise ce comportement, la détection en contre-réaction de l'original, et ses étages à lampes et son transformateur."),
      P("En plus du rack, un bouton <b>MULTI</b> dédouble la fenêtre en hauteur et ouvre un écran multibande dans l'esprit de FabFilter : quatre bandes, chacune avec sa propre cellule T4.")]

# ---------- 2. Installation ----------
f.append(P("2. Installation", "h1"))
f.append(P("Windows", "h2"))
f.append(P("Téléchargez <b>CompMix-VST3-Windows.zip</b>, décompressez-le et copiez le dossier <b>CompMix.vst3</b> dans <b>C:\\Program Files\\Common Files\\VST3</b>."))
f.append(P("macOS", "h2"))
f.append(P("Téléchargez <b>CompMix-VST3-macOS.zip</b>, décompressez-le et copiez <b>CompMix.vst3</b> dans <b>~/Library/Audio/Plug-Ins/VST3</b> (binaire universel Apple Silicon et Intel). Le plugin est signé ad hoc : au premier lancement, autorisez-le si besoin dans Réglages Système &gt; Confidentialité et sécurité."))
f.append(P("Dans Reaper", "h2"))
f.append(P("Options &gt; Preferences &gt; Plug-ins &gt; VST : <b>Re-scan</b>. CompMix apparaît sous le nom <b>CompMix (NINE HANDS | DSP)</b>. Il accepte une piste mono ou stéréo (les deux canaux sont liés, comme sur un LA-2A en stéréo)."))
f.append(PageBreak())

# ---------- 3. Vue d'ensemble ----------
f.append(P("3. Le rack", "h1"))
f.append(img(ann1, W)); f.append(Spacer(1, 3 * mm))
f.append(table([["N°", "Élément", "Rôle"],
      ["1", "Barre de presets", "Flèches : preset précédent / suivant ; clic sur le nom : liste des presets. Devient la ligne d'état pendant un réglage."],
      ["2", "POWER", "Voyant et interrupteur : un clic contourne CompMix en fondu (le son reste aligné, même avec de la latence)."],
      ["3", "GAIN", "Gain de sortie de l'étage à lampes : 50 = 0 dB, de −30 à +30 dB. Ne change pas la quantité de compression. Le pousser fait travailler les lampes."],
      ["4", "VU", "Aiguille à ballistique VU : réduction de gain, ou niveau de sortie (METER)."],
      ["5", "PEAK REDUCTION", "Quantité de compression : gain du détecteur qui allume la cellule optique. 0 = aucune compression."],
      ["6", "4x OS", "Suréchantillonnage 4x des étages à lampes (allumé par défaut) : saturation sans repliement. Ajoute une latence de quelques échantillons, compensée par le DAW."],
      ["7", "SC HPF", "Passe-haut du détecteur, de Off à 500 Hz : le grave (grosse caisse, basse) ne fait plus pomper le compresseur. Ne filtre pas le son."],
      ["8", "HF", "Sensibilité du détecteur aux aigus (jusqu'à +12 dB au-dessus de 2,5 kHz), version élargie du réglage R37 du LA-2A : 0 = détection neutre ; plus haut, les sifflantes et les aigus durs compressent davantage."],
      ["9", "MODE", "COMP : environ 3:1, genou très large. LIMIT : détecteur plus sensible, courbe plus raide (environ 7:1)."],
      ["10", "METER", "GR : réduction de gain (0 au repos, l'aiguille part vers la gauche). +4 et +10 : niveau de sortie, 0 VU = −18 dBFS (+4) ou −12 dBFS (+10)."],
      ["11", "MIX", "Compression parallèle : mélange du son direct et du son compressé, sans décalage de phase."],
      ["12", "OUTPUT", "Volume final, de −12 à +12 dB, après le MIX."],
      ["13", "MULTI", "Ouvre l'écran multibande sous le rack (section 5). Le voyant MULTI s'allume."]],
      [9 * mm, 30 * mm, W - 39 * mm]))

# ---------- 4. La cellule ----------
f.append(P("4. Comportement de la cellule optique", "h1"))
f += bullets(["<b>Attaque</b> : environ 10 ms, jamais instantanée ; les pics très courts passent en partie, comme sur l'original.",
              "<b>Relâchement en deux temps</b> : la première moitié de la réduction de gain revient en 60 à 150 ms, le reste en 1 à 10 s.",
              "<b>Mémoire</b> : après une longue compression, la cellule reste plus longtemps « éclairée » et relâche plus lentement. Mesuré : retour à 90 % en 3,4 s après une phrase d'une demi-seconde, en 9,4 s après 8 s de compression forte.",
              "<b>Contre-réaction</b> : le détecteur écoute le signal déjà atténué, d'où la courbe très douce et le côté « nivellement » du LA-2A.",
              "<b>Grave propre</b> : la partie rapide de la cellule filtre l'ondulation du signal redressé ; une basse à 50 Hz compressée de 13 dB reste sous 0,25 % de distorsion.",
              "<b>Lampes</b> : à GAIN 50 et −18 dBFS, l'harmonique 2 est à −55 dB (quasi transparent) ; en poussant le GAIN, la saturation monte doucement, avec l'harmonique 2 en premier."])
f.append(Spacer(1, 2 * mm))
f.append(table([["Entrée (1 kHz)", "−30 dBFS", "−20 dBFS", "−15 dBFS", "−10 dBFS", "−5 dBFS", "0 dBFS"],
                ["COMP, PEAK REDUCTION 50", "0,1 dB", "1,5 dB", "3,3 dB", "5,8 dB", "8,7 dB", "11,9 dB"],
                ["LIMIT, PEAK REDUCTION 50", "0 dB", "2,7 dB", "6,1 dB", "10,1 dB", "14,2 dB", "18,5 dB"]],
               [44 * mm] + [(W - 44 * mm) / 6] * 6))
f.append(P("Réduction de gain mesurée en régime établi, détecteur neutre (HF 0, SC HPF Off).", "small"))

# ---------- 5. Multibande ----------
f.append(P("5. Mode multibande", "h1"))
f.append(img(ann2, W)); f.append(Spacer(1, 3 * mm))
f.append(table([["N°", "Élément", "Rôle"],
      ["14", "Bandes", "LOW, LOW MID, HIGH MID, HIGH. La réduction de gain de chaque bande descend du haut de l'écran, avec sa valeur en dB ; le spectre de la sortie est affiché derrière. Un clic sur une bande la sélectionne."],
      ["15", "Coupures", "Trois poignées à faire glisser (ou la ligne verticale entière) ; double-clic : valeur par défaut (140 Hz, 900 Hz, 5,2 kHz) ; clic droit : MIDI Learn."],
      ["16", "Bande sélectionnée", "Nom, plage de fréquences, réduction de gain actuelle."],
      ["17", "PEAK RED. / GAIN / MIX", "PEAK RED. : écart de sensibilité de la bande par rapport au PEAK REDUCTION du rack (−20 à +20 dB). GAIN : gain de la bande (±12 dB). MIX : compression parallèle de la bande."],
      ["18", "MODE", "COMP ou LIMIT pour cette bande. Le LIMIT du rack s'applique à toutes les bandes."],
      ["19", "SOLO / BYPASS", "SOLO : n'écouter que les bandes en solo. BYPASS : la bande passe sans compression ni gain."],
      ["20", "PHASE", "MIN : séparation Linkwitz-Riley 24 dB/oct, sans latence. LIN : phase linéaire, la somme des bandes redonne exactement le signal ; latence de 42,7 ms à 48 kHz, compensée par le DAW."]],
      [9 * mm, 36 * mm, W - 45 * mm]))
f.append(P("En multibande, les réglages du rack restent actifs : PEAK REDUCTION règle toutes les bandes à la fois (les PEAK RED. des bandes sont des écarts), GAIN, MIX, OUTPUT, HF et SC HPF s'appliquent à l'ensemble. On peut donc passer de MULTI à simple sans tout refaire. Sans compression, la somme des bandes reste plate à 0,05 dB près (phase minimale comme linéaire)."))
f.append(KeepTogether([img(solo, W), P("LOW MID en solo : les autres bandes sont coupées (MUTED).", "small")]))

# ---------- 6. MIDI ----------
f.append(P("6. MIDI et automation", "h1"))
f += bullets(["Tous les réglages sont automatisables dans le DAW (Gain, Peak Reduction, Limit, HF Emphasis, Sidechain HPF, Mix, Output, Multiband, Crossover 1 à 3, et pour chaque bande Peak Reduction, Gain, Mix, Limit, Solo, Bypass).",
              "<b>MIDI Learn</b> : clic droit sur un potard (ou une poignée de coupure) &gt; <b>MIDI Learn</b>, puis bougez la pédale d'expression ou le bouton MIDI. Le menu principal &gt; <b>MIDI</b> propose aussi les réglages du rack, POWER et MULTI compris. La ligne d'état affiche MIDI LEARN puis le CC appris.",
              "Aucun CC n'est assigné par défaut. <b>Clear MIDI</b> retire une assignation, <b>Clear all MIDI assignments</b> les retire toutes. Les assignations sont sauvegardées avec le projet.",
              "La course réelle de la pédale d'expression est apprise : une pédale qui n'envoie que 2 à 116 atteint quand même 0 et 100 %. Les réglages audio sont lissés (pas de saccades)."])

# ---------- 7. Fenêtre ----------
f.append(P("7. Fenêtre et ligne d'état", "h1"))
wt = Table([[[P("La fenêtre s'ouvre à la taille par défaut (<b>60 %</b>) et ne peut pas être réduite en dessous. Clic droit &gt; <b>Plugin size</b> : 60 %, 75 % ou 100 % (taille enregistrée avec le projet) ; le coin en bas à droite agrandit jusqu'à 150 % en gardant les proportions. En MULTI, la fenêtre double de hauteur et garde sa largeur. Clic droit &gt; <b>Glow intensity</b> : 25, 50, 75 ou 100 % pour l'intensité des halos (voyants, VU, boutons)."),
              P("La <b>barre de presets</b> et la <b>ligne d'état</b> partagent la même pastille. Dès qu'un réglage bouge (souris, molette, automation, MIDI), la ligne d'état prend sa place avec la valeur en direct ; elle s'efface 2,5 s après le dernier mouvement. Un clic sur la pastille fait revenir la barre de presets tout de suite. Chaque potard affiche aussi sa valeur dans une pastille au bout de son anneau lumineux : elle apparaît dès qu'on clique sur le potard ou qu'il tourne (souris, molette, automation, MIDI), puis s'efface en fondu 2,5 s après.")],
             [img(bars, 66 * mm), P("Au repos (barre de presets) et pendant un réglage (ligne d'état).", "small")]]], colWidths=[W - 70 * mm, 70 * mm])
wt.setStyle(TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (0, 0), 0)]))
f.append(wt)
f.append(P("Souris : glisser verticalement sur un potard (Maj : réglage fin), molette, double-clic pour la valeur par défaut, clic droit pour le MIDI. Clic droit ailleurs : menu principal (presets, Settings : suréchantillonnage, multibande, phase des coupures, VU ; MIDI ; taille ; Glow)."))

# ---------- 8. Presets ----------
f.append(P("8. Presets", "h1"))
f.append(P("Flèches de la barre de presets, clic sur son nom, clic droit &gt; Factory presets, ou menu de presets du DAW. Un astérisque après le nom signale un preset modifié. <b>Save user preset...</b> et <b>Load user preset...</b> enregistrent et rechargent vos réglages (fichiers .compmix, dossier Documents/Nine Hands DSP/CompMix par défaut)."))
f.append(table([["Preset", "Réglages"],
                ["Default", "PEAK REDUCTION 40, GAIN 50, COMP, tout le reste neutre."],
                ["Vocal Leveler", "PEAK REDUCTION 52, GAIN 58, SC HPF 80 Hz, HF 20 % : nivellement classique d'une voix."],
                ["Vocal Smooth Limit", "PEAK REDUCTION 46, GAIN 60, LIMIT, SC HPF 100 Hz : voix tenue de près, pics rattrapés plus fermement."],
                ["Parallel Vocal", "PEAK REDUCTION 70, GAIN 66, MIX 45 %, SC HPF 90 Hz : voix épaisse, transitoires gardées."],
                ["Bass Even", "PEAK REDUCTION 55, GAIN 57 : basse régulière, note à note."],
                ["Bass Limit", "PEAK REDUCTION 60, GAIN 58, LIMIT : basse très tenue."],
                ["Acoustic Guitar", "PEAK REDUCTION 42, GAIN 55, SC HPF 120 Hz, HF 10 %."],
                ["Gentle Bus Glue", "PEAK REDUCTION 34, GAIN 52, SC HPF 150 Hz, MIX 70 % : cohésion douce d'un bus."],
                ["Drum Room Squash", "PEAK REDUCTION 85, GAIN 72, LIMIT, MIX 40 % : pièce écrasée en parallèle."],
                ["De-Harsh (HF)", "PEAK REDUCTION 40, GAIN 53, HF 85 %, SC HPF 200 Hz : réagit surtout aux aigus durs."],
                ["Multi Vocal", "MULTI, coupures 160 Hz / 1,2 kHz / 6,5 kHz ; grave moins compressé (−6 dB), aigus plus (+2 / +4 dB), MIX de l'aigu 80 %."],
                ["Multi Mix Glue", "MULTI, coupures 120 Hz / 800 Hz / 5 kHz ; grave un peu plus tenu, aigu épargné ; MIX 80 %."],
                ["Multi Bass Control", "MULTI, coupures 90 / 400 / 2 500 Hz ; grave et bas-médium tenus, aigu épargné (MIX 60 %)."]],
               [34 * mm, W - 34 * mm]))

# ---------- 9. Conseils ----------
f.append(P("9. Conseils d'utilisation", "h1"))
f += bullets(["Comme sur un LA-2A : réglez d'abord PEAK REDUCTION en regardant le VU en GR (3 à 6 dB sur une voix), puis rattrapez le niveau avec GAIN.",
              "Sur une basse ou une guitare 7 cordes en Sol ou plus bas, laissez SC HPF sur Off ou très bas pour que la compression suive la fondamentale ; montez-le (100 à 150 Hz) sur une voix ou un bus pour que la grosse caisse et le grave ne fassent pas pomper.",
              "Pour une guitare dans Reaper, CompMix se place après Ampire et Impulse pour lisser le son d'ampli, ou avant pour niveler le jeu.",
              "Le mode multibande en phase minimale suffit presque toujours ; passez en LIN sur un bus ou un mix quand la phase compte, en acceptant la latence.",
              "MIX entre 30 et 60 % avec beaucoup de PEAK REDUCTION donne la compression parallèle « New York » : densité sans écraser les attaques."])

# ---------- 10. Caractéristiques ----------
f.append(KeepTogether([P("10. Caractéristiques techniques", "h1"), table([
    ["Format", "VST3 (Windows 64 bits, macOS universel), mono ou stéréo (canaux liés)"],
    ["Cellule", "modèle T4 en contre-réaction : attaque ~10 ms, relâchement 60 à 150 ms puis 1 à 10 s avec mémoire ; COMP ~3:1, LIMIT ~7:1"],
    ["Détecteur", "SC HPF Off à 500 Hz (12 dB/oct), HF jusqu'à +12 dB au-dessus de 2,5 kHz"],
    ["Lampes", "étages 12AX7 / 12BH7 et transformateur ; suréchantillonnage 4x (demi-bande RIF) en option"],
    ["Multibande", "4 bandes, 3 coupures (20 Hz à 16 kHz) ; Linkwitz-Riley 24 dB/oct ou phase linéaire (RIF Kaiser, 4 097 coefficients à 48 kHz)"],
    ["Latence", "0 sans suréchantillonnage ; quelques échantillons avec 4x OS ; + 2 048 échantillons (48 kHz) en phase linéaire"],
    ["Analyseur", "FFT 4 096 points, fenêtre Blackman-Harris, pente 4,5 dB/oct"],
    ["MIDI", "MIDI Learn sur tous les réglages, aucun CC par défaut"],
    ["Fenêtre", "60 / 75 / 100 %, jusqu'à 150 %, jamais sous 60 % ; hauteur doublée en MULTI ; anti-gel v2 sous Windows"]],
    [26 * mm, W - 26 * mm], header=False)]))

def deco(c, doc):
    c.saveState()
    c.setFillColor(DARK); c.rect(0, A4[1] - 6 * mm, A4[0], 6 * mm, stroke=0, fill=1)
    c.setFillColor(ACC); c.rect(0, A4[1] - 6.8 * mm, A4[0], 0.8 * mm, stroke=0, fill=1)
    c.setFont("Pop", 7.5); c.setFillColor(GREY)
    c.drawString(18 * mm, 10 * mm, "CompMix (NINE HANDS | DSP) · v" + VERSION)
    c.drawRightString(A4[0] - 18 * mm, 10 * mm, str(doc.page))
    c.restoreState()

# ---- Couverture « minimale » (modèle 6) : gabarit fixe commun à toutes les notices ----
COVER_NAME = "COMPMIX"; COVER_SUB = "Compresseur optique"
PEDAL_H, PEDAL_MAXW, PEDAL_TOP = 82 * mm, 115 * mm, 84 * mm
LANG_TOP = 18 * mm
NAME_TOP, NAME_PT = 194 * mm, 30
SUB_TOP, SUB_PT = 208 * mm, 10
LOGO_W, LOGO_BOTTOM = 38 * mm, 22 * mm
BAND_H = 3 * mm
def cover_bg(c, doc):
    c.saveState(); c.setFillColor(colors.black); c.rect(0, 0, A4[0], A4[1], stroke=0, fill=1)
    c.setFillColor(ACC); c.rect(0, 0, A4[0], BAND_H, stroke=0, fill=1)
    def line(text, top, font, size, cs, col):
        w = pdfmetrics.stringWidth(text, font, size) + cs * (len(text) - 1)
        t = c.beginText((A4[0] - w) / 2, A4[1] - top - size * 0.8); t.setFont(font, size); t.setCharSpace(cs)
        t.setFillColor(col); t.textOut(text); c.drawText(t)
    line("FRANÇAIS", LANG_TOP, "PopM", 8.5, 0, ACC_L)
    ci = Image.open(cover); iw, ih = ci.size
    kk = min(PEDAL_H / COVER_CH, PEDAL_MAXW / COVER_CW)
    dw, dh = iw * kk, ih * kk
    y0 = A4[1] - (PEDAL_TOP + (PEDAL_H - COVER_CH * kk) / 2) + COVER_PAD * kk
    c.drawImage(cover, (A4[0] - dw) / 2, y0 - dh, dw, dh)
    line(COVER_NAME, NAME_TOP - NAME_PT * 0.02, "Title", NAME_PT, NAME_PT * 0.5, colors.white)
    line(COVER_SUB, SUB_TOP, "Pop", SUB_PT, 1.5, colors.HexColor("#BDC4B8"))
    lw, lh = Image.open(LOGO_PNG).size
    c.drawImage(LOGO_PNG, (A4[0] - LOGO_W) / 2, LOGO_BOTTOM, LOGO_W, LOGO_W * lh / lw, mask="auto")
    c.restoreState()

doc = BaseDocTemplate(OUT, pagesize=A4, leftMargin=18 * mm, rightMargin=18 * mm, topMargin=16 * mm, bottomMargin=18 * mm,
                      title="COMPMIX - Notice v" + VERSION, author="NINE HANDS | DSP")
doc.addPageTemplates([PageTemplate(id="cover", frames=[Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="fc")], onPage=cover_bg),
                      PageTemplate(id="p", frames=[Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")], onPage=deco)])
doc.build(f)
print(OUT)
