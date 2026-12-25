// Outil hors plugin (tools/render) : mesures du moteur de CompMix et captures de l'interface
#include "PluginEditor.h"
#include <random>
#include <complex>
using namespace juce;

static void snap (Component& c, const String& name, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    File out = File::getCurrentWorkingDirectory().getChildFile (name);
    out.deleteFile();
    FileOutputStream os (out); PNGImageFormat png; png.writeImageToStream (img, os);
    std::cout << "ecrit " << out.getFullPathName() << " (" << img.getWidth() << "x" << img.getHeight() << ")\n";
}

static void set (CompMixProcessor& p, const char* id, float v) { p.setParam (id, v); }

static void run (CompMixProcessor& p, AudioBuffer<float>& y)
{
    MidiBuffer m;
    for (int s0 = 0; s0 < y.getNumSamples(); s0 += 256)
    {
        AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, s0, jmin (256, y.getNumSamples() - s0));
        p.processBlock (blk, m);
    }
}

static AudioBuffer<float> tone (double f, std::vector<std::pair<double, double>> segs, double fs)   // (durée s, niveau dBFS)
{
    int N = 0; for (auto& s : segs) N += (int) (s.first * fs);
    AudioBuffer<float> y (2, N);
    int n = 0;
    for (auto& s : segs)
    {
        const double a = Decibels::decibelsToGain (s.second, -200.0);
        for (int k = 0; k < (int) (s.first * fs); ++k, ++n)
        {
            const float v = (float) (a * std::sin (2 * MathConstants<double>::pi * f * n / fs));
            y.setSample (0, n, v); y.setSample (1, n, v);
        }
    }
    return y;
}

static double rmsDb (const AudioBuffer<float>& y, int a, int len)
{
    double s = 0; for (int i = a; i < a + len; ++i) s += (double) y.getSample (0, i) * y.getSample (0, i);
    return 10 * std::log10 (s / len + 1e-30) + 3.0103;     // sinus : crête équivalente
}

