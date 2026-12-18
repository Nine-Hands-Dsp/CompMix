#include "PluginEditor.h"
#include "NineHandsDefaultSize.h"
#include "NineHandsStatusText.h"
#include "BinaryData.h"
#include <random>

using namespace juce;
using namespace CmUi;
using CmMenu::fnt;

//==============================================================================
//  Couleurs (Graphite, accent bleu Octopus)
//==============================================================================
namespace
{
    const Colour cFace (0xff2a2d33), cAccent (0xff2f8fff), cText (0xffcdd3de), cTextHi (0xffe8ecf2), cDim (0xff828b99),
                 cSegBg (0xff121418), cSegBorder (0xff3a3f48), cScreen (0xff0c0e11), cGrid (0xff1a1d22), cGridMajor (0xff24282f),
                 cVuText (0xffaad2ff), cVuRed (0xffff5446);

    double nowS() { return Time::getMillisecondCounterHiRes() * 0.001; }

    String hzStr (double f)
    {
        if (f >= 1000.0) return String (f / 1000.0, f >= 10000.0 ? 1 : 2) + " kHz";
        return String ((int) std::round (f)) + " Hz";
    }

    // texture graphite brossée (horizontalement), raccordable en x et en y
    Image makeBrushed()
    {
        const int W = 1024, H = 256;
        Image img (Image::RGB, W, H, false);
        std::mt19937 rng (11);
        std::normal_distribution<float> nd (0.0f, 1.0f);
        std::vector<float> row ((size_t) W), tmp ((size_t) W);
        Image::BitmapData bd (img, Image::BitmapData::writeOnly);
        for (int y = 0; y < H; ++y)
        {
            for (auto& v : row) v = nd (rng);
            for (int pass = 0; pass < 3; ++pass)                      // flou circulaire (raccord en x)
            {
                const int k = 18;
                float acc = 0.0f;
                for (int i = -k; i <= k; ++i) acc += row[(size_t) ((i + W) % W)];
                for (int x = 0; x < W; ++x)
                {
                    tmp[(size_t) x] = acc / (2 * k + 1);
                    acc += row[(size_t) ((x + k + 1) % W)] - row[(size_t) ((x - k + W) % W)];
                }
                row.swap (tmp);
            }
            const float rowTone = nd (rng) * 0.9f;
            for (int x = 0; x < W; ++x)
            {
                const float v = 44.0f + row[(size_t) x] * 14.0f + rowTone + nd (rng) * 1.3f;
                const uint8 a = (uint8) jlimit (0, 255, (int) v), b = (uint8) jlimit (0, 255, (int) (v + 3.0f)), c = (uint8) jlimit (0, 255, (int) (v + 9.0f));
                bd.setPixelColour (x, y, Colour (a, b, c));
            }
        }
        return img;
    }

    // éclairage d'ambiance de la façade : source sur la diagonale haut gauche (45°)
    void paintLight (Graphics& g, Rectangle<float> r)
    {
        const float d = r.getWidth() + r.getHeight();
        ColourGradient lit (Colours::white.withAlpha (0.055f), r.getX(), r.getY(),
                            Colours::black.withAlpha (0.16f), r.getX() + d * 0.5f, r.getY() + d * 0.5f, false);
        g.setGradientFill (lit);
        g.fillRect (r);
        const float c = d * 0.38f;
        ColourGradient sat (Colours::transparentWhite, r.getX() + c * 0.5f - d * 0.06f, r.getY() + c * 0.5f - d * 0.06f,
                            Colours::transparentWhite, r.getX() + c * 0.5f + d * 0.06f, r.getY() + c * 0.5f + d * 0.06f, false);
        sat.addColour (0.5, Colours::white.withAlpha (0.035f));
        g.setGradientFill (sat);
        g.fillRect (r);
    }

    // aiguille du VU : graduation non linéaire classique (-20 à +3)
    float vuPos (float db)
    {
        static const float D[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        static const float P[] = { 0.0f, 0.24f, 0.36f, 0.46f, 0.585f, 0.655f, 0.725f, 0.795f, 0.865f, 0.935f, 1.0f };
        db = jlimit (-22.0f, 3.5f, db);
        if (db <= -20.0f) return (db + 20.0f) * 0.012f;
        for (int k = 0; k < 10; ++k)
            if (db <= D[k + 1]) return P[k] + (db - D[k]) / (D[k + 1] - D[k]) * (P[k + 1] - P[k]);
        return 1.0f + (db - 3.0f) * 0.02f;
    }
    //------------------------------------------------------------------ lumière à 45° en haut à gauche : ombres portées et occlusion
    // dégradé orienté à 45° quelle que soit la forme (clair en haut à gauche, sombre en bas à droite)
    ColourGradient diag (Rectangle<float> r, Colour tl, Colour br)
    {
        const float k = 0.5f * jmax (r.getWidth(), r.getHeight());
        const auto c = r.getCentre();
        return ColourGradient (tl, c.x - k, c.y - k, br, c.x + k, c.y + k, false);
    }
    // élément en relief : occlusion de contact tout autour, puis ombre portée douce décalée à 45° vers le bas à droite
    void raisedShadow (Graphics& g, Rectangle<float> r, float rad, float s, float depth)
    {
        for (int i = 6; i >= 0; --i)
        {
            const float e = (0.8f + (float) i * 1.7f) * s, d = depth * s * (0.55f + 0.075f * (float) i);
            g.setColour (Colours::black.withAlpha (0.060f));
            g.fillRoundedRectangle (r.translated (d, d).expanded (e), rad + e);
        }
        for (int i = 3; i >= 1; --i)
        {
            const float e = (float) i * 0.9f * s;
            g.setColour (Colours::black.withAlpha (0.10f));
            g.fillRoundedRectangle (r.expanded (e), rad + e);
        }
    }
    // arête d'un élément en relief : éclairée en haut à gauche, dans l'ombre en bas à droite
    void raisedEdge (Graphics& g, Rectangle<float> r, float rad, float s)
    {
        g.setGradientFill (diag (r, Colours::white.withAlpha (0.20f), Colours::black.withAlpha (0.55f)));
        g.drawRoundedRectangle (r.reduced (0.5f * s), rad, 1.1f * s);
    }
    // creux dans la façade : ombre intérieure le long des bords haut et gauche, lèvre éclairée en bas à droite
    void recessed (Graphics& g, Rectangle<float> r, float rad, float s, float depth = 1.0f)
    {
        g.setGradientFill (diag (r, Colours::black.withAlpha (0.55f), Colours::white.withAlpha (0.13f)));
        g.drawRoundedRectangle (r.expanded (0.8f * s), rad + 0.8f * s, 1.0f * s);
        g.saveState();
        Path clip; clip.addRoundedRectangle (r, rad);
        g.reduceClipRegion (clip);
        for (int i = 1; i <= 4; ++i)
        {
            const float d = (float) i * 1.3f * s * depth;
            g.setColour (Colours::black.withAlpha (0.13f));
            g.drawRoundedRectangle (r.translated (d, d).expanded (d), rad + d, 2.0f * d);
        }
        g.restoreState();
    }
}

//==============================================================================
//  Potard bakélite
//==============================================================================
Knob::Knob (CompMixEditor& e, String l, bool b) : label (std::move (l)), big (b), ed (e) 
{
    ed.pills.add (this, [this] { return pill(); }, [this] { return ed.font (1, pillFont()); });
}

Knob::~Knob() { ed.pills.remove (this); }

void Knob::attach (RangedAudioParameter* p)
{
    if (p == param && att != nullptr) return;
    att.reset();
    param = p;
    if (p == nullptr) return;
    att = std::make_unique<ParameterAttachment> (*p, [this] (float v) { norm = param->convertTo0to1 (v); });
    att->sendInitialUpdate();
    shownAngle = prevAngle = angleOf (norm);
    repaint();
}

Point<float> Knob::centre() const
{
    return getLocalBounds().toFloat().getCentre();
}

float Knob::ringRadius() const
{
    // l'anneau prend la place de la couronne d'origine, à l'intérieur des graduations de la façade
    return jmin ((float) getWidth(), (float) getHeight()) * 0.5f / 1.34f * 0.98f * ringScale;
}

String Knob::valueText() const
{
    if (param == nullptr) return {};
    return format ? format (param->convertFrom0to1 (norm)) : param->getCurrentValueAsText();
}

void Knob::touchPill() { lastActive = Time::getMillisecondCounterHiRes() * 0.001; }

float Knob::pillAlpha() const
{
    // visible pendant le réglage, puis s'efface en fondu ; revient au clic ou dès que la valeur bouge
   #ifdef NHRACK_SHOW_PILLS
    return 1.0f;                 // outil de captures : pastilles toujours visibles
   #endif
    const double idle = Time::getMillisecondCounterHiRes() * 0.001 - lastActive;
    return (float) jlimit (0.0, 1.0, 1.0 - (idle - 2.5) / 0.35);
}

void Knob::tick()
{
    if (std::abs (norm - lastNorm) > 1.0e-6f) { if (lastNorm >= 0.0f) touchPill(); lastNorm = norm; }
    shownAngle = angleOf (norm);
    const float step = MathConstants<float>::twoPi / 40.0f;
    const float t = std::abs (shownAngle - prevAngle) / step;
    if (std::abs (shownAngle - prevAngle) > 1.0e-5f) blurDir = shownAngle > prevAngle ? -1.0f : 1.0f;
    prevAngle = shownAngle;
    const float lvl = jlimit (0.0f, 1.6f, (t - 0.15f) / 0.6f);
    const float nb = lvl > blur ? lvl : blur * 0.6f;
    if (std::abs (nb - blur) > 0.002f) { blur = nb < 0.01f ? 0.0f : nb; repaint(); }
    // face d'alu anodisé précalculée à la résolution physique de l'écran (jamais dans paint)
    const int px = jmax (8, (int) std::ceil (2.0f * nhrack::faceRadius (ringRadius()) * Component::getApproximateScaleFactorForComponent (this)));
    if (px != facePx) { facePx = px; face = nhrack::makeAnodisedFace (px); repaint(); }
}

void Knob::paint (Graphics& g)
{
    const float s = ed.sc();
    const bool en = true;
    nhrack::Look k;
    k.c = centre(); k.ring = ringRadius(); k.angle = shownAngle;
    k.a0 = angleOf (0.0f); k.a1 = angleOf (1.0f); k.from = bipolar ? 0.0f : k.a0;
    k.s = s; k.glow = ed.glow(); k.alpha = en ? 1.0f : 0.35f; k.blur = blur; k.blurDir = blurDir;
    k.colour = colour; k.face = &face;
    nhrack::paintKnob (g, k);
}

Rectangle<float> Knob::labelBox() const
{
    const float s = ed.sc();
    const float ly = jmin ((float) getHeight() - 12.0f * s, centre().y + ringRadius() + 7.0f * s);
    return Rectangle<float> (-20.0f * s, ly, (float) getWidth() + 40.0f * s, 11.0f * s);
}

float Knob::pillFont() const
{
    const float s = ed.sc();
    return jlimit (valueFont, valueFont * 1.35f, ringRadius() / s * 0.19f) * s;
}

nhrack::PillOverlay::Pill Knob::pill() const
{
    nhrack::PillOverlay::Pill p;
    if (param == nullptr) return p;
    const float s = ed.sc();
    p.text = valueText();
    const Font f = ed.font (1, pillFont());
    p.r = nhrack::pillRect (centre(), ringRadius(), angleOf (norm), p.text, f, s);
    { const float rr = ringRadius() * 0.92f; p.ringBox = Rectangle<float> (rr * 2, rr * 2).withCentre (centre()); }
    {
        const auto lb = labelBox();
        const float lw = GlyphArrangement::getStringWidth (ed.font (2, 8.4f * s), String()) + 4.0f * s;
        if (lw > 5.0f * s) p.labelBox = Rectangle<float> (lw, 9.0f * s).withCentre ({ lb.getCentreX(), lb.getY() + 5.5f * s });
    }
    p.c = centre(); p.ring = ringRadius(); p.angle = angleOf (norm); p.gap = 3.5f * s;
    p.colour = colour;
    p.alpha = pillAlpha() * (((true)) ? 1.0f : 0.35f);
    p.visible = p.alpha > 0.001f;
    return p;
}

void Knob::mouseDown (const MouseEvent& e)
{
    touchPill();
    if (param == nullptr) return;
    if (e.mods.isPopupMenu()) { ed.showParamMidiMenu (param); return; }
    dragging = true; dragStart = norm;
    att->beginGesture();
    e.source.enableUnboundedMouseMovement (true);
}

void Knob::mouseDrag (const MouseEvent& e)
{
    if (! dragging || param == nullptr) return;
    const float k = e.mods.isShiftDown() ? 0.0008f : 0.004f;
    const float v = jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() * k / jmax (0.6f, ed.sc()));
    att->setValueAsPartOfGesture (param->convertFrom0to1 (v));
}

