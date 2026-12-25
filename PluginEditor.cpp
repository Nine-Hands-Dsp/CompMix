#include "PluginEditor.h"
#include "NineHandsStatusText.h"
#include "BinaryData.h"

using namespace juce;
using namespace CmUi;
using CmMenu::fnt;
namespace M = CompMix;
namespace G = CompMixGraph;

//==============================================================================
//  Couleurs du design (jauges et écrans ambre #FFCC61)
//==============================================================================
namespace
{
    const Colour cAmber (0xffffcc61), cWhite (0xffeef1f5), cGrey (0xff9b9da0), cDim (0xff6c6e73),
                 cGrid (0xff141416), cGridMajor (0xff232427), cBack (0xff202125);
    constexpr float kGraphY = 1080.0f;                       // l'écran Graph commence sous la façade
    const char* const kKnobIds[6] = { "gain", "peak", "hpf", "hf", "mix", "output" };
    const char* const kGraphIds[3] = { "pr", "gain", "mix" };
    const char* const kBandNames[4] = { "LOW", "LOW MID", "HIGH MID", "HIGH" };

    double nowS() { return Time::getMillisecondCounterHiRes() * 0.001; }

    String hzStr (double f)
    {
        if (f >= 1000.0) return String (f / 1000.0, f >= 10000.0 ? 1 : 1) + " kHz";
        return String ((int) std::round (f)) + " Hz";
    }

    float vuToAngle (float vu)            // -20 .. +3 VU -> degrés (repères du design)
    {
        constexpr int n = (int) (sizeof (M::kVuTicks) / sizeof (M::kVuTicks[0]));
        if (vu <= M::kVuTicks[0].vu)     return M::kVuTicks[0].angleDeg;
        if (vu >= M::kVuTicks[n - 1].vu) return M::kVuTicks[n - 1].angleDeg;
        for (int i = 1; i < n; ++i)
            if (vu <= M::kVuTicks[i].vu)
                return jmap (vu, M::kVuTicks[i - 1].vu, M::kVuTicks[i].vu, M::kVuTicks[i - 1].angleDeg, M::kVuTicks[i].angleDeg);
        return M::kVuTicks[n - 1].angleDeg;
    }

    Rectangle<float> buttonFace (float faceX, float faceY) { return { faceX - 3.0f, faceY - 3.0f, 139.0f, 66.0f }; }
}

//==============================================================================
//  Analyseur
//==============================================================================
Analyzer::Analyzer()
{
    freqs.resize (kPts);
    for (int i = 0; i < kPts; ++i) freqs[(size_t) i] = (float) (20.0 * std::pow (1000.0, (double) i / (kPts - 1)));
    ring.assign (kFftSize, 0.0f); preRing.assign (kFftSize, 0.0f); fftBuf.assign (kFftSize * 2, 0.0f); scratch.assign (4096, 0.0f);
    spec.assign (kPts, -120.0f); preSpec.assign (kPts, -120.0f);
}

void Analyzer::pull (CompMixProcessor& p)
{
    for (;;)
    {
        const int got = p.postFifo.pull (scratch.data(), (int) scratch.size());
        if (got <= 0) break;
        for (int i = 0; i < got; ++i) { ring[(size_t) ringPos] = scratch[(size_t) i]; ringPos = (ringPos + 1) % kFftSize; }
    }
    for (;;)
    {
        const int got = p.preFifo.pull (scratch.data(), (int) scratch.size());
        if (got <= 0) break;
        for (int i = 0; i < got; ++i) { preRing[(size_t) preRingPos] = scratch[(size_t) i]; preRingPos = (preRingPos + 1) % kFftSize; }
    }
    for (int b = 0; b < CompMixProcessor::kBands; ++b)
    {
        const float t = p.bandGrDb[b].load();
        bandGr[b] += (t - bandGr[b]) * (t > bandGr[b] ? 0.6f : 0.25f);
    }
}

void Analyzer::compute (double fs)
{
    spectrum (ring, ringPos, spec, fs);
    spectrum (preRing, preRingPos, preSpec, fs);
}

void Analyzer::spectrum (const std::vector<float>& r, int pos, std::vector<float>& outSpec, double fs)
{
    for (int i = 0; i < kFftSize; ++i) fftBuf[(size_t) i] = r[(size_t) ((pos + i) % kFftSize)];
    std::fill (fftBuf.begin() + kFftSize, fftBuf.end(), 0.0f);
    window.multiplyWithWindowingTable (fftBuf.data(), (size_t) kFftSize);
    fft.performFrequencyOnlyForwardTransform (fftBuf.data(), true);
    const double binHz = fs / kFftSize;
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
        auto& o = outSpec[(size_t) i];
        o += (db - o) * (db > o ? 0.6f : 0.16f);
    }
}

//==============================================================================
//  Fenêtre
//==============================================================================
CompMixEditor::CompMixEditor (CompMixProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    fonts.reg  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize);
    fonts.med  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    fonts.bold = Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    orbReg  = Typeface::createSystemTypefaceFor (CompMixDesignData::OrbitronRegular_ttf, CompMixDesignData::OrbitronRegular_ttfSize);
    orbMed  = Typeface::createSystemTypefaceFor (CompMixDesignData::OrbitronMedium_ttf, CompMixDesignData::OrbitronMedium_ttfSize);
    orbBold = Typeface::createSystemTypefaceFor (CompMixDesignData::OrbitronBold_ttf, CompMixDesignData::OrbitronBold_ttfSize);
    menuLnf.f = fonts;

    setOpaque (true);
    shownMulti = proc.pMulti->load() > 0.5f;
    for (auto* prm : proc.getParameters()) lastParamValues.push_back (prm->getValue());
    powerLed = proc.pPower->load() > 0.5f ? 1.0f : 0.0f;
    multiLed = shownMulti ? 1.0f : 0.0f;
    lastName = proc.presetName; lastDirty = proc.presetDirty.load();
    lastPresetSerial = proc.presetSerial.load();

    setResizable (true, true);
    const int idx = nhsize::openIndex ("CompMix", proc.uiSizeIdx.load(), 3);   // taille de l'instance, sinon taille par défaut choisie
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);

    // images : jeu partagé s'il existe, sinon la façade seule tout de suite, le reste en fond
    if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) lastPf = (float) d->scale;
    wantedF = u() * lastPf;
    skin = CmSkin::shared();
    if (skin == nullptr) skin = CmSkin::build (wantedF, true);
    builder.request (wantedF);
    startTimerHz (30);
}

CompMixEditor::~CompMixEditor()
{
    stopTimer();
    PopupMenu::dismissAllActiveMenus();
    builder.stop();
    hostLock.detach();
}

Font CompMixEditor::font (int w, float h) const { return fnt (w == 0 ? orbReg : w == 1 ? orbMed : orbBold, h); }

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

int CompMixEditor::scaleWidth (int idx)
{
    static const float k[3] = { 0.6f, 0.75f, 1.0f };
    return (int) std::round (kRefW * k[jlimit (0, 2, idx)]);
}

void CompMixEditor::setScaleIndex (int idx)
{
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);
}

void CompMixEditor::resized() { resizeSettle = 4; }      // jamais de setSize ici ; le timer reconstruit les images

