#pragma once
//==============================================================================
//  CompMix : images de la façade (design/) et de l'écran Graph (design/graph/)
//  préparées à la taille physique de l'écran, hors du dessin (anti-gel v2) :
//  - chaque planche (potards 129 images, jauges 101 images) est découpée et réduite
//    une seule fois par moyenne de surface (bords nets, aucun bilinéaire > 2x au dessin) ;
//  - les originaux décodés (≈ 260 Mo) sont libérés dès que la réduction est faite ;
//  - le jeu d'images est construit dans un fil de fond et partagé par toutes les fenêtres.
//==============================================================================
#include <juce_gui_basics/juce_gui_basics.h>
#include <CompMixDesignData.h>
#include <CompMixGraphData.h>
#include "CompMixLayout.h"
#include "GraphLayout.h"
#include <array>
#include <atomic>
#include <mutex>
#include <thread>

namespace CmSkin
{
    using namespace juce;

    constexpr int kKnobFrames = 129, kGaugeFrames = 101;

    struct Skin
    {
        float f = 0.0f;                                   // pixels physiques par unité du design (3600 de large)
        Image panel, graphPanel, presetScreen, vuBase, vuOverlay, ledOn, ledOff, ledHalo;
        std::vector<Image> bigFrames, smallFrames, k95Frames;
        Image gaugeTrack[6], graphTrack[3];
        std::vector<Image> gaugeVals[6], graphVals[3];    // jauges de la façade (ordre de kKnobs) et de l'écran Graph
        Image btn[7][4], graphBtn[4][4];                  // off, on, pressOff, pressOn
        Image scrBigBase, scrBigGlass, scrSmallBase, scrSmallGlass;
        bool complete = false;                            // false : seulement la façade (premier affichage)
    };

    //------------------------------------------------------------------ décodage
    inline Image decode (bool graph, const char* file)
    {
        String res (file);
        res = res.replaceCharacter ('.', '_').replaceCharacter ('-', '_').replaceCharacter (' ', '_');
        int size = 0;
        const char* data = graph ? CompMixGraphData::getNamedResource (res.toRawUTF8(), size)
                                 : CompMixDesignData::getNamedResource (res.toRawUTF8(), size);
        if (data == nullptr) { jassertfalse; return {}; }
        auto img = ImageFileFormat::loadFrom (data, (size_t) size);
        return img.isValid() ? img.convertedToFormat (Image::ARGB) : Image();
    }

    //------------------------------------------------------------------ réduction par moyenne de surface (alpha prémultiplié)
    inline Image areaResize (const Image& src, Rectangle<int> area, int dw, int dh)
    {
        dw = jmax (1, dw); dh = jmax (1, dh);
        Image out (Image::ARGB, dw, dh, true);
        if (src.isNull() || area.isEmpty()) return out;
        if (dw > area.getWidth() || dh > area.getHeight())          // agrandissement (écrans très denses) : lissage de JUCE
        {
            Graphics g (out);
            g.setImageResamplingQuality (Graphics::highResamplingQuality);
            g.drawImage (src, 0, 0, dw, dh, area.getX(), area.getY(), area.getWidth(), area.getHeight());
            return out;
        }
        struct Tap { int i; float w; };
        auto taps = [] (int n, int dn)
        {
            std::vector<std::vector<Tap>> t ((size_t) dn);
            const double k = (double) n / dn;
            for (int o = 0; o < dn; ++o)
            {
                const double a = o * k, b = (o + 1) * k;
                for (int i = (int) a; i < (int) std::ceil (b) && i < n; ++i)
                {
                    const double w = jmin (b, (double) i + 1) - jmax (a, (double) i);
                    if (w > 1.0e-9) t[(size_t) o].push_back ({ i, (float) (w / k) });
                }
            }
            return t;
        };
        const int sw = area.getWidth(), sh = area.getHeight();
        const auto tx = taps (sw, dw), ty = taps (sh, dh);
        std::vector<float> rows ((size_t) sh * (size_t) dw * 4, 0.0f);   // passe horizontale
        {
            Image srcRef (src);
            const Image::BitmapData sd (srcRef, area.getX(), area.getY(), sw, sh, Image::BitmapData::readOnly);
            for (int y = 0; y < sh; ++y)
            {
                const uint8* line = sd.getLinePointer (y);
                float* r = rows.data() + (size_t) y * (size_t) dw * 4;
                for (int o = 0; o < dw; ++o)
                {
                    float a0 = 0, a1 = 0, a2 = 0, a3 = 0;
                    for (auto& t : tx[(size_t) o])
                    {
                        const uint8* p = line + t.i * sd.pixelStride;
                        a0 += p[0] * t.w; a1 += p[1] * t.w; a2 += p[2] * t.w; a3 += p[3] * t.w;
                    }
                    r[o * 4] = a0; r[o * 4 + 1] = a1; r[o * 4 + 2] = a2; r[o * 4 + 3] = a3;
                }
            }
        }
        Image::BitmapData od (out, Image::BitmapData::writeOnly);
        for (int o = 0; o < dh; ++o)                                       // passe verticale
        {
            uint8* line = od.getLinePointer (o);
            for (int x = 0; x < dw; ++x)
            {
                float a[4] = { 0, 0, 0, 0 };
                for (auto& t : ty[(size_t) o])
                {
                    const float* r = rows.data() + ((size_t) t.i * (size_t) dw + (size_t) x) * 4;
                    for (int c = 0; c < 4; ++c) a[c] += r[c] * t.w;
                }
                uint8* p = line + x * od.pixelStride;
                const int al = jlimit (0, 255, (int) (a[3] + 0.5f));
                p[3] = (uint8) al;
                for (int c = 0; c < 3; ++c) p[c] = (uint8) jlimit (0, al, (int) (a[c] + 0.5f));   // prémultiplié : jamais au-dessus de l'alpha
            }
        }
        return out;
    }