void Knob::mouseUp (const MouseEvent& e)
{
    touchPill();
    if (! dragging) return;
    dragging = false;
    att->endGesture();
    e.source.enableUnboundedMouseMovement (false);
}

void Knob::mouseDoubleClick (const MouseEvent& e)
{
    touchPill();
    if (param == nullptr || e.mods.isPopupMenu()) return;
    att->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
}

void Knob::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    touchPill();
    if (param == nullptr) return;
    const float step = (e.mods.isShiftDown() ? 0.01f : 0.04f) * (w.deltaY >= 0 ? 1.0f : -1.0f) * jmin (1.0f, std::abs (w.deltaY) * 4.0f);
    att->setValueAsCompleteGesture (param->convertFrom0to1 (jlimit (0.0f, 1.0f, norm + step)));
}

//==============================================================================
//  Écran multibande
//==============================================================================
Display::Display (CompMixEditor& e) : ed (e)
{
    freqs.resize (kPts);
    for (int i = 0; i < kPts; ++i) freqs[(size_t) i] = (float) (20.0 * std::pow (1000.0, (double) i / (kPts - 1)));
    ring.assign (kFftSize, 0.0f); fftBuf.assign (kFftSize * 2, 0.0f); scratch.assign (4096, 0.0f);
    spec.assign (kPts, -120.0f);
    setOpaque (false);
}

Rectangle<float> Display::plot() const { const float s = ed.sc(); return { 60 * s, 30 * s, 1480 * s, 370 * s }; }
float Display::xOf (double hz) const { const auto p = plot(); return p.getX() + (float) (std::log (hz / 20.0) / std::log (1000.0)) * p.getWidth(); }
double Display::hzAt (float x) const { const auto p = plot(); return 20.0 * std::pow (1000.0, (double) ((x - p.getX()) / p.getWidth())); }
float Display::yGr (double db) const { const auto p = plot(); return p.getY() + 64 * ed.sc() + (float) (-db / 6.0) * 68.0f * ed.sc(); }

void Display::update()
{
    for (;;)
    {
        const int got = ed.proc.postFifo.pull (scratch.data(), (int) scratch.size());
        if (got <= 0) break;
        for (int i = 0; i < got; ++i) { ring[(size_t) ringPos] = scratch[(size_t) i]; ringPos = (ringPos + 1) % kFftSize; }
    }
    for (int b = 0; b < CompMixProcessor::kBands; ++b)
    {
        const float t = ed.proc.bandGrDb[b].load();
        bandGr[b] += (t - bandGr[b]) * (t > bandGr[b] ? 0.6f : 0.25f);
    }
    if (! isShowing() && ! isVisible()) return;
    for (int i = 0; i < kFftSize; ++i) fftBuf[(size_t) i] = ring[(size_t) ((ringPos + i) % kFftSize)];
    std::fill (fftBuf.begin() + kFftSize, fftBuf.end(), 0.0f);
    window.multiplyWithWindowingTable (fftBuf.data(), (size_t) kFftSize);
    fft.performFrequencyOnlyForwardTransform (fftBuf.data(), true);
    const double fs = ed.proc.currentRate.load(), binHz = fs / kFftSize;
    const float norm = 2.0f / ((float) kFftSize * 0.35875f);
    for (int i = 0; i < kPts; ++i)
    {
        const double f = freqs[(size_t) i];
        const double b0 = f * std::pow (1000.0, -0.5 / (kPts - 1)) / binHz, b1 = f * std::pow (1000.0, 0.5 / (kPts - 1)) / binHz;
        float m = 0.0f;
        if (b1 - b0 < 1.0)
        {
            const double bf = f / binHz; const int k = jlimit (0, kFftSize / 2 - 2, (int) bf); const float t = (float) (bf - k);
            m = fftBuf[(size_t) k] * (1.0f - t) + fftBuf[(size_t) k + 1] * t;
        }
        else for (int k = jmax (0, (int) b0); k <= jmin (kFftSize / 2 - 1, (int) b1); ++k) m = jmax (m, fftBuf[(size_t) k]);
        const float db = Decibels::gainToDecibels (m * norm, -150.0f) + 4.5f * (float) std::log2 (f / 1000.0);
        auto& o = spec[(size_t) i];
        o += (db - o) * (db > o ? 0.6f : 0.16f);
    }
    ed.askRepaint (getBounds());
}