//==============================================================================
//  Repères
//==============================================================================
Rectangle<float> CompMixEditor::presetRect() const { return D ((float) M::kPresetScreen.x, (float) M::kPresetScreen.y, (float) M::kPresetScreen.w, (float) M::kPresetScreen.h); }
Rectangle<float> CompMixEditor::vuArea() const     { return D ((float) M::kVuBase.x, (float) M::kVuBase.y, (float) M::kVuBase.w, (float) M::kVuBase.h); }

Rectangle<float> CompMixEditor::bigDisplay() const
{
    const auto& s = G::kScreens[0];
    return D (s.x + s.dispX, kGraphY + s.y + s.dispY, s.dispW, s.dispH);
}

Rectangle<float> CompMixEditor::smallDisplay() const
{
    const auto& s = G::kScreens[1];
    return D (s.x + s.dispX, kGraphY + s.y + s.dispY, s.dispW, s.dispH);
}

Rectangle<int> CompMixEditor::knobArea (Hit h) const
{
    if (h.kind == kKnob)      { const auto& k = M::kKnobs[h.index]; return D ((float) k.gaugeX, (float) k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame).expanded (2).toNearestInt(); }
    if (h.kind == kGraphKnob) { const auto& k = G::kKnobs[h.index]; return D ((float) k.gaugeX, kGraphY + k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame).expanded (2).toNearestInt(); }
    return {};
}

Rectangle<int> CompMixEditor::buttonArea (Hit h) const
{
    if (h.kind == kButton)      { const auto& b = M::kButtons[h.index]; return D ((float) b.x, (float) b.y, (float) b.w, (float) b.h).expanded (2).toNearestInt(); }
    if (h.kind == kGraphButton) { const auto& b = G::kButtons[h.index]; return D ((float) b.x, kGraphY + b.y, (float) b.w, (float) b.h).expanded (2).toNearestInt(); }
    return {};
}

CompMixEditor::Hit CompMixEditor::hitAt (Point<float> p) const
{
    const auto d = toDesign (p);
    if (d.y < kGraphY)
    {
        for (int i = 0; i < 6; ++i)
            if (d.getDistanceFrom ({ M::kKnobs[i].cx, M::kKnobs[i].cy }) <= M::kKnobs[i].spriteSize * 0.56f) return { kKnob, i };
        for (int i = 0; i < 7; ++i)
            if (buttonFace (M::kButtons[i].faceX, M::kButtons[i].faceY).contains (d)) return { kButton, i };
        for (int i = 0; i < 2; ++i)
        {
            const auto& l = M::kLeds[i];
            if (Rectangle<float> ((float) l.x - 40.0f, (float) l.y - 30.0f, (float) l.w + 80.0f, (float) l.h + 110.0f).contains (d)) return { kLed, i };
        }
        const auto& ps = M::kPresetScreen;
        if (Rectangle<float> ((float) ps.x, (float) ps.y, (float) ps.w, (float) ps.h).contains (d))
        {
            if (d.x < ps.x + 90.0f) return { kPresetPrev, 0 };
            if (d.x > ps.x + ps.w - 90.0f) return { kPresetNext, 0 };
            return { kPresetName, 0 };
        }
        return {};
    }
    if (! shownMulti) return {};
    const Point<float> g (d.x, d.y - kGraphY);
    for (int i = 0; i < 3; ++i)
        if (g.getDistanceFrom ({ G::kKnobs[i].cx, G::kKnobs[i].cy }) <= G::kKnobs[i].spriteSize * 0.62f) return { kGraphKnob, i };
    for (int i = 0; i < 4; ++i)
        if (buttonFace (G::kButtons[i].faceX, G::kButtons[i].faceY).contains (g)) return { kGraphButton, i };
    if (bigDisplay().contains (p)) return { kGraphScreen, 0 };
    const auto& ss = G::kScreens[1];
    if (Rectangle<float> ((float) ss.x, (float) ss.y, (float) ss.w, (float) ss.h).contains (g)) return { kSmallScreen, 0 };
    return {};
}

String CompMixEditor::knobParamId (Hit h) const
{
    if (h.kind == kKnob) return kKnobIds[h.index];
    if (h.kind == kGraphKnob) return CompMixProcessor::bandId (proc.selectedBand.load(), kGraphIds[h.index]);
    if (h.kind == kButton)
    {
        if (h.index <= 1) return "limit";
        if (h.index == 5) return "multi";
        if (h.index == 6) return "os";
    }
    if (h.kind == kGraphButton) return h.index <= 1 ? CompMixProcessor::bandId (proc.selectedBand.load(), "limit") : String ("phase");
    if (h.kind == kLed) return h.index == 0 ? "power" : "multi";
    return {};
}

RangedAudioParameter* CompMixEditor::paramFor (Hit h) const
{
    const auto id = knobParamId (h);
    return id.isEmpty() ? nullptr : proc.apvts.getParameter (id);
}

float CompMixEditor::knobValue (Hit h) const
{
    if (auto* prm = paramFor (h)) return jlimit (0.0f, 1.0f, prm->getValue());
    return 0.5f;
}

int CompMixEditor::buttonState (int i) const
{
    switch (i)
    {
        case 0: return proc.pLimit->load() < 0.5f ? 1 : 0;
        case 1: return proc.pLimit->load() > 0.5f ? 1 : 0;
        case 2: case 3: case 4: return proc.meterMode.load() == i - 2 ? 1 : 0;
        case 5: return proc.pMulti->load() > 0.5f ? 1 : 0;
        case 6: return proc.pOs->load() > 0.5f ? 1 : 0;
        default: return 0;
    }
}

int CompMixEditor::graphButtonState (int i) const
{
    const int b = proc.selectedBand.load();
    const bool lim = proc.band[b].limit->load() > 0.5f;
    const int phase = (int) proc.pPhase->load();
    switch (i)
    {
        case 0: return lim ? 0 : 1;
        case 1: return lim ? 1 : 0;
        case 2: return phase == 1 ? 1 : 0;
        case 3: return phase == 0 ? 1 : 0;
        default: return 0;
    }
}

//==============================================================================
//  Dessin
//==============================================================================
void CompMixEditor::drawSprite (Graphics& g, const Image& img, float x, float y, float w, float h, float alpha) const
{
    if (img.isNull() || alpha <= 0.001f) return;
    g.setOpacity (alpha);                                    // jamais l'opacité d'un texte en fondu dessiné avant
    if (skin != nullptr && std::abs (skin->f - u() * lastPf) < 1.0e-3f)
    {
        // image préparée à la taille physique : posée au pixel près, sans rééchantillonnage
        const float f = skin->f;
        g.drawImage (img, Rectangle<float> ((float) roundToInt (x * f) / lastPf, (float) roundToInt (y * f) / lastPf,
                                            (float) img.getWidth() / lastPf, (float) img.getHeight() / lastPf),
                     RectanglePlacement::stretchToFit);
    }
    else g.drawImage (img, D (x, y, w, h), RectanglePlacement::stretchToFit);   // pendant une reconstruction seulement
    g.setOpacity (1.0f);
}

void CompMixEditor::paint (Graphics& g)
{
    lastPaint = nowS(); pendingSince = 0;
    lastPf = jmax (0.5f, g.getInternalContext().getPhysicalPixelScaleFactor());   // lecture seule : le timer reconstruit
    g.fillAll (cBack);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    if (skin == nullptr) return;
    paintFacade (g);
    if (shownMulti) paintGraph (g);
}