int main()
{
    ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0;
    CompMixProcessor p;
    p.prepareToPlay (fs, 256);
    MessageManager::getInstance()->runDispatchLoopUntil (50);

    // 1. courbe statique (1 kHz, 3 s, mesure sur la dernière seconde), Compress / Limit
    std::cout << "== courbe statique (PEAK REDUCTION 50, GAIN 50, OS) ==\n";
    for (int lim : { 0, 1 })
    {
        set (p, "limit", (float) lim); set (p, "peak", 50); set (p, "gain", 50); set (p, "os", 0);
        std::cout << (lim ? "LIMIT   " : "COMPRESS") << " entree -> GR :";
        for (double lev = -40; lev <= 0.1; lev += 5)
        {
            p.prepareToPlay (fs, 256);
            auto y = tone (1000, { { 3.0, lev } }, fs);
            run (p, y);
            std::cout << "  " << (int) lev << ":" << String (p.grDb.load(), 1);
        }
        std::cout << "\n";
    }
    set (p, "limit", 0);
    // pente au-dessus du seuil
    {
        auto grAt = [&] (double lev, float pr)
        {
            set (p, "peak", pr); p.prepareToPlay (fs, 256);
            auto y = tone (1000, { { 3.0, lev } }, fs); run (p, y);
            return rmsDb (y, (int) (2.0 * fs), (int) fs);
        };
        for (int lim : { 0, 1 })
        {
            set (p, "limit", (float) lim);
            const double o1 = grAt (-10, 70), o2 = grAt (0, 70);
            std::cout << (lim ? "LIMIT" : "COMPRESS") << " : +10 dB en entree -> +" << String (o2 - o1, 2) << " dB en sortie (ratio " << String (10.0 / jmax (0.01, o2 - o1), 1) << ":1)\n";
        }
        set (p, "limit", 0);
    }

    // 2. temps : attaque, relâchement en deux temps, mémoire
    std::cout << "== temps (PEAK REDUCTION 60, saut -30 -> -6 dBFS) ==\n";
    set (p, "peak", 60);
    for (double hold : { 0.5, 8.0 })
    {
        p.prepareToPlay (fs, 256);
        auto y = tone (1000, { { 1.0, -30 }, { hold, -6 }, { 10.0, -30 } }, fs);
        MidiBuffer m;
        std::vector<float> gr;
        for (int s0 = 0; s0 < y.getNumSamples(); s0 += 32)
        {
            AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, s0, jmin (32, y.getNumSamples() - s0));
            p.processBlock (blk, m);
            gr.push_back (p.grDb.load());
        }
        const double blkT = 32.0 / fs;
        const int on = (int) (1.0 / blkT), off = (int) ((1.0 + hold) / blkT);
        const float peak = gr[(size_t) off - 1];
        int t63 = on; while (t63 < off && gr[(size_t) t63] < 0.63f * peak) ++t63;
        int r50 = off; while (r50 < (int) gr.size() && gr[(size_t) r50] > 0.5f * peak) ++r50;
        int r90 = off; while (r90 < (int) gr.size() && gr[(size_t) r90] > 0.1f * peak) ++r90;
        std::cout << "maintien " << hold << " s : GR " << String (peak, 1) << " dB, attaque (63 %) " << String ((t63 - on) * blkT * 1000, 1)
                  << " ms, relachement 50 % " << String ((r50 - off) * blkT * 1000, 0) << " ms, 90 % " << String ((r90 - off) * blkT, 2) << " s\n";
    }

    // 3. distorsion (aucune compression, GAIN 50 puis 80)
    std::cout << "== distorsion des lampes ==\n";
    set (p, "peak", 0);
    for (float g : { 50.0f, 80.0f })
        for (double lev : { -18.0, -6.0 })
        {
            set (p, "gain", g); set (p, "os", 1); p.prepareToPlay (fs, 256);
            auto y = tone (1000, { { 1.0, lev } }, fs); run (p, y);
            auto h = [&] (int k)
            {
                std::complex<double> acc (0, 0); const int a = 24000, len = 24000;
                for (int n = 0; n < len; ++n)
                {
                    const double w = 0.5 - 0.5 * std::cos (2 * MathConstants<double>::pi * n / (len - 1));
                    acc += w * (double) y.getSample (0, a + n) * std::polar (1.0, -2 * MathConstants<double>::pi * 1000.0 * k * (a + n) / fs);
                }
                return std::abs (acc);
            };
            const double h1 = h (1);
            std::cout << "GAIN " << g << ", " << lev << " dBFS : H2 " << String (20 * std::log10 (h (2) / h1 + 1e-12), 1) << " dB, H3 " << String (20 * std::log10 (h (3) / h1 + 1e-12), 1) << " dB\n";
        }
    set (p, "gain", 50);

    // 4. multibande sans compression : la somme des bandes reconstruit le signal
    std::cout << "== reconstruction multibande (PEAK REDUCTION 0) ==\n";
    for (int ph : { 0, 1 })
    {
        set (p, "multi", 1); set (p, "phase", (float) ph); set (p, "os", 0); set (p, "peak", 0); set (p, "mix", 100);
        p.prepareToPlay (fs, 256);
        MessageManager::getInstance()->runDispatchLoopUntil (300);
        AudioBuffer<float> warm (2, 256); MidiBuffer m;
        for (int k = 0; k < 400; ++k) { warm.clear(); p.processBlock (warm, m); }
        const int N = 32768; AudioBuffer<float> imp (2, N); imp.clear(); imp.setSample (0, 0, 0.1f); imp.setSample (1, 0, 0.1f);
        run (p, imp); imp.applyGain (10.0f);
        double worst = 0;
        for (double f = 25; f < 18000; f *= 1.05)
        {
            std::complex<double> hh (0, 0);
            for (int n = 0; n < N; ++n) hh += (double) imp.getSample (0, n) * std::polar (1.0, -2 * MathConstants<double>::pi * f * n / fs);
            worst = jmax (worst, std::abs (20 * std::log10 (std::abs (hh))));
        }
        int pk = 0; for (int n = 1; n < N; ++n) if (std::abs (imp.getSample (0, n)) > std::abs (imp.getSample (0, pk))) pk = n;
        std::cout << (ph ? "phase lineaire" : "phase minimale") << " : ecart max " << String (worst, 3) << " dB, pic de l'impulsion a " << pk
                  << " echantillons (latence annoncee " << p.latencyFor (true, ph, false) << ")\n";
    }
    // 4b. mix 50 % avec suréchantillonnage + phase linéaire : sec et traité alignés (aucun filtre en peigne)
    {
        set (p, "multi", 1); set (p, "phase", 1); set (p, "os", 1); set (p, "peak", 0); set (p, "mix", 50);
        p.prepareToPlay (fs, 256);
        MessageManager::getInstance()->runDispatchLoopUntil (300);
        AudioBuffer<float> warm (2, 256); MidiBuffer m;
        for (int k = 0; k < 400; ++k) { warm.clear(); p.processBlock (warm, m); }
        const int N = 32768; AudioBuffer<float> imp (2, N); imp.clear(); imp.setSample (0, 0, 0.1f); imp.setSample (1, 0, 0.1f);
        run (p, imp);
        double lo = 1e9, hi = -1e9;
        for (double f = 25; f < 16000; f *= 1.05)
        {
            std::complex<double> hh (0, 0);
            for (int n = 0; n < N; ++n) hh += (double) imp.getSample (0, n) * 10.0 * std::polar (1.0, -2 * MathConstants<double>::pi * f * n / fs);
            const double d = 20 * std::log10 (std::abs (hh)); lo = jmin (lo, d); hi = jmax (hi, d);
        }
        std::cout << "mix 50 %, OS + phase lineaire : reponse " << String (lo, 2) << " a " << String (hi, 2) << " dB\n";
        set (p, "mix", 100); set (p, "multi", 0); set (p, "phase", 0);
    }


    // 6. distorsion sous compression (le grave ne doit pas être modulé par la cellule)
    std::cout << "== distorsion sous compression (PEAK REDUCTION 60, -6 dBFS, OS) ==\n";
    for (double f0 : { 50.0, 100.0, 1000.0 })
        for (float pr : { 0.0f, 60.0f })
        {
            set (p, "multi", 0); set (p, "peak", pr); set (p, "gain", 50); set (p, "os", 1); set (p, "limit", 0); set (p, "mix", 100);
            p.prepareToPlay (fs, 256);
            auto y = tone (f0, { { 3.0, -6.0 } }, fs); run (p, y);
            auto h = [&] (int kk)
            {
                std::complex<double> acc (0, 0); const int a = (int) (2.0 * fs), len = (int) fs;
                for (int n = 0; n < len; ++n)
                {
                    const double w = 0.5 - 0.5 * std::cos (2 * MathConstants<double>::pi * n / (len - 1));
                    acc += w * (double) y.getSample (0, a + n) * std::polar (1.0, -2 * MathConstants<double>::pi * f0 * kk * (a + n) / fs);
                }
                return std::abs (acc);
            };
            const double h1 = h (1);
            double thd = 0; for (int kk = 2; kk <= 7; ++kk) thd += (h (kk) / h1) * (h (kk) / h1);
            std::cout << f0 << " Hz, PR " << pr << " : GR " << String (p.grDb.load(), 1) << " dB, H2 " << String (20 * std::log10 (h (2) / h1 + 1e-12), 1)
                      << " dB, H3 " << String (20 * std::log10 (h (3) / h1 + 1e-12), 1) << " dB, THD " << String (100 * std::sqrt (thd), 3) << " %\n";
        }
    // 7. attaque à compression modérée
    {
        set (p, "peak", 45); p.prepareToPlay (fs, 256);
        auto y = tone (1000, { { 1.0, -30 }, { 1.0, -12 }, { 6.0, -30 } }, fs);
        MidiBuffer m; std::vector<float> gr;
        for (int s0 = 0; s0 < y.getNumSamples(); s0 += 32) { AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, s0, 32); p.processBlock (blk, m); gr.push_back (p.grDb.load()); }
        const double bt = 32.0 / fs; const int on = (int) (1.0 / bt), off = (int) (2.0 / bt); const float pk = gr[(size_t) off - 1];
        int t63 = on; while (gr[(size_t) t63] < 0.63f * pk) ++t63;
        int r50 = off; while (gr[(size_t) r50] > 0.5f * pk) ++r50;
        std::cout << "PR 45, -30 -> -12 dBFS : GR " << String (pk, 1) << " dB, attaque 63 % " << String ((t63 - on) * bt * 1000, 1) << " ms, relachement 50 % " << String ((r50 - off) * bt * 1000, 0) << " ms\n";
    }
    // 8. coût CPU (10 s de bruit stéréo, blocs de 256)
    {
        std::cout << "== CPU (10 s stereo, 48 kHz) ==\n";
        AudioBuffer<float> nz (2, (int) (10 * fs)); std::mt19937 rng (5); std::normal_distribution<float> nd (0.0f, 0.2f);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < nz.getNumSamples(); ++i) nz.setSample (ch, i, nd (rng));
        struct M { const char* n; int multi, phase, os; };
        for (auto mm : { M { "simple, OS off", 0, 0, 0 }, M { "simple, OS 4x", 0, 0, 1 }, M { "multi MIN, OS 4x", 1, 0, 1 }, M { "multi LIN, OS 4x", 1, 1, 1 } })
        {
            set (p, "multi", (float) mm.multi); set (p, "phase", (float) mm.phase); set (p, "os", (float) mm.os); set (p, "peak", 55);
            p.prepareToPlay (fs, 256); MessageManager::getInstance()->runDispatchLoopUntil (200);
            AudioBuffer<float> y; y.makeCopyOf (nz);
            const double t0 = Time::getMillisecondCounterHiRes(); run (p, y); const double t1 = Time::getMillisecondCounterHiRes();
            std::cout << mm.n << " : " << String ((t1 - t0) / 10000.0 * 100.0, 2) << " % d'un coeur\n";
        }
        set (p, "multi", 0); set (p, "phase", 0); set (p, "os", 1);
    }
    if (std::getenv ("CM_BENCH") != nullptr) return 0;

    // 5. captures
    {
        p.loadFactoryPreset (1);
        p.prepareToPlay (fs, 256);
        std::unique_ptr<CompMixEditor> ed (dynamic_cast<CompMixEditor*> (p.createEditor()));
        ed->setVisible (true);
        auto feed = [&] (int frames)
        {
            std::mt19937 rng (3); std::normal_distribution<float> nd (0.0f, 1.0f);
            float b0 = 0, b1 = 0, b2 = 0, ph = 0;
            for (int k = 0; k < frames; ++k)
            {
                AudioBuffer<float> buf (2, 1600); MidiBuffer m;
                for (int i = 0; i < 1600; ++i)
                {
                    const float w = nd (rng) * 0.08f;
                    b0 = 0.99765f * b0 + w * 0.0990460f; b1 = 0.96300f * b1 + w * 0.2965164f; b2 = 0.57000f * b2 + w * 1.0526913f;
                    ph += 110.0f / 48000.0f;
                    const float x = (b0 + b1 + b2 + w * 0.1848f) * 0.9f + 0.25f * std::sin (MathConstants<float>::twoPi * ph);
                    buf.setSample (0, i, x); buf.setSample (1, i, x);
                }
                p.processBlock (buf, m);
                ed->timerCallback();
            }
        };
        auto quiet = [&] { ed->statusTime = -10; };
        // images à la taille physique de la capture (fil de fond), comme dans le plugin
        auto settle = [&] (float scale)
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);   // relève l'échelle physique
            ed->resizeSettle = 1;
            for (int i = 0; i < 600; ++i)
            {
                ed->timerCallback();
                if (ed->skin != nullptr && ed->skin->complete && std::abs (ed->skin->f - ed->u() * ed->lastPf) < 1.0e-3f) break;
                Thread::sleep (50);
            }
            std::cout << "images pretes : f = " << ed->skin->f << "\n";
        };
        const double t0 = Time::getMillisecondCounterHiRes();
        settle (2.0f);
        std::cout << "construction des images : " << (int) (Time::getMillisecondCounterHiRes() - t0) << " ms\n";
        feed (40); quiet(); feed (2); quiet();
        snap (*ed, "compmix_simple.png", 2.0f);
        ed->showStatus ("PEAK REDUCTION   52.0"); snap (*ed, "compmix_status.png", 2.0f);
        p.loadFactoryPreset (10);
        feed (6); feed (40); quiet(); ed->timerCallback(); quiet();
        settle (2.0f); feed (4); quiet();
        snap (*ed, "compmix_multi.png", 2.0f);
        p.setParam ("b2_solo", 1); ed->selectBand (1); feed (10); quiet(); snap (*ed, "compmix_solo.png", 2.0f);
        p.setParam ("b2_solo", 0);
        settle (1.0f); feed (4); quiet();
        snap (*ed, "compmix_multi_1x.png", 1.0f);

        // anti-scintillement : (a) VU et écrans identiques quel que soit l'état de la ligne d'état, (b) dessin partiel = dessin complet
        auto meanOf = [] (const Image& im, Rectangle<int> r)
        {
            double s = 0; Image::BitmapData bd (const_cast<Image&> (im), Image::BitmapData::readOnly);
            for (int y = r.getY(); y < r.getBottom(); ++y) for (int x = r.getX(); x < r.getRight(); ++x) { auto c = bd.getPixelColour (x, y); s += c.getRed() + c.getGreen() + c.getBlue(); }
            return s / (3.0 * r.getWidth() * r.getHeight());
        };
        ed->showStatus ("GAIN   50.0");
        for (float a : { 0.0f, 0.3f, 0.6f, 1.0f })
        {
            ed->statusTime = a > 0 ? Time::getMillisecondCounterHiRes() * 0.001 : -10.0;
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            std::cout << "ligne d'etat " << a << " : VU " << String (meanOf (im, ed->vuArea().toNearestInt()), 3)
                      << ", grand ecran " << String (meanOf (im, ed->bigDisplay().toNearestInt()), 3) << "\n";
        }
        {
            quiet();
            auto full = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            int diff = 0;
            for (auto r : { ed->vuArea().toNearestInt(), ed->presetRect().toNearestInt().expanded (4), ed->bigDisplay().toNearestInt() })
            {
                auto part = ed->createComponentSnapshot (r, true, 1.0f);
                for (int y = 0; y < r.getHeight(); ++y) for (int x = 0; x < r.getWidth(); ++x)
                    if (part.getPixelAt (x, y) != full.getPixelAt (r.getX() + x, r.getY() + y)) { ++diff; std::cout << "  diff " << r.toString() << " @ " << x << "," << y << "\n"; }
            }
            std::cout << "dessin partiel / complet : " << diff << " pixels differents\n";
        }
        // changement de preset : nom, sans étoile ni ligne d'état
        ed->prevNextPreset (1); ed->timerCallback();
        std::cout << "apres fleche de preset : nom '" << p.presetName << "', etoile " << (int) p.presetDirty.load() << ", ligne d'etat " << (ed->statusTime > 0 ? 1 : 0) << "\n";
        p.setParam ("gain", 60.0f); ed->timerCallback();
        std::cout << "apres un reglage : etoile " << (int) p.presetDirty.load() << ", ligne d'etat " << (ed->statusTime > 0 ? 1 : 0) << "\n";
    }
    return 0;
}