int Display::handleAt (Point<float> p) const
{
    const auto xo = ed.proc.crossovers();
    const float hy = plot().getBottom() - 60 * ed.sc();
    for (int k = 0; k < 3; ++k)
        if (Point<float> (xOf (xo[(size_t) k]), hy).getDistanceFrom (p) < 16 * ed.sc()) return k;
    for (int k = 0; k < 3; ++k)                               // la ligne entière se saisit aussi
        if (std::abs (xOf (xo[(size_t) k]) - p.x) < 6 * ed.sc() && plot().contains (p)) return k;
    return -1;
}

int Display::bandAt (Point<float> p) const
{
    if (! plot().contains (p)) return -1;
    const auto xo = ed.proc.crossovers();
    for (int k = 0; k < 3; ++k) if (p.x < xOf (xo[(size_t) k])) return k;
    return 3;
}

void Display::mouseMove (const MouseEvent& e)
{
    const int h = handleAt (e.position);
    if (h != hoverHandle) { hoverHandle = h; repaint(); }
    setMouseCursor (h >= 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::NormalCursor);
}

void Display::mouseExit (const MouseEvent&) { if (hoverHandle >= 0) { hoverHandle = -1; repaint(); } }

void Display::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        const int h = handleAt (e.position);
        if (h >= 0) { ed.showParamMidiMenu (ed.proc.apvts.getParameter ("xo" + String (h + 1))); return; }
        ed.showMainMenu();
        return;
    }
    dragHandle = handleAt (e.position);
    if (dragHandle >= 0)
    {
        // l'ordre des paramètres suit l'ordre affiché (coupures triées)
        if (auto* p = ed.proc.apvts.getParameter ("xo" + String (dragHandle + 1))) p->beginChangeGesture();
        return;
    }
    const int b = bandAt (e.position);
    if (b >= 0) ed.selectBand (b);
}

void Display::mouseDrag (const MouseEvent& e)
{
    if (dragHandle < 0) return;
    const auto xo = ed.proc.crossovers();
    double f = hzAt (e.position.x);
    const double lo = dragHandle > 0 ? xo[(size_t) dragHandle - 1] * 1.25 : 20.0;
    const double hi = dragHandle < 2 ? xo[(size_t) dragHandle + 1] / 1.25 : 16000.0;
    f = jlimit (lo, hi, f);
    if (auto* p = ed.proc.apvts.getParameter ("xo" + String (dragHandle + 1)))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) f));
    ed.proc.presetDirty = true;
}

void Display::mouseUp (const MouseEvent&)
{
    if (dragHandle >= 0)
        if (auto* p = ed.proc.apvts.getParameter ("xo" + String (dragHandle + 1))) p->endChangeGesture();
    dragHandle = -1;
}

void Display::mouseDoubleClick (const MouseEvent& e)
{
    const int h = handleAt (e.position);
    if (h < 0) return;
    if (auto* p = ed.proc.apvts.getParameter ("xo" + String (h + 1)))
    {
        p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture();
    }
}

void Display::paint (Graphics& g)
{
    const float s = ed.sc();
    const auto p = plot();
    // écran : vitre sombre encastrée
    g.setColour (cScreen);
    g.fillRoundedRectangle (p.expanded (6 * s), 10 * s);
    recessed (g, p.expanded (6 * s), 10 * s, s, 1.4f);

    g.saveState();
    g.reduceClipRegion (p.toNearestInt());
    // grille
    g.setFont (ed.font (1, 11 * s));
    for (double f : { 20.0, 30.0, 50.0, 100.0, 200.0, 300.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0, 10000.0, 20000.0 })
    {
        const float X = xOf (f);
        const bool major = f == 100.0 || f == 1000.0 || f == 10000.0;
        g.setColour (major ? cGridMajor : cGrid);
        g.drawVerticalLine ((int) X, p.getY(), p.getBottom());
        g.setColour (Colour (0xff626a78));
        if (f > 20.0 && f < 20000.0) g.drawText (f >= 1000.0 ? String ((int) (f / 1000.0)) + "k" : String ((int) f), Rectangle<float> (X - 20 * s, p.getBottom() - 22 * s, 40 * s, 14 * s), Justification::centred, false);
    }
    for (int i = 0; i < 5; ++i)
    {
        const float Y = yGr (-6.0 * i);
        g.setColour (cGrid);
        g.drawHorizontalLine ((int) Y, p.getX(), p.getRight());
        g.setColour (Colour (0xff626a78));
        g.drawText (String (-6 * i), Rectangle<float> (p.getRight() - 44 * s, Y - 15 * s, 36 * s, 13 * s), Justification::centredRight, false);
    }
    // spectre (sortie)
    {
        Path fill, line;
        auto yS = [&] (float db) { return jlimit (yGr (0.0) + 4 * s, p.getBottom() - 28 * s, p.getBottom() - 28 * s - (db + 100.0f) / 100.0f * (p.getHeight() - 60 * s)); };
        for (int i = 0; i < kPts; ++i)
        {
            const float X = xOf (freqs[(size_t) i]), Y = yS (spec[(size_t) i]);
            if (i == 0) { line.startNewSubPath (X, Y); fill.startNewSubPath (X, p.getBottom() - 28 * s); }
            line.lineTo (X, Y); fill.lineTo (X, Y);
        }
        fill.lineTo (p.getRight(), p.getBottom() - 28 * s); fill.closeSubPath();
        g.setColour (Colour (0xff7890b0).withAlpha (0.14f));
        g.fillPath (fill);
        g.setColour (Colour (0xff98aac8).withAlpha (0.45f));
        g.strokePath (line, PathStrokeType (1.2f * s));
    }
    // bandes : réduction de gain qui descend du haut
    const auto xo = ed.proc.crossovers();
    float edges[5] = { p.getX(), xOf (xo[0]), xOf (xo[1]), xOf (xo[2]), p.getRight() };
    static const char* names[4] = { "LOW", "LOW MID", "HIGH MID", "HIGH" };
    const int sel = ed.proc.selectedBand.load();
    bool anySolo = false;
    for (int b = 0; b < 4; ++b) anySolo = anySolo || ed.proc.band[b].solo->load() > 0.5f;
    for (int b = 0; b < 4; ++b)
    {
        const bool isSel = b == sel;
        const bool byp = ed.proc.band[b].bypass->load() > 0.5f;
        const bool muted = anySolo && ed.proc.band[b].solo->load() < 0.5f;
        const float a = edges[b] + 2 * s, z = edges[b + 1] - 2 * s;
        const float top = yGr (0.0), bot = yGr (-jmin (24.0f, bandGr[b]));
        const Colour c = byp || muted ? Colour (0xff59606c) : cAccent;
        if (isSel) { g.setColour (cAccent.withAlpha (0.06f)); g.fillRect (Rectangle<float> (a, p.getY(), z - a, p.getHeight())); }
        g.setColour (c.withAlpha ((isSel ? 0.30f : 0.16f) * (0.6f + 0.4f * ed.glow())));
        g.fillRect (Rectangle<float>::leftTopRightBottom (a, top, z, jmax (top + 1.0f, bot)));
        g.setColour (c.withAlpha (isSel ? 1.0f : 0.7f));
        g.drawLine (a, bot, z, bot, (isSel ? 2.4f : 1.6f) * s);
        g.setFont (ed.font (2, 13 * s));
        g.setColour (isSel ? cAccent : (byp || muted ? cDim : cTextHi));
        const bool solo = ed.proc.band[b].solo->load() > 0.5f;
        g.drawText (names[b], Rectangle<float> (a, p.getY() + 8 * s, z - a, 18 * s), Justification::centred, false);
        g.setFont (ed.font (1, 12 * s));
        g.setColour (solo ? Colour (0xfffeca57) : cDim);
        const String st = byp ? String ("BYPASS") : muted ? String ("MUTED") : (solo ? String ("SOLO   ") : String()) + String (-bandGr[b], 1) + " dB";
        g.drawText (st, Rectangle<float> (a, p.getY() + 28 * s, z - a, 16 * s), Justification::centred, false);
    }
    // coupures
    const float hy = p.getBottom() - 60 * s;
    for (int k = 0; k < 3; ++k)
    {
        const float X = edges[k + 1];
        const bool hl = hoverHandle == k || dragHandle == k;
        g.setColour (cAccent.withAlpha (hl ? 1.0f : 0.8f));
        g.drawLine (X, p.getY(), X, p.getBottom(), (hl ? 2.0f : 1.4f) * s);
        g.setColour (cAccent.withAlpha (0.25f * ed.glow()));
        g.fillEllipse (Rectangle<float> (30 * s, 30 * s).withCentre ({ X, hy }));
        g.setColour (Colour (0xff0e1218));
        g.fillEllipse (Rectangle<float> (22 * s, 22 * s).withCentre ({ X, hy }));
        g.setColour (cAccent);
        g.drawEllipse (Rectangle<float> (22 * s, 22 * s).withCentre ({ X, hy }), 2.4f * s);
        const auto lr = Rectangle<float> (72 * s, 20 * s).withCentre ({ X, hy + 30 * s });
        g.setColour (Colour (0xff141820));
        g.fillRoundedRectangle (lr, 4 * s);
        g.setColour (cText);
        g.setFont (ed.font (1, 11 * s));
        g.drawText (hzStr (xo[(size_t) k]), lr, Justification::centred, false);
    }
    g.restoreState();
}