void CompMixEditor::paintFacade (Graphics& g)
{
    const auto& s = *skin;
    drawSprite (g, s.panel, 0, 0, M::kDesignWidth, M::kDesignHeight);
    if (! s.complete) { paintPresetScreen (g); return; }       // images en cours de préparation : le nom du preset est déjà là

    // potards, puis jauges (piste + arc de valeur)
    for (int i = 0; i < 6; ++i)
    {
        const auto& k = M::kKnobs[i];
        const float v = knobValue ({ kKnob, i });
        const auto& frames = k.spriteSize > 300 ? s.bigFrames : s.smallFrames;
        const int fi = jlimit (0, CmSkin::kKnobFrames - 1, roundToInt (v * (CmSkin::kKnobFrames - 1)));
        if (fi < (int) frames.size()) drawSprite (g, frames[(size_t) fi], (float) k.spriteX, (float) k.spriteY, (float) k.spriteSize, (float) k.spriteSize);
        drawSprite (g, s.gaugeTrack[i], (float) k.gaugeX, (float) k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame);
        const int gi = jlimit (0, CmSkin::kGaugeFrames - 1, roundToInt (v * (CmSkin::kGaugeFrames - 1)));
        if (gi < (int) s.gaugeVals[i].size()) drawSprite (g, s.gaugeVals[i][(size_t) gi], (float) k.gaugeX, (float) k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame);
    }

    paintPresetScreen (g);

    // voyants POWER et MULTI : halo dosé par Glow, la lentille jamais
    const float lv[2] = { powerLed, multiLed };
    for (int i = 0; i < 2; ++i)
    {
        const auto& l = M::kLeds[i];
        drawSprite (g, s.ledHalo, (float) l.haloX, (float) l.haloY, (float) l.haloW, (float) l.haloH, lv[i] * glow());
        drawSprite (g, s.ledOff, (float) l.x, (float) l.y, (float) l.w, (float) l.h);
        drawSprite (g, s.ledOn, (float) l.x, (float) l.y, (float) l.w, (float) l.h, lv[i]);
    }

    // boutons (image « pressée » tant qu'on appuie)
    for (int i = 0; i < 7; ++i)
    {
        const auto& b = M::kButtons[i];
        const int on = buttonState (i);
        const bool down = pressHit.kind == kButton && pressHit.index == i && pressInside;
        drawSprite (g, s.btn[i][(down ? 2 : 0) + on], (float) b.x, (float) b.y, (float) b.w, (float) b.h);
    }

    // VU : cadran, aiguille (code), verre et logo
    drawSprite (g, s.vuBase, (float) M::kVuBase.x, (float) M::kVuBase.y, (float) M::kVuBase.w, (float) M::kVuBase.h);
    paintNeedle (g);
    drawSprite (g, s.vuOverlay, (float) M::kVuOverlay.x, (float) M::kVuOverlay.y, (float) M::kVuOverlay.w, (float) M::kVuOverlay.h);
}

void CompMixEditor::paintNeedle (Graphics& g)
{
    Graphics::ScopedSaveState ss (g);
    const float k = u();
    g.addTransform (AffineTransform::scale (k));                                            // unités du design -> fenêtre
    g.addTransform (AffineTransform::translation ((float) M::kVuBase.x, (float) M::kVuBase.y)); // repère du VU
    g.reduceClipRegion (M::kVuClipX, M::kVuClipY, M::kVuClipW, M::kVuClipH);
    if (powerLed < 0.999f)                                     // POWER coupé : cadran assombri
    {
        g.setColour (Colours::black.withAlpha (0.38f * (1.0f - powerLed)));
        g.fillRect ((float) M::kVuClipX, (float) M::kVuClipY, (float) M::kVuClipW, (float) M::kVuClipH);
    }
    const float a = degreesToRadians (vuToAngle (vuDb));
    const Point<float> pivot { M::kVuPivotX, M::kVuPivotY };
    const Point<float> dir { std::sin (a), -std::cos (a) }, nrm { std::cos (a), std::sin (a) };
    const auto tip = pivot + dir * (M::kNeedleTipRadius - M::kNeedleWidth * 0.5f);
    const Point<float> ld { 0.70710678f, 0.70710678f };          // lumière en haut à gauche : ombre vers le bas à droite
    const float perp = jmax (0.5f, ld.x * nrm.x + ld.y * nrm.y);
    const auto off = ld * (2.0f * M::kNeedleWidth / perp);
    const PathStrokeType stroke (M::kNeedleWidth, PathStrokeType::curved, PathStrokeType::rounded);
    Path shadow; shadow.startNewSubPath (pivot + off); shadow.lineTo (tip + off);
    g.setColour (Colours::black.withAlpha (0.40f));
    g.strokePath (shadow, stroke);
    Path needle; needle.startNewSubPath (pivot); needle.lineTo (tip);
    g.setColour (Colour (0xff131316));
    g.strokePath (needle, stroke);
}

void CompMixEditor::paintPresetScreen (Graphics& g)
{
    const auto& ps = M::kPresetScreen;
    drawSprite (g, skin->presetScreen, (float) ps.x, (float) ps.y, (float) ps.w, (float) ps.h);
    const auto r = presetRect();
    const float k = u();
    Graphics::ScopedSaveState ss (g);
    // flèches toujours affichées ; entre elles, la ligne d'état ou le nom du preset
    for (int side = 0; side < 2; ++side)
    {
        const bool hl = hoverHit.kind == (side == 0 ? kPresetPrev : kPresetNext);
        const float cx = r.getX() + (side == 0 ? 48.0f : (float) ps.w - 48.0f) * k, cy = r.getCentreY(), h = 11.0f * k;
        Path t;
        if (side == 0) t.addTriangle (cx + h * 0.6f, cy - h, cx + h * 0.6f, cy + h, cx - h * 0.8f, cy);
        else           t.addTriangle (cx - h * 0.6f, cy - h, cx - h * 0.6f, cy + h, cx + h * 0.8f, cy);
        g.setColour (hl ? Colours::white : cGrey.withAlpha (0.75f));
        g.fillPath (t);
    }
    g.setFont (font (1, 30.0f * k));
    if (statusOn)
    {
        g.setColour (cAmber);
        nhstatus::draw (g, status, r.reduced (95.0f * k, 0), Justification::centred);
        return;
    }
    g.setColour (cWhite);
    g.drawFittedText (proc.presetName + (proc.presetDirty.load() ? " *" : ""), r.reduced (95.0f * k, 0).toNearestInt(), Justification::centred, 1, 0.8f);
}