    inline int px (float v, float f) { return jmax (1, roundToInt (v * f)); }
    inline Image fit (const Image& src, float w, float h, float f) { return areaResize (src, src.getBounds(), px (w, f), px (h, f)); }

    // planche de N images en grille (cols colonnes) -> N images à la taille physique
    inline std::vector<Image> slice (const Image& sheet, int cell, int count, int cols, float size, float f, const std::atomic<bool>* cancel)
    {
        std::vector<Image> v;
        v.reserve ((size_t) count);
        const int n = px (size, f);
        for (int i = 0; i < count; ++i)
        {
            if (cancel != nullptr && cancel->load()) return {};
            v.push_back (areaResize (sheet, { (i % cols) * cell, (i / cols) * cell, cell, cell }, n, n));
        }
        return v;
    }

    //------------------------------------------------------------------ construction
    inline std::shared_ptr<Skin> build (float f, bool facadeOnly, const std::atomic<bool>* cancel = nullptr)
    {
        auto s = std::make_shared<Skin>();
        s->f = f;
        auto stop = [cancel] { return cancel != nullptr && cancel->load(); };
        namespace M = CompMix; namespace G = CompMixGraph;
        { auto p = decode (false, M::kPanel.file); s->panel = fit (p, (float) M::kPanel.w, (float) M::kPanel.h, f); }
        if (facadeOnly) return s;
        if (stop()) return {};
        { auto p = decode (true, G::kPanel.file); s->graphPanel = fit (p, (float) G::kPanel.w, (float) G::kPanel.h, f); }
        s->presetScreen = fit (decode (false, M::kPresetScreen.file), (float) M::kPresetScreen.w, (float) M::kPresetScreen.h, f);
        s->vuBase    = fit (decode (false, M::kVuBase.file), (float) M::kVuBase.w, (float) M::kVuBase.h, f);
        s->vuOverlay = fit (decode (false, M::kVuOverlay.file), (float) M::kVuOverlay.w, (float) M::kVuOverlay.h, f);
        s->ledOn   = fit (decode (false, M::kLeds[0].on), (float) M::kLeds[0].w, (float) M::kLeds[0].h, f);
        s->ledOff  = fit (decode (false, M::kLeds[0].off), (float) M::kLeds[0].w, (float) M::kLeds[0].h, f);
        s->ledHalo = fit (decode (false, M::kLeds[0].halo), (float) M::kLeds[0].haloW, (float) M::kLeds[0].haloH, f);
        if (stop()) return {};
        // potards : une planche partagée par les deux grands, une par les quatre petits
        { auto sh = decode (false, M::kKnobs[0].frames); s->bigFrames   = slice (sh, M::kKnobs[0].spriteSize, kKnobFrames, M::kKnobs[0].frameCols, (float) M::kKnobs[0].spriteSize, f, cancel); }
        if (stop()) return {};
        { auto sh = decode (false, M::kKnobs[2].frames); s->smallFrames = slice (sh, M::kKnobs[2].spriteSize, kKnobFrames, M::kKnobs[2].frameCols, (float) M::kKnobs[2].spriteSize, f, cancel); }
        if (stop()) return {};
        // jauges : chaque planche n'est décodée qu'une fois (GAIN / PEAK partagent la grande, A et B les petites)
        for (int i = 0; i < 6; ++i)
        {
            const auto& k = M::kKnobs[i];
            int same = -1;
            for (int j = 0; j < i; ++j) if (String (M::kKnobs[j].gaugeValues) == k.gaugeValues) { same = j; break; }
            if (same >= 0) { s->gaugeTrack[i] = s->gaugeTrack[same]; s->gaugeVals[i] = s->gaugeVals[same]; continue; }
            s->gaugeTrack[i] = fit (decode (false, k.gaugeTrack), (float) k.gaugeFrame, (float) k.gaugeFrame, f);
            auto sh = decode (false, k.gaugeValues);
            s->gaugeVals[i] = slice (sh, k.gaugeFrame, kGaugeFrames, 11, (float) k.gaugeFrame, f, cancel);
            if (stop()) return {};
        }
        for (int i = 0; i < 7; ++i)
        {
            const auto& b = M::kButtons[i];
            const char* files[4] = { b.off, b.on, b.pressOff, b.pressOn };
            for (int st = 0; st < 4; ++st) s->btn[i][st] = fit (decode (false, files[st]), (float) b.w, (float) b.h, f);
        }
        if (stop()) return {};
        // écran Graph
        { auto sh = decode (true, G::kKnobs[0].frames); s->k95Frames = slice (sh, G::kKnobs[0].spriteSize, kKnobFrames, G::kKnobs[0].frameCols, (float) G::kKnobs[0].spriteSize, f, cancel); }
        for (int i = 0; i < 3; ++i)
        {
            const auto& k = G::kKnobs[i];
            s->graphTrack[i] = fit (decode (true, k.gaugeTrack), (float) k.gaugeFrame, (float) k.gaugeFrame, f);
            auto sh = decode (true, k.gaugeValues);
            s->graphVals[i] = slice (sh, k.gaugeFrame, kGaugeFrames, 11, (float) k.gaugeFrame, f, cancel);
            if (stop()) return {};
        }
        for (int i = 0; i < 4; ++i)
        {
            const auto& b = G::kButtons[i];
            const char* files[4] = { b.off, b.on, b.pressOff, b.pressOn };
            for (int st = 0; st < 4; ++st) s->graphBtn[i][st] = fit (decode (true, files[st]), (float) b.w, (float) b.h, f);
        }
        const auto& sb = G::kScreens[0];
        const auto& ss = G::kScreens[1];
        s->scrBigBase    = fit (decode (true, sb.base),  (float) sb.w, (float) sb.h, f);
        s->scrBigGlass   = fit (decode (true, sb.glass), (float) sb.w, (float) sb.h, f);
        s->scrSmallBase  = fit (decode (true, ss.base),  (float) ss.w, (float) ss.h, f);
        s->scrSmallGlass = fit (decode (true, ss.glass), (float) ss.w, (float) ss.h, f);
        if (stop()) return {};
        s->complete = true;
        return s;
    }