//==============================================================================
//  Fenêtre
//==============================================================================
CompMixEditor::CompMixEditor (CompMixProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      gainKnob (*this, "GAIN", true), peakKnob (*this, "PEAK REDUCTION", true), hpfKnob (*this, "SC HPF", false), hfKnob (*this, "HF", false),
      mixKnob (*this, "MIX", false), outKnob (*this, "OUTPUT", false), bandPr (*this, "PEAK RED.", false), bandGain (*this, "GAIN", false),
      bandMix (*this, "MIX", false), display (*this)
{
    fonts.reg  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize);
    fonts.med  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    fonts.bold = Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    menuLnf.f = fonts;
    logo = Drawable::createFromImageData (BinaryData::NineHandsLogoWhite_svg, BinaryData::NineHandsLogoWhite_svgSize);
    brushed = makeBrushed();

    setOpaque (true);
    auto& ap = proc.apvts;
    gainKnob.attach (ap.getParameter ("gain"));
    peakKnob.attach (ap.getParameter ("peak"));
    hpfKnob.attach (ap.getParameter ("hpf"));
    hfKnob.attach (ap.getParameter ("hf"));
    mixKnob.attach (ap.getParameter ("mix"));
    outKnob.attach (ap.getParameter ("output"));
    for (auto* k : { &gainKnob, &peakKnob, &hpfKnob, &hfKnob, &mixKnob, &outKnob }) addAndMakeVisible (k);
    addAndMakeVisible (pills);
    addChildComponent (display);
    for (auto* k : { &bandPr, &bandGain, &bandMix }) addChildComponent (k);
    selectBand (proc.selectedBand.load());

    shownMulti = proc.pMulti->load() > 0.5f;
    display.setVisible (shownMulti);
    for (auto* k : { &bandPr, &bandGain, &bandMix }) k->setVisible (shownMulti);
    for (auto* prm : proc.getParameters()) lastParamValues.push_back (prm->getValue());
    powerLed = proc.pPower->load() > 0.5f ? 1.0f : 0.0f;
    multiLed = shownMulti ? 1.0f : 0.0f;

    setResizable (true, true);
    const int idx = nhsize::openIndex ("CompMix", proc.uiSizeIdx.load(), 3);   // taille de l'instance, sinon taille par défaut choisie
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);
    startTimerHz (30);
}

CompMixEditor::~CompMixEditor() { stopTimer(); PopupMenu::dismissAllActiveMenus(); hostLock.detach(); }

Font CompMixEditor::font (int w, float h) const { return fnt (w == 0 ? fonts.reg : w == 1 ? fonts.med : fonts.bold, h); }

void CompMixEditor::applySize (float scale)
{
    const float H = heightFor (shownMulti);
    const int minW = (int) std::round (kRefW * kDefaultScale), minH = (int) std::round (H * kDefaultScale);
    const int maxW = (int) std::round (kRefW * kMaxScale), maxH = (int) std::round (H * kMaxScale);
    setResizeLimits (minW, minH, maxW, maxH);
    getConstrainer()->setFixedAspectRatio ((double) kRefW / H);
    hostLock.setMinimumSize (minW, minH);
    hostLock.setMaximumSize (maxW, maxH);
    scale = jlimit (kDefaultScale, kMaxScale, scale);
    setSize ((int) std::round (kRefW * scale), (int) std::round (H * scale));
}

void CompMixEditor::setScaleIndex (int idx)
{
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);
}

void CompMixEditor::resized()
{
    scaleNow = sc();
    auto knobAt = [this] (Component& k, float cx, float cy, float r) { const float e = r * 1.34f; k.setBounds (R (cx - e, cy - e, e * 2, e * 2).toNearestInt()); };
    knobAt (gainKnob, 270, 260, 92);
    knobAt (peakKnob, 1330, 260, 92);
    knobAt (hpfKnob, 470, 420, 30);
    knobAt (hfKnob, 560, 420, 30);
    knobAt (mixKnob, 1040, 420, 30);
    knobAt (outKnob, 1130, 420, 30);
    display.setBounds (R (0, 500, 1600, 560).toNearestInt());
    knobAt (bandPr, 420, 974, 24);
    knobAt (bandGain, 570, 974, 24);
    knobAt (bandMix, 720, 974, 24);
    pills.setBounds (getLocalBounds());
    pills.toFront (false);
}

//------------------------------------------------------------------ dessin de la façade
void CompMixEditor::paintScale (Graphics& g, Point<float> c, float r, bool big)
{
    const float s = sc();
    for (int i = 0; i <= 10; ++i)
    {
        const float a = MathConstants<float>::pi * (-0.75f + 0.15f * (float) i);
        const float r1 = r + (big ? 10.0f : 7.0f), r2 = r + (big ? 20.0f : 12.0f);
        const bool major = i % 5 == 0;
        g.setColour (major ? cText : cDim);
        g.drawLine (Line<float> (c + Point<float> (std::sin (a), -std::cos (a)) * r1 * s, c + Point<float> (std::sin (a), -std::cos (a)) * r2 * s),
                    (major && big ? 2.0f : 1.2f) * s);
        if (big && i % 2 == 0)
        {
            g.setColour (cDim);
            g.setFont (font (0, 13 * s));
            const auto t = c + Point<float> (std::sin (a), -std::cos (a)) * (r + 36.0f) * s;
            g.drawText (String (i * 10), Rectangle<float> (40 * s, 16 * s).withCentre (t), Justification::centred, false);
        }
    }
}