void CompMixEditor::paintGraph (Graphics& g)
{
    const auto& s = *skin;
    if (! s.complete) { g.setColour (Colour (0xff212226)); g.fillRect (D (0, kGraphY, 3600, 1080)); return; }
    drawSprite (g, s.graphPanel, 0, kGraphY, G::kDesignWidth, G::kDesignHeight);

    const auto& sb = G::kScreens[0];
    drawSprite (g, s.scrBigBase, (float) sb.x, kGraphY + sb.y, (float) sb.w, (float) sb.h);
    { Graphics::ScopedSaveState st (g); g.reduceClipRegion (bigDisplay().toNearestInt()); paintBigScreen (g, bigDisplay()); }
    drawSprite (g, s.scrBigGlass, (float) sb.x, kGraphY + sb.y, (float) sb.w, (float) sb.h);

    const auto& ssm = G::kScreens[1];
    drawSprite (g, s.scrSmallBase, (float) ssm.x, kGraphY + ssm.y, (float) ssm.w, (float) ssm.h);
    { Graphics::ScopedSaveState st (g); g.reduceClipRegion (smallDisplay().toNearestInt()); paintSmallScreen (g, smallDisplay()); }
    drawSprite (g, s.scrSmallGlass, (float) ssm.x, kGraphY + ssm.y, (float) ssm.w, (float) ssm.h);

    for (int i = 0; i < 3; ++i)
    {
        const auto& k = G::kKnobs[i];
        const float v = knobValue ({ kGraphKnob, i });
        const int fi = jlimit (0, CmSkin::kKnobFrames - 1, roundToInt (v * (CmSkin::kKnobFrames - 1)));
        if (fi < (int) s.k95Frames.size()) drawSprite (g, s.k95Frames[(size_t) fi], (float) k.spriteX, kGraphY + k.spriteY, (float) k.spriteSize, (float) k.spriteSize);
        drawSprite (g, s.graphTrack[i], (float) k.gaugeX, kGraphY + k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame);
        const int gi = jlimit (0, CmSkin::kGaugeFrames - 1, roundToInt (v * (CmSkin::kGaugeFrames - 1)));
        if (gi < (int) s.graphVals[i].size()) drawSprite (g, s.graphVals[i][(size_t) gi], (float) k.gaugeX, kGraphY + k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame);
    }
    for (int i = 0; i < 4; ++i)
    {
        const auto& b = G::kButtons[i];
        const int on = graphButtonState (i);
        const bool down = pressHit.kind == kGraphButton && pressHit.index == i && pressInside;
        drawSprite (g, s.graphBtn[i][(down ? 2 : 0) + on], (float) b.x, kGraphY + b.y, (float) b.w, (float) b.h);
    }
}

//------------------------------------------------------------------ grand écran : spectre, réduction de gain par bande, coupures
float CompMixEditor::xOf (double hz) const
{
    const auto p = bigDisplay().reduced (40.0f * u(), 0);
    return p.getX() + (float) (std::log (hz / 20.0) / std::log (1000.0)) * p.getWidth();
}

double CompMixEditor::hzAt (float x) const
{
    const auto p = bigDisplay().reduced (40.0f * u(), 0);
    return 20.0 * std::pow (1000.0, (double) ((x - p.getX()) / p.getWidth()));
}

float CompMixEditor::yGr (double db) const
{
    const auto p = bigDisplay();
    return p.getY() + p.getHeight() * 0.19f + (float) (-db / 6.0) * p.getHeight() * 0.145f;
}

int CompMixEditor::handleAt (Point<float> pt) const
{
    const auto xo = proc.crossovers();
    const auto p = bigDisplay();
    const float hy = p.getBottom() - p.getHeight() * 0.155f;
    for (int k = 0; k < 3; ++k)
        if (Point<float> (xOf (xo[(size_t) k]), hy).getDistanceFrom (pt) < 40.0f * u()) return k;
    for (int k = 0; k < 3; ++k)                                   // la ligne entière se saisit aussi
        if (std::abs (xOf (xo[(size_t) k]) - pt.x) < 14.0f * u() && p.contains (pt)) return k;
    return -1;
}

int CompMixEditor::bandAt (Point<float> pt) const
{
    if (! bigDisplay().contains (pt)) return -1;
    const auto xo = proc.crossovers();
    for (int k = 0; k < 3; ++k) if (pt.x < xOf (xo[(size_t) k])) return k;
    return 3;
}

void CompMixEditor::paintBigScreen (Graphics& g, Rectangle<float> p)
{
    const float k = u();
    const float bottom = p.getBottom() - p.getHeight() * 0.07f;      // ligne des fréquences
    // grille
    g.setFont (font (0, 24.0f * k));
    for (double f : { 20.0, 30.0, 50.0, 100.0, 200.0, 300.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0, 10000.0, 20000.0 })
    {
        const float X = xOf (f);
        const bool major = f == 100.0 || f == 1000.0 || f == 10000.0;
        g.setColour (major ? cGridMajor : cGrid);
        g.fillRect (Rectangle<float> (X - 1.0f * k, p.getY(), 2.0f * k, p.getHeight()));
        g.setColour (cDim);
        if (f > 20.0 && f < 20000.0)
            g.drawText (f >= 1000.0 ? String ((int) (f / 1000.0)) + "k" : String ((int) f), Rectangle<float> (X - 50 * k, bottom, 100 * k, p.getBottom() - bottom), Justification::centred, false);
    }
    for (int i = 0; i < 5; ++i)
    {
        const float Y = yGr (-6.0 * i);
        g.setColour (cGrid);
        g.fillRect (Rectangle<float> (p.getX(), Y - 1.0f * k, p.getWidth(), 2.0f * k));
        g.setColour (cDim);
        g.drawText (String (-6 * i), Rectangle<float> (p.getRight() - 110 * k, Y - 34 * k, 90 * k, 30 * k), Justification::centredRight, false);
    }
    // spectre (sortie)
    {
        // avant traitement : surface pleine ; après : trait (on voit ce que la compression retire)
        Path fill, line;
        const float y0 = yGr (0.0) + 8 * k, y1 = bottom - 6 * k;
        auto yS = [&] (float db) { return jlimit (y0, y1, y1 - (db + 100.0f) / 100.0f * (y1 - y0)); };
        for (int i = 0; i < Analyzer::kPts; ++i)
        {
            const float X = xOf (analyzer.freqs[(size_t) i]);
            const float Yp = yS (analyzer.preSpec[(size_t) i]), Y = yS (analyzer.spec[(size_t) i]);
            if (i == 0) { line.startNewSubPath (X, Y); fill.startNewSubPath (X, y1); }
            line.lineTo (X, Y); fill.lineTo (X, Yp);
        }
        fill.lineTo (xOf (analyzer.freqs.back()), y1); fill.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.075f));
        g.fillPath (fill);
        g.setColour (Colours::white.withAlpha (0.34f));
        g.strokePath (line, PathStrokeType (2.4f * k));
    }
    // bandes : réduction de gain qui descend du haut
    const auto xo = proc.crossovers();
    const float edges[5] = { p.getX(), xOf (xo[0]), xOf (xo[1]), xOf (xo[2]), p.getRight() };
    const int sel = proc.selectedBand.load();
    bool anySolo = false;
    for (int b = 0; b < 4; ++b) anySolo = anySolo || proc.band[b].solo->load() > 0.5f;
    for (int b = 0; b < 4; ++b)
    {
        const bool isSel = b == sel;
        const bool byp = proc.band[b].bypass->load() > 0.5f;
        const bool solo = proc.band[b].solo->load() > 0.5f;
        const bool muted = anySolo && ! solo;
        const float a = edges[b] + 4 * k, z = edges[b + 1] - 4 * k;
        const float top = yGr (0.0), bot = yGr (-jmin (24.0f, analyzer.bandGr[b]));
        const Colour c = byp || muted ? Colour (0xff55575c) : cAmber;
        if (isSel || b == hoverBand) { g.setColour (cAmber.withAlpha (isSel ? 0.05f : 0.025f)); g.fillRect (Rectangle<float> (a, p.getY(), z - a, p.getHeight())); }
        g.setColour (c.withAlpha ((isSel ? 0.30f : 0.15f) * (0.6f + 0.4f * glow())));
        g.fillRect (Rectangle<float>::leftTopRightBottom (a, top, z, jmax (top + 1.0f, bot)));
        g.setColour (c.withAlpha (isSel ? 1.0f : 0.7f));
        g.fillRect (Rectangle<float>::leftTopRightBottom (a, bot - (isSel ? 2.6f : 1.8f) * k, z, bot + (isSel ? 2.6f : 1.8f) * k));
        g.setFont (font (1, 30.0f * k));
        g.setColour (isSel ? cAmber : (byp || muted ? cDim : cWhite));
        g.drawText (kBandNames[b], Rectangle<float> (a, p.getY() + 18 * k, z - a, 36 * k), Justification::centred, false);
        g.setFont (font (0, 24.0f * k));
        g.setColour (solo ? cWhite : cGrey);
        const String st = byp ? String ("BYPASS") : muted ? String ("MUTED") : (solo ? String ("SOLO   ") : String()) + String (-analyzer.bandGr[b], 1) + " dB";
        g.drawText (st, Rectangle<float> (a, p.getY() + 60 * k, z - a, 30 * k), Justification::centred, false);
        const float pr = proc.band[b].pr->load();
        if (std::abs (pr) > 0.05f && ! byp && ! muted)            // décalage de PEAK RED. de la bande (glisser verticalement)
        {
            g.setColour (cDim);
            g.drawText ("Peak " + String (pr > 0 ? "+" : "") + String (pr, 1) + " dB", Rectangle<float> (a, p.getY() + 94 * k, z - a, 28 * k), Justification::centred, false);
        }
    }
    // coupures (glissables)
    const float hy = p.getBottom() - p.getHeight() * 0.155f;
    for (int i = 0; i < 3; ++i)
    {
        const float X = edges[i + 1];
        const bool hl = hoverHandle == i || dragHandle == i;
        g.setColour (cAmber.withAlpha (hl ? 1.0f : 0.75f));
        g.fillRect (Rectangle<float> (X - (hl ? 2.2f : 1.5f) * k, p.getY(), (hl ? 4.4f : 3.0f) * k, p.getHeight()));
        g.setColour (cAmber.withAlpha (0.22f * glow()));
        g.fillEllipse (Rectangle<float> (64 * k, 64 * k).withCentre ({ X, hy }));
        g.setColour (Colour (0xff0b0b0c));
        g.fillEllipse (Rectangle<float> (46 * k, 46 * k).withCentre ({ X, hy }));
        g.setColour (cAmber);
        g.drawEllipse (Rectangle<float> (46 * k, 46 * k).withCentre ({ X, hy }), 5.0f * k);
        const auto lr = Rectangle<float> (150 * k, 40 * k).withCentre ({ X + 112 * k, hy });   // à droite de la poignée
        g.setColour (Colour (0xff141416));
        g.fillRoundedRectangle (lr, 8 * k);
        g.setColour (cWhite);
        g.setFont (font (0, 22.0f * k));
        g.drawText (hzStr (xo[(size_t) i]), lr, Justification::centred, false);
    }
}