    //------------------------------------------------------------------ dernier jeu complet, partagé par toutes les fenêtres du plugin
    inline std::shared_ptr<Skin>& sharedSlot() { static std::shared_ptr<Skin> s; return s; }
    inline std::mutex& sharedMutex() { static std::mutex m; return m; }
    inline std::shared_ptr<Skin> shared() { std::lock_guard<std::mutex> l (sharedMutex()); return sharedSlot(); }

    //------------------------------------------------------------------ fil de fond appartenant à une fenêtre (arrêté et attendu à sa fermeture)
    class Builder
    {
    public:
        ~Builder() { stop(); }

        // demande un jeu d'images pour l'échelle f ; sans effet s'il est déjà prêt ou en cours
        void request (float f)
        {
            if (auto s = shared(); s != nullptr && std::abs (s->f - f) < 1.0e-4f) return;
            if (running.load() && std::abs (target - f) < 1.0e-4f) return;
            stop();
            target = f; cancel = false; running = true;
            worker = std::thread ([this, f]
            {
                auto s = build (f, false, &cancel);
                if (s != nullptr && s->complete && ! cancel.load())
                {
                    std::lock_guard<std::mutex> l (sharedMutex());
                    sharedSlot() = s;
                }
                running = false;
            });
        }

        void stop() { cancel = true; if (worker.joinable()) worker.join(); running = false; }

    private:
        std::thread worker;
        std::atomic<bool> cancel { false }, running { false };
        float target = 0.0f;
    };
}