void CompMixEditor::paintLed (Graphics& g, Point<float> c, float level)
{
    const float s = sc();
    if (level > 0.01f)
    {
        ColourGradient halo (cAccent.withAlpha (0.42f * glow() * level), c.x, c.y, cAccent.withAlpha (0.0f), c.x + 22 * s, c.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (Rectangle<float> (44 * s, 44 * s).withCentre (c));
    }
    // bague en relief : occlusion + ombre portée à 45°
    for (int i = 4; i >= 0; --i)
    {
        const float e = (17.0f + 2.0f * (float) i) * s, d = (1.2f + 0.45f * (float) i) * s;
        g.setColour (Colours::black.withAlpha (0.09f));
        g.fillEllipse (Rectangle<float> (e, e).withCentre (c.translated (d, d)));
    }
    ColourGradient ring (Colour (0xff6a707a), c.x - 7 * s, c.y - 7 * s, Colour (0xff15171b), c.x + 7 * s, c.y + 7 * s, false);
    g.setGradientFill (ring);
    g.fillEllipse (Rectangle<float> (17 * s, 17 * s).withCentre (c));
    g.setColour (Colour (0xff0a0b0d));
    g.fillEllipse (Rectangle<float> (13 * s, 13 * s).withCentre (c));
    const Colour off (0xff1e2a3a);
    const Colour on = cAccent.interpolatedWith (Colours::white, 0.25f);
    ColourGradient lens (off.interpolatedWith (on, level).brighter (0.2f * level), c.x - 2 * s, c.y - 2 * s, off.interpolatedWith (cAccent.darker (0.3f), level), c.x + 5 * s, c.y + 5 * s, true);
    g.setGradientFill (lens);
    g.fillEllipse (Rectangle<float> (11 * s, 11 * s).withCentre (c));
    g.setColour (Colours::white.withAlpha (0.55f));
    g.fillEllipse (Rectangle<float> (3.4f * s, 2.6f * s).withCentre (c + Point<float> (-2.2f, -2.4f) * s));
}

void CompMixEditor::paintSeg (Graphics& g, float cx, float y, const StringArray& opts, int sel, const String& label, float w)
{
    const float s = sc();
    const int n = opts.size();
    g.setColour (cText);
    g.setFont (font (2, 12 * s).withExtraKerningFactor (0.08f));
    g.drawText (label, R (cx - 80, y - 24, 160, 16), Justification::centred, false);
    const auto all = R (cx - w * n * 0.5f, y, w * n, 30);
    g.setColour (cSegBg);
    g.fillRoundedRectangle (all, 6 * s);
    recessed (g, all, 6 * s, s);
    for (int i = 0; i < n; ++i)
    {
        const auto r = segRect (cx, y, n, w, i);
        if (i == sel)
        {
            g.setColour (cAccent.withAlpha (0.35f * glow()));
            g.fillRoundedRectangle (r.reduced (1 * s), 5 * s);
            g.setColour (Colours::black.withAlpha (0.35f));                       // le curseur sort du creux : petite ombre à 45°
            g.fillRoundedRectangle (r.reduced (3 * s).translated (1.2f * s, 1.2f * s), 4 * s);
            g.setGradientFill (diag (r, cAccent.brighter (0.25f), cAccent.darker (0.15f)));
            g.fillRoundedRectangle (r.reduced (3 * s), 4 * s);
        }
        g.setColour (i == sel ? Colour (0xff0a0e14) : cDim);
        g.setFont (font (2, 12 * s));
        g.drawText (opts[i], r, Justification::centred, false);
    }
}

void CompMixEditor::paintButton (Graphics& g, Rectangle<float> r, const String& t, bool on)
{
    const float s = sc();
    raisedShadow (g, r, 6 * s, s, 3.0f);
    if (on)
    {
        g.setColour (cAccent.withAlpha (0.30f * glow()));
        g.fillRoundedRectangle (r.expanded (3 * s), 8 * s);
    }
    g.setGradientFill (on ? diag (r, cAccent.brighter (0.22f), cAccent.darker (0.12f)) : diag (r, Colour (0xff23272d), Colour (0xff131519)));
    g.fillRoundedRectangle (r, 6 * s);
    raisedEdge (g, r, 6 * s, s);
    g.setColour (on ? Colour (0xff0a0e14) : cText);
    g.setFont (font (2, 12 * s));
    g.drawText (t, r, Justification::centred, false);
}

void CompMixEditor::paintVu (Graphics& g)
{
    const float s = sc();
    const auto v = vuRect();
    // boîtier
    raisedShadow (g, v.expanded (10 * s), 10 * s, s, 7.0f);
    g.setGradientFill (diag (v.expanded (10 * s), Colour (0xff23262b), Colour (0xff0f1013)));
    g.fillRoundedRectangle (v.expanded (10 * s), 10 * s);
    raisedEdge (g, v.expanded (10 * s), 10 * s, s);
    // cadran rétroéclairé
    g.setColour (Colour (0xff0b0f17));
    g.fillRoundedRectangle (v, 6 * s);
    {
        const float gl = 0.55f + 0.45f * glow();
        ColourGradient bl (Colour (0xff1f4a86).withAlpha (0.85f * gl * (0.25f + 0.75f * powerLed)), v.getCentreX(), v.getBottom() + v.getHeight() * 0.1f,
                           Colour (0xff0b0f17).withAlpha (0.0f), v.getCentreX(), v.getY() - v.getHeight() * 0.3f, true);
        g.setGradientFill (bl);
        g.fillRoundedRectangle (v, 6 * s);
    }
    g.saveState();
    g.reduceClipRegion (v.toNearestInt());
    const Point<float> c (v.getCentreX(), v.getY() + v.getHeight() * 1.18f);
    const float R0 = v.getHeight() * 0.98f;
    auto ang = [] (float db) { return MathConstants<float>::pi / 180.0f * (-44.0f + 88.0f * vuPos (db)); };
    auto P = [&] (float a, float rad) { return c + Point<float> (std::sin (a), -std::cos (a)) * rad; };
    Path arc;
    arc.addCentredArc (c.x, c.y, R0, R0, 0.0f, ang (-20.0f), ang (0.0f), true);
    g.setColour (cVuText.withAlpha (0.9f));
    g.strokePath (arc, PathStrokeType (2.0f * s));
    Path red;
    red.addCentredArc (c.x, c.y, R0, R0, 0.0f, ang (0.0f), ang (3.0f), true);
    g.setColour (cVuRed);
    g.strokePath (red, PathStrokeType (6.0f * s));
    for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
    {
        const float a = ang (db);
        const Colour col = db > 0 ? cVuRed : cVuText;
        g.setColour (col);
        g.drawLine (Line<float> (P (a, R0), P (a, R0 + 12 * s)), 1.6f * s);
        g.setFont (font (1, 12 * s));
        const String t = db > 0 ? "+" + String ((int) db) : db == 0 ? String ("0") : String ((int) -db);
        g.drawText (t, Rectangle<float> (30 * s, 16 * s).withCentre (P (a, R0 + 26 * s)), Justification::centred, false);
    }
    for (float db = -19.0f; db <= 3.0f; db += 1.0f)
    {
        if (db < -10.0f && (int) db % 5 != 0) continue;
        g.setColour (cVuText.withAlpha (0.6f));
        g.drawLine (Line<float> (P (ang (db), R0), P (ang (db), R0 + 6 * s)), 1.0f * s);
    }
    g.setColour (cVuText);
    g.setFont (font (2, 20 * s));
    g.drawText ("VU", R (632, 316, 60, 24), Justification::centredLeft, false);
    g.setFont (font (1, 10 * s).withExtraKerningFactor (0.06f));
    g.setColour (cVuText.withAlpha (0.75f));
    static const char* modeTxt[3] = { "GAIN REDUCTION", "OUTPUT  +4", "OUTPUT  +10" };
    g.drawText (modeTxt[jlimit (0, 2, proc.meterMode.load())], R (800, 318, 168, 20), Justification::centredRight, false);
    // aiguille (ombre portée vers le bas à droite)
    const float a = ang (vuDb);
    const auto tip = P (a, R0 + 8 * s);
    const float yc = v.getBottom() - 28 * s;
    const float k = (c.y - yc) / (c.y - tip.y);
    const Point<float> base (c.x + (tip.x - c.x) * k, yc);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.drawLine (Line<float> (base.translated (3 * s, 3 * s), tip.translated (3 * s, 3 * s)), 2.0f * s);
    g.setColour (Colour (0xfff0f2f6));
    g.drawLine (Line<float> (base, tip), 1.8f * s);
    // cache du pivot
    Path cap; cap.addRoundedRectangle (c.x - 46 * s, v.getBottom() - 30 * s, 92 * s, 30 * s, 6 * s, 6 * s, true, true, false, false);
    g.setColour (Colour (0xff141619));
    g.fillPath (cap);
    // vitre : léger reflet en diagonale
    Path glass; glass.addQuadrilateral (v.getX(), v.getY(), v.getX() + v.getWidth() * 0.45f, v.getY(), v.getX() + v.getWidth() * 0.2f, v.getBottom(), v.getX(), v.getBottom());
    g.setColour (Colours::white.withAlpha (0.04f));
    g.fillPath (glass);
    g.restoreState();
    recessed (g, v, 6 * s, s, 1.3f);                                         // la vitre est en retrait dans le boîtier
}

void CompMixEditor::paintRack (Graphics& g)
{
    const float s = sc();
    const auto rack = R (0, 0, 1600, 500);
    g.setTiledImageFill (brushed, 0, 0, 1.0f);
    g.fillRect (rack);
    paintLight (g, rack);
    // oreilles de rack (sans vis)
    for (float ex : { 0.0f, 1554.0f })
    {
        g.setColour (Colours::black.withAlpha (0.18f));
        g.fillRect (R (ex, 0, 46, 500));
        for (float yy : { 70.0f, 430.0f })
        {
            g.setColour (Colour (0xff0a0b0d));
            g.fillRoundedRectangle (R (ex + 14, yy - 18, 18, 36), 9 * s);
            recessed (g, R (ex + 14, yy - 18, 18, 36), 9 * s, s, 1.6f);
        }
    }
    g.setColour (Colour (0xff141619)); g.fillRect (R (45, 0, 2, 500)); g.fillRect (R (1553, 0, 2, 500));
    g.setColour (Colour (0xff434852)); g.fillRect (R (47, 0, 1, 500)); g.fillRect (R (1555, 0, 1, 500));

    // en-tête : nom, sous-titre, logo
    g.setColour (cTextHi);
    g.setFont (font (2, 34 * s));
    g.drawText ("CompMix", R (80, 22, 300, 44), Justification::centredLeft, false);
    g.setColour (cDim);
    g.setFont (font (1, 12 * s).withExtraKerningFactor (0.1f));
    g.drawText ("OPTICAL LEVELING AMPLIFIER", R (80, 66, 400, 18), Justification::centredLeft, false);
    if (auto* lg = logo.get())
        lg->drawWithin (g, R (1270, 38, 250, 22), RectanglePlacement::xRight | RectanglePlacement::yMid, 0.92f);
    g.setColour (Colour (0xff1c1f24)); g.fillRect (R (80, 100, 1440, 1));
    g.setColour (Colour (0xff40454e)); g.fillRect (R (80, 101, 1440, 1));

    // barre de presets / ligne d'état (même pastille)
    {
        const auto p = pill();
        g.setColour (Colour (0xff0d0f12));
        g.fillRoundedRectangle (p, p.getHeight() * 0.5f);
        recessed (g, p, p.getHeight() * 0.5f, s);
        const float a = 1.0f - statusAlpha;
        g.setFont (font (1, 22 * s));
        if (a > 0.01f)
        {
            g.setColour (cTextHi.withAlpha (a));
            const String name = proc.presetName + (proc.presetDirty.load() ? " *" : "");
            g.drawFittedText (name, p.reduced (34 * s, 0).toNearestInt(), Justification::centred, 1, 0.8f);
            for (int side = 0; side < 2; ++side)
            {
                const auto r = side == 0 ? pillPrev() : pillNext();
                const bool hl = hoverZone == (side == 0 ? 1 : 2);
                Path t;
                const float cx = r.getCentreX() + (side == 0 ? 3.0f : -3.0f) * s, cy = r.getCentreY(), h = 5.5f * s;
                if (side == 0) t.addTriangle (cx + h * 0.6f, cy - h, cx + h * 0.6f, cy + h, cx - h * 0.8f, cy);
                else           t.addTriangle (cx - h * 0.6f, cy - h, cx - h * 0.6f, cy + h, cx + h * 0.8f, cy);
                g.setColour ((hl ? Colours::white : cText.withAlpha (0.6f)).withMultipliedAlpha (a));
                g.fillPath (t);
            }
        }
        if (statusAlpha > 0.01f)
        {
            g.setColour (cAccent.brighter (0.3f).withAlpha (statusAlpha));
            nhstatus::draw (g, status, p.reduced (p.getHeight() * 0.5f, 0), Justification::centred);   // chiffres à chasse fixe
        }
    }

    // graduations et noms des potards
    paintScale (g, { 270 * s, 260 * s }, 92, true);
    paintScale (g, { 1330 * s, 260 * s }, 92, true);
    for (auto x : { 470.0f, 560.0f, 1040.0f, 1130.0f }) paintScale (g, { x * s, 420 * s }, 30, false);
    g.setColour (cText);
    g.setFont (font (2, 15 * s).withExtraKerningFactor (0.06f));
    g.drawText ("GAIN", R (170, 396, 200, 20), Justification::centred, false);
    g.drawText ("PEAK REDUCTION", R (1230, 396, 200, 20), Justification::centred, false);
    g.setFont (font (2, 12 * s).withExtraKerningFactor (0.06f));
    g.drawText ("SC HPF", R (420, 468, 100, 16), Justification::centred, false);
    g.drawText ("HF", R (510, 468, 100, 16), Justification::centred, false);
    g.drawText ("MIX", R (990, 468, 100, 16), Justification::centred, false);
    g.drawText ("OUTPUT", R (1080, 468, 100, 16), Justification::centred, false);

    paintVu (g);
    paintSeg (g, 690, 400, { "COMP", "LIMIT" }, proc.pLimit->load() > 0.5f ? 1 : 0, "MODE", 64);
    paintSeg (g, 910, 400, { "GR", "+4", "+10" }, proc.meterMode.load(), "METER", 54);

    // colonne gauche : POWER + suréchantillonnage ; droite : MULTI
    paintLed (g, { 112 * s, 170 * s }, powerLed);
    paintLed (g, { 1488 * s, 170 * s }, multiLed);
    g.setColour (cText);
    g.setFont (font (2, 11 * s).withExtraKerningFactor (0.06f));
    g.drawText ("POWER", R (62, 190, 100, 16), Justification::centred, false);
    g.drawText ("MULTI", R (1438, 190, 100, 16), Justification::centred, false);
    g.setColour (cDim);
    g.setFont (font (2, 10 * s).withExtraKerningFactor (0.06f));
    g.drawText ("OVERSAMPLE", R (52, 384, 120, 14), Justification::centred, false);
    g.drawText ("BANDS", R (1428, 384, 120, 14), Justification::centred, false);
    paintButton (g, osRect(), "4x OS", proc.pOs->load() > 0.5f);
    paintButton (g, multiRect(), "MULTI", shownMulti);
}

void CompMixEditor::paintBandPanel (Graphics& g)
{
    const float s = sc();
    const int b = proc.selectedBand.load();
    const auto panel = R (60, 928, 1480, 108);
    raisedShadow (g, panel, 10 * s, s, 5.0f);
    g.setGradientFill (diag (panel, Colour (0xff23262c), Colour (0xff191b1f)));
    g.fillRoundedRectangle (panel, 10 * s);
    raisedEdge (g, panel, 10 * s, s);
    static const char* names[4] = { "LOW", "LOW MID", "HIGH MID", "HIGH" };
    const auto xo = proc.crossovers();
    const double lo = b == 0 ? 20.0 : xo[(size_t) b - 1], hi = b == 3 ? 20000.0 : xo[(size_t) b];
    g.setColour (cAccent);
    g.setFont (font (2, 18 * s));
    g.drawText (names[b], R (90, 950, 200, 26), Justification::centredLeft, false);
    g.setColour (cDim);
    g.setFont (font (1, 12 * s));
    g.drawText (hzStr (lo) + " - " + hzStr (hi), R (90, 976, 220, 18), Justification::centredLeft, false);
    g.setFont (font (1, 11 * s));
    g.drawText ("-" + String (display.bandGr[b], 1) + " dB", R (90, 996, 220, 18), Justification::centredLeft, false);
    for (auto x : { 420.0f, 570.0f, 720.0f }) paintScale (g, { x * s, 974 * s }, 24, false);
    g.setColour (cText);
    g.setFont (font (2, 12 * s).withExtraKerningFactor (0.06f));
    g.drawText ("PEAK RED.", R (370, 1012, 100, 16), Justification::centred, false);
    g.drawText ("GAIN", R (520, 1012, 100, 16), Justification::centred, false);
    g.drawText ("MIX", R (670, 1012, 100, 16), Justification::centred, false);
    paintSeg (g, 960, 978, { "COMP", "LIMIT" }, proc.band[b].limit->load() > 0.5f ? 1 : 0, "MODE", 60);
    paintButton (g, soloRect(), "SOLO", proc.band[b].solo->load() > 0.5f);
    paintButton (g, bypassRect(), "BYPASS", proc.band[b].bypass->load() > 0.5f);
    paintSeg (g, 1400, 978, { "MIN", "LIN" }, (int) proc.pPhase->load(), "PHASE", 56);
}

void CompMixEditor::paint (Graphics& g)
{
    lastPaint = nowS(); pendingSince = 0;
    g.fillAll (Colour (0xff15171a));
    paintRack (g);
    if (shownMulti)
    {
        const float s = sc();
        const auto area = R (0, 500, 1600, 560);
        g.setColour (Colour (0xff181a1e));
        g.fillRect (area);
        paintLight (g, area);
        g.setColour (Colour (0xff0a0b0d));
        g.fillRect (R (0, 498, 1600, 3));
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillRect (R (0, 501, 1600, 1));
        ignoreUnused (s);
        paintBandPanel (g);
    }
}

//------------------------------------------------------------------ souris
void CompMixEditor::mouseMove (const MouseEvent& e)
{
    const int z = pillPrev().contains (e.position) ? 1 : pillNext().contains (e.position) ? 2 : 0;
    if (z != hoverZone) { hoverZone = z; repaint (pill().expanded (4).toNearestInt()); }
}

void CompMixEditor::toggleParam (const char* id)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
        proc.presetDirty = true;
    }
}

