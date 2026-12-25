#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "CmMenu.h"
#include "CmSkin.h"
#include "WindowMinSize.h"
#include "NineHandsDefaultSize.h"

//==============================================================================
//  Fenêtre de CompMix : façade en images (design/, 3600 x 1080) ; MULTI ouvre
//  l'écran Graph (design/graph/, 3600 x 1080) sous la façade, la fenêtre double de hauteur.
//==============================================================================
namespace CmUi
{
    using namespace juce;
    constexpr float kDesignW = 3600.0f, kDesignH = 1080.0f;
    constexpr float kRefW = 1600.0f;                          // largeur « 100 % »
    constexpr float kDefaultScale = 0.6f, kMaxScale = 1.5f;   // fenêtre par défaut annoncée « 60 % », jusqu'à 150 %

    // analyseur de spectre (sortie) + réductions de gain par bande, pour l'écran Graph
    struct Analyzer
    {
        Analyzer();
        void pull (CompMixProcessor& p);            // 30 Hz : vide la file du thread audio
        void compute (double fs);                   // seulement quand l'écran Graph est visible
        static constexpr int kPts = 360, kFftOrder = 12, kFftSize = 1 << kFftOrder;
        dsp::FFT fft { kFftOrder };
        dsp::WindowingFunction<float> window { (size_t) kFftSize, dsp::WindowingFunction<float>::blackmanHarris };
        std::vector<float> ring, preRing, fftBuf, spec, preSpec, freqs, scratch;
        int ringPos = 0, preRingPos = 0;
        void spectrum (const std::vector<float>& r, int pos, std::vector<float>& out, double fs);
        float bandGr[CompMixProcessor::kBands] {};
    };
}

class CompMixEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CompMixEditor (CompMixProcessor&);
    ~CompMixEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

    CompMixProcessor& proc;
    juce::PopupMenu buildContextMenu();              // aussi utilisé par l'outil de contrôle des menus

private:
    friend int main();                               // outil de captures (tools/render)

    //------------------------------------------------------------------ éléments
    enum Kind { kNone, kKnob, kGraphKnob, kButton, kGraphButton, kLed, kPresetPrev, kPresetName, kPresetNext, kGraphScreen, kSmallScreen };
    struct Hit { Kind kind = kNone; int index = -1; };
    Hit hitAt (juce::Point<float> p) const;          // p en pixels de la fenêtre
    juce::RangedAudioParameter* paramFor (Hit h) const;
    juce::String knobParamId (Hit h) const;

    float u() const { return (float) getWidth() / CmUi::kDesignW; }             // pixels logiques par unité du design
    juce::Point<float> toDesign (juce::Point<float> p) const { return p / u(); }
    juce::Rectangle<float> D (float x, float y, float w, float h) const { const float k = u(); return { x * k, y * k, w * k, h * k }; }
    float sc() const { return (float) getWidth() / CmUi::kRefW; }
    float glow() const { return 0.25f * (float) (juce::jlimit (0, 3, proc.glowIdx.load()) + 1); }
    float heightFor (bool multi) const { return CmUi::kRefW * CmUi::kDesignH / CmUi::kDesignW * (multi ? 2.0f : 1.0f); }

    //------------------------------------------------------------------ dessin
    void drawSprite (juce::Graphics&, const juce::Image&, float x, float y, float w, float h, float alpha = 1.0f) const;
    void paintFacade (juce::Graphics&);
    void paintGraph (juce::Graphics&);
    void paintPresetScreen (juce::Graphics&);
    void paintNeedle (juce::Graphics&);
    void paintBigScreen (juce::Graphics&, juce::Rectangle<float> disp);
    void paintSmallScreen (juce::Graphics&, juce::Rectangle<float> disp);
    float knobValue (Hit h) const;                   // 0..1
    int buttonState (int i) const;                   // façade : 0 off / 1 on
    int graphButtonState (int i) const;
    juce::Rectangle<int> knobArea (Hit h) const;
    juce::Rectangle<int> buttonArea (Hit h) const;
    juce::Rectangle<float> bigDisplay() const;       // zone d'affichage du grand écran (pixels logiques)
    juce::Rectangle<float> smallDisplay() const;
    juce::Rectangle<float> presetRect() const;
    juce::Rectangle<float> vuArea() const;

    // graphique : repères en pixels logiques
    float xOf (double hz) const;
    double hzAt (float x) const;
    float yGr (double db) const;
    int handleAt (juce::Point<float> p) const;
    int bandAt (juce::Point<float> p) const;

    //------------------------------------------------------------------ actions
    void showStatus (const juce::String& s);
    void showMainMenu();
    void showParamMidiMenu (juce::RangedAudioParameter* p);
    void showBandMenu (int band);
    void handleMainMenu (int r);
    void askRepaint (juce::Rectangle<int> r);
    void selectBand (int b);
    void timerCallback() override;
    void applySize (float scale);
    void setScaleIndex (int idx);
    static int scaleWidth (int idx);               // largeur de la fenetre a chaque taille du menu
    void useSoftwareRenderer();
    void trackHostWindow();
    void prevNextPreset (int dir);
    void showPresetMenu();
    void savePreset();
    void loadPreset();
    void toggleParam (const char* id);
    void setParamValue (const juce::String& id, float realValue);
    void pressButton (Hit h);
    void refreshSkin();

    juce::Font font (int weight, float h) const;     // Orbitron : 0 regular, 1 medium, 2 bold

    CmMenu::Fonts fonts;                             // Poppins (menus)
    juce::Typeface::Ptr orbReg, orbMed, orbBold;
    CmMenu::MenuLnf menuLnf;
    std::unique_ptr<juce::FileChooser> chooser;
    wiga::WindowMinSize hostLock;
    nhsize::SizeKeeper sizeKeeper;
    int lastPresetSerial = 0;

    std::shared_ptr<CmSkin::Skin> skin;
    CmSkin::Builder builder;
    float lastPf = 1.0f, wantedF = 0.0f;
    int resizeSettle = 0;

    CmUi::Analyzer analyzer;

    // souris
    Hit dragHit, pressHit, hoverHit;
    float dragStart = 0.0f;
    bool dragging = false, pressInside = false;
    int dragHandle = -1, hoverHandle = -1, hoverBand = -1, dragBand = -1;
    std::unique_ptr<juce::ParameterAttachment> dragAtt;

    void* lastPeer = nullptr;
    double lastRendererCheck = 0, lastPaint = 0, pendingSince = 0;
    juce::String status, lastStatusDrawn;
    double statusTime = -10.0;
    bool statusOn = false;
    bool shownMulti = false;
    float vuDb = -20.0f, drawnVu = 1.0e9f, powerLed = 1.0f, multiLed = 0.0f;
    std::vector<float> lastParamValues;
    int lastMeter = -1, lastGlow = -1, lastBand = -1;
    juce::String lastName;
    bool lastDirty = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompMixEditor)
};