void CompMixEditor::paintSmallScreen (Graphics& g, Rectangle<float> d)
{
    // texte de l'exemple du design : nom (24, ambre), plage (18, blanc), réduction (20, ambre)
    const float k = u();
    const int b = proc.selectedBand.load();
    const auto xo = proc.crossovers();
    const double lo = b == 0 ? 20.0 : xo[(size_t) b - 1], hi = b == 3 ? 20000.0 : xo[(size_t) b];
    const bool byp = proc.band[b].bypass->load() > 0.5f, solo = proc.band[b].solo->load() > 0.5f;
    const float h = d.getHeight();
    g.setColour (cAmber);
    g.setFont (font (1, 24.0f * k));
    g.drawText (kBandNames[b], Rectangle<float> (d.getX(), d.getY() + h * 0.06f, d.getWidth(), h * 0.30f), Justification::centred, false);
    g.setColour (cWhite);
    g.setFont (font (1, 18.0f * k));
    g.drawText (hzStr (lo) + " - " + hzStr (hi), Rectangle<float> (d.getX(), d.getY() + h * 0.36f, d.getWidth(), h * 0.28f), Justification::centred, false);
    g.setColour (cAmber);
    g.setFont (font (1, 20.0f * k));
    const String gr = byp ? String ("BYPASS") : (solo ? String ("SOLO  ") : String()) + String (-analyzer.bandGr[b], 1) + " dB";
    g.drawText (gr, Rectangle<float> (d.getX(), d.getY() + h * 0.64f, d.getWidth(), h * 0.30f), Justification::centred, false);
}

//==============================================================================
//  Souris
//==============================================================================
void CompMixEditor::mouseMove (const MouseEvent& e)
{
    const auto h = hitAt (e.position);
    if (h.kind != hoverHit.kind || h.index != hoverHit.index)
    {
        const bool presetBefore = hoverHit.kind == kPresetPrev || hoverHit.kind == kPresetNext;
        hoverHit = h;
        if (presetBefore || h.kind == kPresetPrev || h.kind == kPresetNext) repaint (presetRect().expanded (4).toNearestInt());
    }
    const int hh = h.kind == kGraphScreen ? handleAt (e.position) : -1;
    const int hb = h.kind == kGraphScreen && hh < 0 ? bandAt (e.position) : -1;
    if (hh != hoverHandle || hb != hoverBand) { hoverHandle = hh; hoverBand = hb; repaint (bigDisplay().toNearestInt()); }
    setMouseCursor (hh >= 0 ? MouseCursor::LeftRightResizeCursor : hb >= 0 ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor);
}