void CompMixEditor::mouseDown (const MouseEvent& e)
{
    const auto p = e.position;
    if (e.mods.isPopupMenu()) { showMainMenu(); return; }
    if (pill().contains (p))
    {
        if (statusAlpha > 0.05f) { statusTime = -10.0; return; }
        if (pillPrev().contains (p)) prevNextPreset (-1);
        else if (pillNext().contains (p)) prevNextPreset (1);
        else
        {
            PopupMenu m; m.setLookAndFeel (&menuLnf);
            CmMenu::addHeader (m, fonts, CmMenu::icoPreset, cAccent, "Presets", proc.presetName);
            const auto& fp = CompMixProcessor::factoryPresets();
            for (int i = 0; i < (int) fp.size(); ++i)
                m.addItem (i + 1, fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
            m.addSeparator();
            m.addItem (900, "Save preset...");
            m.addItem (901, "Load preset...");
            m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (pill().toNearestInt())), [this] (int r)
            {
                if (r >= 1 && r < 900) proc.loadFactoryPreset (r - 1);
                else if (r == 900) savePreset();
                else if (r == 901) loadPreset();
                repaint();
            });
        }
        return;
    }
    if (powerRect().contains (p)) { toggleParam ("power"); return; }
    if (osRect().contains (p)) { toggleParam ("os"); return; }
    if (multiRect().contains (p) || R (1460, 150, 56, 66).contains (p)) { toggleParam ("multi"); return; }
    for (int i = 0; i < 2; ++i)
        if (segRect (690, 400, 2, 64, i).contains (p))
        {
            if (auto* pr = proc.apvts.getParameter ("limit")) { pr->beginChangeGesture(); pr->setValueNotifyingHost ((float) i); pr->endChangeGesture(); }
            proc.presetDirty = true; repaint(); return;
        }
    for (int i = 0; i < 3; ++i)
        if (segRect (910, 400, 3, 54, i).contains (p)) { proc.meterMode = i; repaint(); return; }
    if (shownMulti)
    {
        const int b = proc.selectedBand.load();
        for (int i = 0; i < 2; ++i)
            if (segRect (960, 978, 2, 60, i).contains (p))
            {
                proc.setParam (CompMixProcessor::bandId (b, "limit"), (float) i); proc.presetDirty = true; repaint(); return;
            }
        for (int i = 0; i < 2; ++i)
            if (segRect (1400, 978, 2, 56, i).contains (p))
            {
                proc.setParam ("phase", (float) i); proc.presetDirty = true; repaint(); return;
            }
        if (soloRect().contains (p))   { toggleParam (CompMixProcessor::bandId (b, "solo").toRawUTF8()); repaint(); return; }
        if (bypassRect().contains (p)) { toggleParam (CompMixProcessor::bandId (b, "bypass").toRawUTF8()); repaint(); return; }
    }
}

void CompMixEditor::selectBand (int b)
{
    b = jlimit (0, CompMixProcessor::kBands - 1, b);
    proc.selectedBand = b;
    auto& ap = proc.apvts;
    bandPr.attach   (ap.getParameter (CompMixProcessor::bandId (b, "pr")));
    bandGain.attach (ap.getParameter (CompMixProcessor::bandId (b, "gain")));
    bandMix.attach  (ap.getParameter (CompMixProcessor::bandId (b, "mix")));
    repaint();
}

void CompMixEditor::prevNextPreset (int dir)
{
    const int n = (int) CompMixProcessor::factoryPresets().size();
    const int cur = proc.currentPreset.load();
    proc.loadFactoryPreset (((cur < 0 ? 0 : cur) + dir + n) % n);
    repaint();
}

static File presetFolder()
{
    auto f = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Nine Hands DSP").getChildFile ("CompMix");
    f.createDirectory();
    return f;
}

void CompMixEditor::savePreset()
{
    chooser = std::make_unique<FileChooser> ("Save CompMix preset", presetFolder().getChildFile (proc.presetName + ".compmix"), "*.compmix");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == File()) return;
        f = f.withFileExtension ("compmix");
        if (auto xml = proc.savePresetTree().createXml()) xml->writeTo (f);
        proc.presetName = f.getFileNameWithoutExtension();
        proc.presetDirty = false; proc.currentPreset = -1;
        repaint();
    });
}

void CompMixEditor::loadPreset()
{
    chooser = std::make_unique<FileChooser> ("Load CompMix preset", presetFolder(), "*.compmix");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        if (auto xml = XmlDocument::parse (f))
            proc.loadPresetTree (ValueTree::fromXml (*xml), f.getFileNameWithoutExtension());
        repaint();
    });
}

void CompMixEditor::showStatus (const String& s) { status = s; statusTime = nowS(); }

//------------------------------------------------------------------ menus (toujours ouverts là où on clique)
void CompMixEditor::showParamMidiMenu (RangedAudioParameter* p)
{
    auto* wp = dynamic_cast<AudioProcessorParameterWithID*> (p);
    if (wp == nullptr) return;
    const int pi = proc.paramIndexOf (wp->paramID);
    if (pi < 0) return;
    const int cc = proc.ccForParam (pi);
    const String name = p->getName (40);
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    CmMenu::addHeader (m, fonts, CmMenu::icoMidi, cAccent, name, cc >= 0 ? "MIDI: CC " + String (cc) : String ("MIDI: not assigned"));
    m.addItem (1, "MIDI Learn: " + name, true, proc.learnParam.load() == pi);
    m.addItem (2, "Clear MIDI: " + name, cc >= 0);
    m.addItem (3, "Cancel MIDI learn", proc.learnParam.load() >= 0);
    m.showMenuAsync (PopupMenu::Options().withMousePosition(), [this, pi] (int r)
    {
        if (r == 1) proc.learnParam = pi;
        else if (r == 2) proc.clearMidiFor (pi);
        else if (r == 3) proc.learnParam = -1;
    });
}

PopupMenu CompMixEditor::buildContextMenu()
{
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    CmMenu::addHeader (m, fonts, CmMenu::icoEq, cAccent, "CompMix", "Optical compressor  v" + String (JucePlugin_VersionString));
    PopupMenu fact, settings, phase, meter, midi, size, gl;
    const auto& fp = CompMixProcessor::factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i) fact.addItem (1 + i, fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
    m.addSubMenu ("Factory presets", fact);
    m.addItem (90, "Load user preset...");
    m.addItem (91, "Save user preset...");
    m.addSeparator();
    settings.addItem (100, "Oversampling 4x", true, proc.pOs->load() > 0.5f);
    settings.addItem (101, "Multiband", true, proc.pMulti->load() > 0.5f);
    phase.addItem (110, "Minimum phase (no latency)", true, (int) proc.pPhase->load() == 0);
    phase.addItem (111, "Linear phase", true, (int) proc.pPhase->load() == 1);
    settings.addSubMenu ("Crossover phase", phase);
    static const char* mt[3] = { "Gain reduction", "Output +4", "Output +10" };
    for (int i = 0; i < 3; ++i) meter.addItem (120 + i, mt[i], true, proc.meterMode.load() == i);
    settings.addSubMenu ("Meter", meter);
    m.addSubMenu ("Settings", settings);
    m.addSeparator();
    midi.addSectionHeader ("MIDI LEARN");
    const char* ids[] = { "gain", "peak", "limit", "hf", "hpf", "mix", "output", "power", "multi" };
    for (int i = 0; i < (int) (sizeof (ids) / sizeof (ids[0])); ++i)
    {
        const int pi = proc.paramIndexOf (ids[i]);
        const int cc = proc.ccForParam (pi);
        midi.addItem (200 + i, "Learn: " + proc.getParameters()[pi]->getName (40) + (cc >= 0 ? "  (CC " + String (cc) + ")" : String ("  (not assigned)")), true, proc.learnParam.load() == pi);
    }
    midi.addSeparator();
    midi.addItem (250, "Cancel MIDI learn", proc.learnParam.load() >= 0);
    midi.addItem (251, "Clear all MIDI assignments");
    m.addSubMenu ("MIDI", midi);
    m.addSeparator();
    static const char* sz[3] = { "60 %", "75 %", "100 %" };
    const int defSz = nhsize::defaultIndex ("CompMix", 3);
    const int cur = nhsize::openIndex ("CompMix", proc.uiSizeIdx.load(), 3);
    PopupMenu defSizes;
    for (int i = 0; i < 3; ++i)
    {
        size.addItem (130 + i, String (sz[i]) + (i == defSz ? "  (default)" : ""), true, cur == i);
        defSizes.addItem (nhsize::idDefault + i, sz[i], true, i == defSz);
    }
    size.addSeparator();
    size.addSubMenu ("Default size", defSizes);     // taille des nouvelles fenêtres, commune à toutes les instances
    m.addSubMenu ("Plugin size", size);
    for (int i = 0; i < 4; ++i) gl.addItem (140 + i, "Glow " + String ((i + 1) * 25) + " %" + (i == 3 ? "  (default)" : ""), true, proc.glowIdx.load() == i);
    m.addSubMenu ("Glow intensity", gl);
    return m;
}