void CompMixEditor::mouseExit (const MouseEvent&)
{
    if (hoverHit.kind == kPresetPrev || hoverHit.kind == kPresetNext) repaint (presetRect().expanded (4).toNearestInt());
    hoverHit = {};
    if (hoverHandle >= 0 || hoverBand >= 0) { hoverHandle = -1; hoverBand = -1; repaint (bigDisplay().toNearestInt()); }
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

void CompMixEditor::setParamValue (const String& id, float realValue)
{
    proc.setParam (id, realValue);
    proc.presetDirty = true;
}

void CompMixEditor::pressButton (Hit h)
{
    if (h.kind == kButton)
    {
        switch (h.index)
        {
            case 0: setParamValue ("limit", 0.0f); break;
            case 1: setParamValue ("limit", 1.0f); break;
            case 2: case 3: case 4:
                proc.meterMode = h.index - 2;
                showStatus (h.index == 2 ? String ("METER   GAIN REDUCTION") : h.index == 3 ? String ("METER   OUTPUT +4") : String ("METER   OUTPUT +10"));
                break;
            case 5: toggleParam ("multi"); break;
            case 6: toggleParam ("os"); break;
            default: break;
        }
    }
    else if (h.kind == kGraphButton)
    {
        const int b = proc.selectedBand.load();
        switch (h.index)
        {
            case 0: setParamValue (CompMixProcessor::bandId (b, "limit"), 0.0f); break;
            case 1: setParamValue (CompMixProcessor::bandId (b, "limit"), 1.0f); break;
            case 2: setParamValue ("phase", 1.0f); break;
            case 3: setParamValue ("phase", 0.0f); break;
            default: break;
        }
    }
    repaint();
}

void CompMixEditor::mouseDown (const MouseEvent& e)
{
    const auto h = hitAt (e.position);
    if (e.mods.isPopupMenu())
    {
        if (h.kind == kGraphScreen)
        {
            const int hd = handleAt (e.position);
            if (hd >= 0) { showParamMidiMenu (proc.apvts.getParameter ("xo" + String (hd + 1))); return; }
            const int b = bandAt (e.position);
            if (b >= 0) { selectBand (b); showBandMenu (b); return; }
        }
        if (h.kind == kSmallScreen) { showBandMenu (proc.selectedBand.load()); return; }
        if (auto* prm = paramFor (h)) { showParamMidiMenu (prm); return; }
        showMainMenu();
        return;
    }
    switch (h.kind)
    {
        case kKnob: case kGraphKnob:
            if (auto* prm = paramFor (h); prm != nullptr && (e.mods.isCommandDown() || e.mods.isAltDown()))
            {
                prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getDefaultValue()); prm->endChangeGesture();   // Ctrl / Alt + clic : valeur par défaut
                return;
            }
            if (auto* prm = paramFor (h))
            {
                dragHit = h; dragging = true; dragStart = prm->getValue();
                dragAtt = std::make_unique<ParameterAttachment> (*prm, [] (float) {});
                dragAtt->beginGesture();
                e.source.enableUnboundedMouseMovement (true);
            }
            return;
        case kButton: case kGraphButton:
            pressHit = h; pressInside = true; repaint (buttonArea (h));
            return;
        case kLed: toggleParam (h.index == 0 ? "power" : "multi"); repaint(); return;
        case kPresetPrev: case kPresetNext: case kPresetName:
            statusTime = -10.0;                                // la ligne d'état ne bloque pas les clics
            if (h.kind == kPresetPrev) prevNextPreset (-1);
            else if (h.kind == kPresetNext) prevNextPreset (1);
            else showPresetMenu();
            return;
        case kGraphScreen:
        {
            dragHandle = handleAt (e.position);
            if (dragHandle >= 0)
            {
                if (auto* p = proc.apvts.getParameter ("xo" + String (dragHandle + 1))) p->beginChangeGesture();
                return;
            }
            const int b = bandAt (e.position);
            if (b >= 0)
            {
                selectBand (b);
                // glisser verticalement dans la bande : PEAK RED. de la bande (vers le bas = plus de compression)
                if (auto* prm = proc.apvts.getParameter (CompMixProcessor::bandId (b, "pr")))
                {
                    dragBand = b; dragStart = prm->getValue();
                    dragAtt = std::make_unique<ParameterAttachment> (*prm, [] (float) {});
                    dragAtt->beginGesture();
                }
            }
            return;
        }
        case kSmallScreen: selectBand ((proc.selectedBand.load() + 1) % CompMixProcessor::kBands); return;
        case kNone: default: return;
    }
}

void CompMixEditor::mouseDrag (const MouseEvent& e)
{
    if (dragging && dragAtt != nullptr)
    {
        if (auto* prm = paramFor (dragHit))
        {
            const float k = e.mods.isShiftDown() ? 0.0008f : 0.004f;
            const float v = jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() * k / jmax (0.6f, sc()));
            dragAtt->setValueAsPartOfGesture (prm->convertFrom0to1 (v));
        }
        return;
    }
    if (pressHit.kind != kNone)
    {
        const bool in = hitAt (e.position).kind == pressHit.kind && hitAt (e.position).index == pressHit.index;
        if (in != pressInside) { pressInside = in; repaint (buttonArea (pressHit)); }
        return;
    }
    if (dragBand >= 0 && dragAtt != nullptr)
    {
        if (auto* prm = proc.apvts.getParameter (CompMixProcessor::bandId (dragBand, "pr")))
        {
            const float k = e.mods.isShiftDown() ? 0.0006f : 0.003f;
            const float v = jlimit (0.0f, 1.0f, dragStart + (float) e.getDistanceFromDragStartY() * k / jmax (0.6f, sc()));
            dragAtt->setValueAsPartOfGesture (prm->convertFrom0to1 (v));
        }
        return;
    }
    if (dragHandle >= 0)
    {
        const auto xo = proc.crossovers();
        double f = hzAt (e.position.x);
        const double lo = dragHandle > 0 ? xo[(size_t) dragHandle - 1] * 1.25 : 20.0;
        const double hi = dragHandle < 2 ? xo[(size_t) dragHandle + 1] / 1.25 : 16000.0;
        f = jlimit (lo, hi, f);
        if (auto* p = proc.apvts.getParameter ("xo" + String (dragHandle + 1)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) f));
        proc.presetDirty = true;
    }
}

void CompMixEditor::mouseUp (const MouseEvent& e)
{
    if (dragging)
    {
        dragging = false;
        if (dragAtt != nullptr) dragAtt->endGesture();
        dragAtt.reset();
        e.source.enableUnboundedMouseMovement (false);
    }
    if (pressHit.kind != kNone)
    {
        const auto h = pressHit;
        const bool in = pressInside;
        pressHit = {}; pressInside = false;
        repaint (buttonArea (h));
        if (in) pressButton (h);                       // bascule au relâchement, comme dans le design
    }
    if (dragHandle >= 0)
    {
        if (auto* p = proc.apvts.getParameter ("xo" + String (dragHandle + 1))) p->endChangeGesture();
        dragHandle = -1;
    }
    if (dragBand >= 0)
    {
        if (dragAtt != nullptr) dragAtt->endGesture();
        dragAtt.reset();
        dragBand = -1;
    }
}

void CompMixEditor::mouseDoubleClick (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const auto h = hitAt (e.position);
    if (h.kind == kKnob || h.kind == kGraphKnob)
    {
        if (auto* prm = paramFor (h)) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getDefaultValue()); prm->endChangeGesture(); }
        return;
    }
    if (h.kind == kGraphScreen)
    {
        const int hd = handleAt (e.position);
        if (hd >= 0)
        {
            if (auto* p = proc.apvts.getParameter ("xo" + String (hd + 1))) { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); }
        }
        else if (const int b = bandAt (e.position); b >= 0)
            if (auto* p = proc.apvts.getParameter (CompMixProcessor::bandId (b, "pr"))) { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); }
    }
}

void CompMixEditor::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    const auto h = hitAt (e.position);
    RangedAudioParameter* target = nullptr;
    if (h.kind == kKnob || h.kind == kGraphKnob) target = paramFor (h);
    else if (h.kind == kGraphScreen && handleAt (e.position) < 0)
        if (const int b = bandAt (e.position); b >= 0) target = proc.apvts.getParameter (CompMixProcessor::bandId (b, "pr"));   // molette sur une bande : PEAK RED. de la bande
    if (auto* prm = target)
    {
        const float step = (e.mods.isShiftDown() ? 0.01f : 0.04f) * (w.deltaY >= 0 ? 1.0f : -1.0f) * jmin (1.0f, std::abs (w.deltaY) * 4.0f);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (jlimit (0.0f, 1.0f, prm->getValue() + step));
        prm->endChangeGesture();
    }
}

void CompMixEditor::selectBand (int b)
{
    b = jlimit (0, CompMixProcessor::kBands - 1, b);
    proc.selectedBand = b;
    lastBand = b;
    // valeurs de la nouvelle bande : pas de ligne d'état
    auto& params = proc.getParameters();
    for (int i = 0; i < params.size() && i < (int) lastParamValues.size(); ++i) lastParamValues[(size_t) i] = params[i]->getValue();
    repaint();
}