void CompMixEditor::showMainMenu()
{
    buildContextMenu().showMenuAsync (PopupMenu::Options().withMousePosition(), [this] (int r) { handleMainMenu (r); });
}

void CompMixEditor::handleMainMenu (int r)
{
    const char* ids[] = { "gain", "peak", "limit", "hf", "hpf", "mix", "output", "power", "multi" };
    if (r >= 1 && r < 90) proc.loadFactoryPreset (r - 1);
    else if (r == 90) loadPreset();
    else if (r == 91) savePreset();
    else if (r == 100) toggleParam ("os");
    else if (r == 101) toggleParam ("multi");
    else if (r == 110 || r == 111) proc.setParam ("phase", (float) (r - 110));
    else if (r >= 120 && r < 123) proc.meterMode = r - 120;
    else if (r >= 200 && r < 209) proc.learnParam = proc.paramIndexOf (ids[r - 200]);
    else if (r == 250) proc.learnParam = -1;
    else if (r == 251) { for (auto& x : proc.ccMap) x = -1; proc.learnParam = -1; }
    else if (r >= 130 && r < 133) { proc.uiSizeIdx = r - 130; setScaleIndex (r - 130); }
    else if (r >= nhsize::idDefault && r < nhsize::idDefault + 3) { nhsize::setDefaultIndex ("CompMix", r - nhsize::idDefault); proc.uiSizeIdx = -1; setScaleIndex (r - nhsize::idDefault); }
    else if (r >= 140 && r < 144) { proc.glowIdx = r - 140; showStatus ("GLOW  " + String ((r - 139) * 25) + " %"); }
    repaint();
}

//------------------------------------------------------------------ anti-gel v2
void CompMixEditor::useSoftwareRenderer()
{
    auto* peer = getPeer();
    if ((void*) peer != lastPeer) { lastPeer = (void*) peer; repaint(); }
    lastRendererCheck = nowS();
   #if JUCE_WINDOWS
    if (peer != nullptr)
    {
        int sw = peer->getAvailableRenderingEngines().indexOf ("Software Renderer");
        if (sw < 0) sw = 0;
        if (peer->getCurrentRenderingEngine() != sw) peer->setCurrentRenderingEngine (sw);
    }
   #endif
}

void CompMixEditor::trackHostWindow()
{
    if (auto* peer = getPeer())
    {
        void* handle = peer->getNativeHandle();
        const float H = heightFor (shownMulti);
        if (handle != nullptr && ! hostLock.isAttachedTo (handle))
        {
            Component::SafePointer<Component> top (&peer->getComponent());
            hostLock.attach (handle, [top] { return top != nullptr ? top->getWidth() : 0; });
            hostLock.setMinimumSize ((int) std::round (kRefW * kDefaultScale), (int) std::round (H * kDefaultScale));
            hostLock.setMaximumSize ((int) std::round (kRefW * kMaxScale), (int) std::round (H * kMaxScale));
            hostLock.enforceNow();
        }
        if (getWidth() < (int) (kRefW * kDefaultScale) - 2) hostLock.enforceNow();
    }
    else hostLock.detach();
}

void CompMixEditor::parentHierarchyChanged() { useSoftwareRenderer(); trackHostWindow(); }
void CompMixEditor::visibilityChanged()      { useSoftwareRenderer(); if (isShowing()) repaint(); }

void CompMixEditor::askRepaint (Rectangle<int> r)
{
    if (pendingSince <= 0.0) pendingSince = nowS();
    repaint (r);
}

//------------------------------------------------------------------ 30 Hz
void CompMixEditor::timerCallback()
{
    const double t = nowS();
    if ((void*) getPeer() != lastPeer || t - lastRendererCheck > 1.0) { useSoftwareRenderer(); trackHostWindow(); }
    if (pendingSince > 0.0 && t - pendingSince > 1.5 && isShowing())                 // chien de garde
    {
        lastPeer = nullptr; useSoftwareRenderer(); repaint(); pendingSince = 0.0;
    }

    // mode multibande : la fenêtre se dédouble en hauteur
    const bool multi = proc.pMulti->load() > 0.5f;
    if (multi != shownMulti)
    {
        shownMulti = multi;
        display.setVisible (multi);
        for (auto* k : { &bandPr, &bandGain, &bandMix }) k->setVisible (multi);
        applySize (sc());
        repaint();
    }

    // réglages qui bougent (souris, automation, MIDI) -> ligne d'état
    auto& params = proc.getParameters();
    bool facadeChanged = false;
    const String nhStatus0 = status; const double nhStatusT0 = statusTime; const bool nhDirty0 = proc.presetDirty.load(); int nhChanged = 0;
    for (int i = 0; i < params.size() && i < (int) lastParamValues.size(); ++i)
    {
        const float v = params[i]->getValue();
        if (std::abs (v - lastParamValues[(size_t) i]) > 0.0005f)
        {
            lastParamValues[(size_t) i] = v; ++nhChanged;
            showStatus (params[i]->getName (40).toUpperCase() + "   " + params[i]->getCurrentValueAsText());
            facadeChanged = true;
        }
    }
    if (nhChanged > 2)   // changement de preset (flèches, menu, A / B, MIDI) : le nom du preset, pas un réglage, ni étoile « modifié »
    {
        proc.presetDirty = nhDirty0;
        if (nowS () - nhStatusT0 < 0.15) { status = nhStatus0; statusTime = nhStatusT0; }   // message voulu juste avant (A / B…)
        else statusTime = -10.0;
    }
    if (facadeChanged) repaint();
    if (proc.meterMode.load() != lastMeter || proc.glowIdx.load() != lastGlow || proc.selectedBand.load() != lastBand)
    {
        lastMeter = proc.meterMode.load(); lastGlow = proc.glowIdx.load();
        if (proc.selectedBand.load() != lastBand) { lastBand = proc.selectedBand.load(); selectBand (lastBand); }
        repaint();
    }

    // MIDI Learn
    const int lp = proc.learnParam.load();
    if (lp >= 0) showStatus ("MIDI LEARN  " + params[lp]->getName (40));
    const int ll = proc.lastLearnedCc.exchange (-1);
    if (ll >= 0)
    {
        const int pi = proc.ccMap[ll].load();
        if (pi >= 0) showStatus ("CC " + String (ll) + "  " + params[pi]->getName (40));
    }

    // VU : ballistique 300 ms
    {
        float target;
        const int mm = proc.meterMode.load();
        if (mm == 0) target = -proc.grDb.load();
        else
        {
            const float lvl = Decibels::gainToDecibels (proc.outRms.load(), -60.0f);
            target = lvl + (mm == 1 ? 18.0f : 12.0f);
        }
        if (proc.pPower->load() < 0.5f && mm == 0) target = 0.0f;
        vuDb += (target - vuDb) * 0.30f;
        if (std::abs (vuDb - drawnVu) > 0.02f) { drawnVu = vuDb; askRepaint (vuRect().expanded (4).toNearestInt()); }
    }

    // fondus : ligne d'état, voyants
    const float target = (t - statusTime < 2.5) ? 1.0f : 0.0f;
    const float na = target > statusAlpha ? jmin (target, statusAlpha + 0.28f) : jmax (target, statusAlpha - 0.11f);   // immobile une fois arrivé (sinon 100 / 89 % à chaque image = scintillement)
    if (std::abs (na - statusAlpha) > 0.001f || (na > 0.0f && status != lastStatusDrawn)) { statusAlpha = na; lastStatusDrawn = status; askRepaint (pill().expanded (4).toNearestInt()); }
    const bool pw = proc.pPower->load() > 0.5f;
    const float pl = pw ? jmin (1.0f, powerLed + 0.45f) : jmax (0.0f, powerLed - 0.28f);
    if (std::abs (pl - powerLed) > 0.001f) { powerLed = pl; askRepaint (R (60, 120, 104, 100).toNearestInt()); askRepaint (vuRect().expanded (4).toNearestInt()); }
    const float ml = multi ? jmin (1.0f, multiLed + 0.45f) : jmax (0.0f, multiLed - 0.28f);
    if (std::abs (ml - multiLed) > 0.001f) { multiLed = ml; askRepaint (R (1436, 120, 104, 100).toNearestInt()); }

    if (shownMulti)
    {
        display.update();
        askRepaint (R (60, 940, 300, 90).toNearestInt());
    }
    for (auto* k : { &gainKnob, &peakKnob, &hpfKnob, &hfKnob, &mixKnob, &outKnob, &bandPr, &bandGain, &bandMix }) k->tick();
    pills.update();
}