//==============================================================================
//  Presets
//==============================================================================
void CompMixEditor::prevNextPreset (int dir)
{
    const int n = (int) CompMixProcessor::factoryPresets().size();
    const int cur = proc.currentPreset.load();
    proc.loadFactoryPreset (((cur < 0 ? 0 : cur) + dir + n) % n);
    repaint();
}

void CompMixEditor::showPresetMenu()
{
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    CmMenu::addHeader (m, fonts, CmMenu::icoPreset, cAmber, "Presets", proc.presetName);
    const auto& fp = CompMixProcessor::factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i)
        m.addItem (i + 1, fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
    m.addSeparator();
    m.addItem (900, "Save Preset...");
    m.addItem (901, "Load Preset...");
    m.showMenuAsync (NineHandsWindow::centredOn (m, menuLnf, localAreaToGlobal (presetRect().toNearestInt())), [this, alive = Component::SafePointer<Component> (this)] (int r)
    {
        if (alive == nullptr) return;
        if (r >= 1 && r < 900) proc.loadFactoryPreset (r - 1);
        else if (r == 900) savePreset();
        else if (r == 901) loadPreset();
        repaint();
    });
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
        f = NineHandsSettings::withExtension (f, "compmix");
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

void CompMixEditor::showStatus (const String& s)
{
    status = s; statusTime = nowS(); statusOn = s.isNotEmpty();      // remplace le nom tout de suite, sans fondu
}

//==============================================================================
//  Menus (toujours ouverts là où on clique)
//==============================================================================
void CompMixEditor::showParamMidiMenu (RangedAudioParameter* p)
{
    auto* wp = dynamic_cast<AudioProcessorParameterWithID*> (p);
    if (wp == nullptr) return;
    const int pi = proc.paramIndexOf (wp->paramID);
    if (pi < 0) return;
    const int cc = proc.ccForParam (pi);
    const String name = p->getName (40);
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    CmMenu::addHeader (m, fonts, CmMenu::icoMidi, cAmber, name, cc >= 0 ? "MIDI: CC " + String (cc) : String ("MIDI: Not Assigned"));
    m.addItem (1, "MIDI Learn: " + name, true, proc.learnParam.load() == pi);
    m.addItem (2, "Clear MIDI: " + name, cc >= 0);
    m.addItem (3, "Cancel MIDI Learn", proc.learnParam.load() >= 0);
    m.showMenuAsync (PopupMenu::Options().withMousePosition(), [this, pi, alive = Component::SafePointer<Component> (this)] (int r)
    {
        if (alive == nullptr) return;
        if (r == 1) proc.learnParam = pi;
        else if (r == 2) proc.clearMidiFor (pi);
        else if (r == 3) proc.learnParam = -1;
    });
}

void CompMixEditor::showBandMenu (int b)
{
    const auto xo = proc.crossovers();
    const double lo = b == 0 ? 20.0 : xo[(size_t) b - 1], hi = b == 3 ? 20000.0 : xo[(size_t) b];
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    CmMenu::addHeader (m, fonts, CmMenu::icoEq, cAmber, kBandNames[b], hzStr (lo) + " - " + hzStr (hi));
    m.addItem (1, "Solo Band", true, proc.band[b].solo->load() > 0.5f);
    m.addItem (2, "Bypass Band", true, proc.band[b].bypass->load() > 0.5f);
    m.addSeparator();
    m.addItem (3, "Clear All Solos", [this] { bool any = false; for (int i = 0; i < 4; ++i) any = any || proc.band[i].solo->load() > 0.5f; return any; }());
    m.showMenuAsync (PopupMenu::Options().withMousePosition(), [this, b, alive = Component::SafePointer<Component> (this)] (int r)
    {
        if (alive == nullptr) return;
        if (r == 1) toggleParam (CompMixProcessor::bandId (b, "solo").toRawUTF8());
        else if (r == 2) toggleParam (CompMixProcessor::bandId (b, "bypass").toRawUTF8());
        else if (r == 3) for (int i = 0; i < 4; ++i) setParamValue (CompMixProcessor::bandId (i, "solo"), 0.0f);
        repaint();
    });
}

PopupMenu CompMixEditor::buildContextMenu()
{
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    CmMenu::addHeader (m, fonts, CmMenu::icoEq, cAmber, "CompMix", "Optical Compressor  v" + String (JucePlugin_VersionString));
    PopupMenu fact, settings, phase, meter, midi, size, gl;
    const auto& fp = CompMixProcessor::factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i) fact.addItem (1 + i, fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
    m.addSubMenu ("Factory Presets", fact);
    m.addItem (90, "Load User Preset...");
    m.addItem (91, "Save User Preset...");
    m.addSeparator();
    settings.addItem (100, "Oversampling 4x", true, proc.pOs->load() > 0.5f);
    settings.addItem (101, "Multiband", true, proc.pMulti->load() > 0.5f);
    phase.addItem (110, "Minimum Phase (No Latency)", true, (int) proc.pPhase->load() == 0);
    phase.addItem (111, "Linear Phase", true, (int) proc.pPhase->load() == 1);
    settings.addSubMenu ("Crossover Phase", phase);
    static const char* mt[3] = { "Gain reduction", "Output +4", "Output +10" };
    for (int i = 0; i < 3; ++i) meter.addItem (120 + i, mt[i], true, proc.meterMode.load() == i);
    settings.addSubMenu ("Meter", meter);
    settings.addSeparator();
    settings.addItem (102, proc.keyConnected.load() ? String ("External Sidechain") : String ("External Sidechain  (Connect The Sidechain Input)"),
                      true, proc.pExt->load() > 0.5f);
    m.addSubMenu ("Settings", settings);
    m.addSeparator();
    midi.addSectionHeader ("MIDI LEARN");
    const char* ids[] = { "gain", "peak", "limit", "hf", "hpf", "mix", "output", "power", "multi" };
    for (int i = 0; i < (int) (sizeof (ids) / sizeof (ids[0])); ++i)
    {
        const int pi = proc.paramIndexOf (ids[i]);
        const int cc = proc.ccForParam (pi);
        midi.addItem (200 + i, "Learn: " + proc.getParameters()[pi]->getName (40) + (cc >= 0 ? "  (CC " + String (cc) + ")" : String ("  (Not Assigned)")), true, proc.learnParam.load() == pi);
    }
    midi.addSeparator();
    midi.addItem (250, "Cancel MIDI Learn", proc.learnParam.load() >= 0);
    midi.addItem (251, "Clear All MIDI Assignments");
    midi.addSeparator();
    midi.addItem (252, "Program Change = Factory Presets", false, false);
    m.addSubMenu ("MIDI", midi);
    m.addSeparator();
    static const char* sz[3] = { "60 %", "75 %", "100 %" };
    const int defSz = nhsize::defaultIndex ("CompMix", 3);
    const int cur = nhsize::openIndex ("CompMix", proc.uiSizeIdx.load(), 3);
    PopupMenu defSizes;
    for (int i = 0; i < 3; ++i)
    {
        size.addItem (130 + i, String (sz[i]) + (i == defSz ? "  (Default)" : ""), true, cur == i);
        defSizes.addItem (nhsize::idDefault + i, sz[i], true, i == defSz);
    }
    size.addSeparator();
    size.addSubMenu ("Default Size", defSizes);     // taille des nouvelles fenêtres, commune à toutes les instances
    m.addSubMenu ("Plugin Size", size);
    for (int i = 0; i < 4; ++i) gl.addItem (140 + i, "Glow " + String ((i + 1) * 25) + " %" + (i == 3 ? "  (Default)" : ""), true, proc.glowIdx.load() == i);
    m.addSubMenu ("Glow Intensity", gl);
    return m;
}

void CompMixEditor::showMainMenu()
{
    buildContextMenu().showMenuAsync (PopupMenu::Options().withMousePosition(), [this, alive = Component::SafePointer<Component> (this)] (int r) { if (alive == nullptr) return; handleMainMenu (r); });
}

void CompMixEditor::handleMainMenu (int r)
{
    const char* ids[] = { "gain", "peak", "limit", "hf", "hpf", "mix", "output", "power", "multi" };
    if (r >= 1 && r < 90) proc.loadFactoryPreset (r - 1);
    else if (r == 90) loadPreset();
    else if (r == 91) savePreset();
    else if (r == 100) toggleParam ("os");
    else if (r == 101) toggleParam ("multi");
    else if (r == 102) toggleParam ("extsc");
    else if (r == 110 || r == 111) setParamValue ("phase", (float) (r - 110));
    else if (r >= 120 && r < 123) proc.meterMode = r - 120;
    else if (r >= 200 && r < 209) proc.learnParam = proc.paramIndexOf (ids[r - 200]);
    else if (r == 250) proc.learnParam = -1;
    else if (r == 251) { for (auto& x : proc.ccMap) x = -1; proc.learnParam = -1; }
    else if (r >= 130 && r < 133) { proc.uiSizeIdx = r - 130; setScaleIndex (r - 130); }
    else if (r >= nhsize::idDefault && r < nhsize::idDefault + 3) { nhsize::setDefaultIndex ("CompMix", r - nhsize::idDefault); proc.uiSizeIdx = -1; setScaleIndex (r - nhsize::idDefault); }
    else if (r >= 140 && r < 144) { proc.glowIdx = r - 140; showStatus ("GLOW  " + String ((r - 139) * 25) + " %"); }
    repaint();
}

//==============================================================================
//  Anti-gel v2
//==============================================================================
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

// images à la taille physique : reconstruites en fond quand la taille ou l'échelle de l'écran change
void CompMixEditor::refreshSkin()
{
    const float f = u() * lastPf;
    if (std::abs (f - wantedF) > 1.0e-4f) { wantedF = f; if (resizeSettle <= 0) resizeSettle = 4; }
    if (resizeSettle > 0 && --resizeSettle == 0) builder.request (wantedF);
    auto s = CmSkin::shared();
    if (s != nullptr && s != skin && (skin == nullptr || ! skin->complete || std::abs (s->f - wantedF) < 1.0e-4f))
    {
        skin = s;
        repaint();
    }
}

//==============================================================================
//  30 Hz
//==============================================================================
void CompMixEditor::timerCallback()
{
    const double t = nowS();
    if ((void*) getPeer() != lastPeer || t - lastRendererCheck > 1.0) { useSoftwareRenderer(); trackHostWindow(); }
    sizeKeeper.tick (*this, getWidth(), [this] { return scaleWidth (nhsize::openIndex ("CompMix", proc.uiSizeIdx.load(), 3)); }, [this] (int) { setScaleIndex (nhsize::openIndex ("CompMix", proc.uiSizeIdx.load(), 3)); });
    if (pendingSince > 0.0 && t - pendingSince > 1.5 && isShowing())                 // chien de garde
    {
        lastPeer = nullptr; useSoftwareRenderer(); repaint(); pendingSince = 0.0;
    }
    refreshSkin();

    // MULTI : l'écran Graph s'ouvre sous la façade, la fenêtre double de hauteur
    const bool multi = proc.pMulti->load() > 0.5f;
    if (multi != shownMulti)
    {
        shownMulti = multi;
        applySize (sc());
        trackHostWindow();
        repaint();
    }

    // réglages qui bougent (souris, automation, MIDI) -> ligne d'état
    auto& params = proc.getParameters();
    bool changed = false;
    const String st0 = status; const double stT0 = statusTime; const bool dirty0 = proc.presetDirty.load(); int nChanged = 0;
    const int serial = proc.presetSerial.load(); const bool presetLoaded = serial != lastPresetSerial; lastPresetSerial = serial;
    for (int i = 0; i < params.size() && i < (int) lastParamValues.size(); ++i)
    {
        const float v = params[i]->getValue();
        if (std::abs (v - lastParamValues[(size_t) i]) > 0.0005f)
        {
            lastParamValues[(size_t) i] = v; ++nChanged;
            showStatus (params[i]->getName (40) + "   " + params[i]->getCurrentValueAsText());
            changed = true;
        }
    }
    if (nChanged > 2 || presetLoaded)   // changement de preset : le nom du nouveau preset tout de suite, ni ligne d'état ni étoile
    {
        proc.presetDirty = dirty0;
        if (t - stT0 < 0.15) { status = st0; statusTime = stT0; }
        else statusTime = -10.0;
    }
    else if (nChanged > 0) proc.presetDirty = true;      // un réglage : ligne d'état + étoile « modifié »
    if (changed) repaint();
    if (proc.meterMode.load() != lastMeter || proc.glowIdx.load() != lastGlow || proc.selectedBand.load() != lastBand
        || proc.presetName != lastName || proc.presetDirty.load() != lastDirty)
    {
        lastMeter = proc.meterMode.load(); lastGlow = proc.glowIdx.load(); lastName = proc.presetName; lastDirty = proc.presetDirty.load();
        if (proc.selectedBand.load() != lastBand) selectBand (proc.selectedBand.load());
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
        if (std::abs (vuDb - drawnVu) > 0.02f) { drawnVu = vuDb; askRepaint (vuArea().expanded (2).toNearestInt()); }
    }

    // ligne d'état : visible 2,5 s après le dernier réglage, puis le nom du preset revient (sans fondu, jamais d'écran vide)
    if (const bool on = t - statusTime < 2.5 && status.isNotEmpty(); on != statusOn || (on && status != lastStatusDrawn))
    {
        statusOn = on; lastStatusDrawn = status;
        askRepaint (presetRect().expanded (4).toNearestInt());
    }

    // voyants (fondus immobiles une fois arrivés)
    const bool pw = proc.pPower->load() > 0.5f;
    const float pl = pw ? jmin (1.0f, powerLed + 0.45f) : jmax (0.0f, powerLed - 0.28f);
    if (pl != powerLed)
    {
        powerLed = pl;
        const auto& l = M::kLeds[0];
        askRepaint (D ((float) l.haloX, (float) l.haloY, (float) l.haloW, (float) l.haloH).expanded (2).toNearestInt());
        askRepaint (vuArea().expanded (2).toNearestInt());
    }
    const float ml = multi ? jmin (1.0f, multiLed + 0.45f) : jmax (0.0f, multiLed - 0.28f);
    if (ml != multiLed)
    {
        multiLed = ml;
        const auto& l = M::kLeds[1];
        askRepaint (D ((float) l.haloX, (float) l.haloY, (float) l.haloW, (float) l.haloH).expanded (2).toNearestInt());
    }

    // écran Graph : spectre et réductions de gain
    analyzer.pull (proc);
    if (shownMulti && isVisible())
    {
        analyzer.compute (proc.currentRate.load());
        askRepaint (bigDisplay().toNearestInt());
        askRepaint (smallDisplay().toNearestInt());
    }
}
