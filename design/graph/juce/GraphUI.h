// =====================================================================================
//  GraphUI.h — composants JUCE d'exemple pour l'extension « Graph » de CompMix (3600 x 1080 px)
//  NON COMPILÉ / NON TESTÉ : écrit pour JUCE 7/8, à adapter par l'intégrateur.
//  Les images sont lues dans BinaryData (ajouter le dossier Assets/ au projet Projucer / CMake juce_add_binary_data).
// =====================================================================================
#pragma once
#if __has_include(<JuceHeader.h>)
 #include <JuceHeader.h>          // Projucer
#else
 #include <juce_gui_basics/juce_gui_basics.h>   // CMake (juce_add_binary_data -> BinaryData.h)
#endif
#include <BinaryData.h>
#include "GraphLayout.h"

namespace CompMixGraph
{
// "Knob_Big_380_Frames.png" -> BinaryData::Knob_Big_380_Frames_png
inline juce::Image loadImage (const char* fileName)
{
    juce::String res (fileName);
    res = res.replaceCharacter ('.', '_').replaceCharacter ('-', '_').replaceCharacter (' ', '_');
    int size = 0;
    if (auto* data = BinaryData::getNamedResource (res.toRawUTF8(), size))
        return juce::ImageCache::getFromMemory (data, size);
    jassertfalse;                       // ressource introuvable
    return {};
}

// -------------------------------------------------------------------------------------
//  Potard : planche d'images pré-calculées (129 images, -135° .. +135°, image 64 = 0° = 50 %).
//  Rien ne tourne en direct : le reflet reste fixe en haut à gauche à tous les angles (règle du pack de potard).
//  + jauge : piste fixe + 101 images de valeur. Le composant a la taille de l'image de jauge.
// -------------------------------------------------------------------------------------
class SpriteKnob : public juce::Slider
{
public:
    explicit SpriteKnob (const KnobSpec& s)
        : spec (s), frames (loadImage (s.frames)), track (loadImage (s.gaugeTrack)), values (loadImage (s.gaugeValues))
    {
        setSliderStyle (juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        // angles JUCE : mesurés depuis 12 h, sens horaire. 225° (= -135°) -> 495° (= +135°) : sert au geste souris
        setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        setRange (0.0, 1.0, 0.0);
        setValue (0.5, juce::dontSendNotification);          // état par défaut du design : 50 %
        setDoubleClickReturnValue (true, 0.5);
        setBounds (spec.gaugeX, spec.gaugeY, spec.gaugeFrame, spec.gaugeFrame);
    }

    bool hitTest (int x, int y) override
    {
        const float cx = spec.spriteX + spec.spriteSize * 0.5f - spec.gaugeX;
        const float cy = spec.spriteY + spec.spriteSize * 0.5f - spec.gaugeY;
        return juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ cx, cy }) <= spec.spriteSize * 0.5f;
    }

    void paint (juce::Graphics& g) override
    {
        const float prop = (float) valueToProportionOfLength (getValue());            // 0..1
        const int   sz   = spec.spriteSize;

        // image du potard = round(valeur * (N-1)), aucun rééchantillonnage
        const int f = juce::jlimit (0, spec.frameCount - 1, juce::roundToInt (prop * (float) (spec.frameCount - 1)));
        g.drawImage (frames, spec.spriteX - spec.gaugeX, spec.spriteY - spec.gaugeY, sz, sz,
                     (f % spec.frameCols) * sz, (f / spec.frameCols) * sz, sz, sz, false);

        g.drawImageAt (track, 0, 0);                                                   // piste #1c1c1c en creux
        const int n = spec.gaugeFrame, idx = juce::jlimit (0, 100, juce::roundToInt (prop * 100.0f));
        g.drawImage (values, 0, 0, n, n, (idx % 11) * n, (idx / 11) * n, n, n, false); // arc bleu #1679db + halo
    }

private:
    KnobSpec spec; juce::Image frames, track, values;
};

// -------------------------------------------------------------------------------------
//  Bouton à deux états (sprites Off / On) + état pressé. Les groupes radio sont définis dans kButtons[].radioGroup
// -------------------------------------------------------------------------------------
class SpriteToggle : public juce::Button
{
public:
    explicit SpriteToggle (const ButtonSpec& s)
        : juce::Button (s.label), spec (s), off (loadImage (s.off)), on (loadImage (s.on)),
          pressOff (loadImage (s.pressOff)), pressOn (loadImage (s.pressOn))
    {
        setClickingTogglesState (true);                      // bascule au RELÂCHEMENT (comportement par défaut de juce::Button)
        if (s.radioGroup != 0) setRadioGroupId (s.radioGroup);
        setBounds (s.x, s.y, s.w, s.h);
        setToggleState (s.defaultOn, juce::dontSendNotification);
    }
    bool hitTest (int x, int y) override       // seulement le corps du bouton (139 x 66 px), pas la zone de halo
    {
        return juce::Rectangle<float> (spec.faceX - 3.0f - spec.x, spec.faceY - 3.0f - spec.y, 139.0f, 66.0f).contains ((float) x, (float) y);
    }
    // Pendant l'appui (avant relâchement) : sprite « pressé » correspondant à l'état actuel du bouton.
    // Animation suggérée (facultative) : fondu de 90 ms à l'appui, de 170 ms au relâchement.
    void paintButton (juce::Graphics& g, bool /*highlighted*/, bool down) override
    {
        const bool isOn = getToggleState();
        g.drawImageAt (down ? (isOn ? pressOn : pressOff) : (isOn ? on : off), 0, 0);
    }
private:
    ButtonSpec spec; juce::Image off, on, pressOff, pressOn;
};

// -------------------------------------------------------------------------------------
//  Écran : base (bevel + affichage noir) -> contenu dynamique -> verre.
//  Grand écran : reflet du verre UNIQUEMENT dans le bevel (l'affichage reste noir pur). Petit écran : reflet complet.
//  Le contenu (graphique, textes) est dessiné par l'intégrateur via paintContent, rogné à la zone d'affichage.
// -------------------------------------------------------------------------------------
class GraphScreen : public juce::Component
{
public:
    explicit GraphScreen (const ScreenSpec& s)
        : spec (s), base (loadImage (s.base)), glass (loadImage (s.glass))
    {
        if (s.exampleContent != nullptr) example = loadImage (s.exampleContent);   // textes d'exemple (à remplacer par du contenu réel)
        setBounds (s.x, s.y, s.w, s.h);
        setInterceptsMouseClicks (false, false);
    }
    juce::Rectangle<float> displayBounds() const { return { spec.dispX, spec.dispY, spec.dispW, spec.dispH }; }

    std::function<void (juce::Graphics&, juce::Rectangle<float> display)> paintContent;   // à renseigner

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (base, 0, 0);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (displayBounds().toNearestInt());
            if (paintContent) paintContent (g, displayBounds());
            else if (example.isValid()) g.drawImageAt (example, 0, 0);
        }
        g.drawImageAt (glass, 0, 0);
    }
private:
    ScreenSpec spec; juce::Image base, glass, example;
};

// -------------------------------------------------------------------------------------
//  Contenu complet de l'extension en coordonnées de conception 3600 x 1080 (à mettre à l'échelle par l'éditeur)
//  Appelée par le bouton « MULTI » de CompMix (bascule de vue : à faire par l'intégrateur).
// -------------------------------------------------------------------------------------
class GraphContent : public juce::Component
{
public:
    GraphContent() : panel (loadImage (kPanel.file))
    {
        setSize (kDesignWidth, kDesignHeight);
        for (auto& s : kScreens) { screens.add (new GraphScreen (s)); addAndMakeVisible (screens.getLast()); }
        for (auto& k : kKnobs)   { knobs.add (new SpriteKnob (k));    addAndMakeVisible (knobs.getLast()); }
        for (auto& b : kButtons) { buttons.add (new SpriteToggle (b)); addAndMakeVisible (buttons.getLast()); }
    }
    void paint (juce::Graphics& g) override { g.drawImageAt (panel, kPanel.x, kPanel.y); }

    juce::OwnedArray<GraphScreen>  screens;    // 0 = grand écran, 1 = petit écran
    juce::OwnedArray<SpriteKnob>   knobs;      // ordre : PEAK_RED, GAIN, MIX
    juce::OwnedArray<SpriteToggle> buttons;    // ordre de kButtons : COMP, LIMIT, LIN, MIN
private:
    juce::Image panel;
};

} // namespace CompMixGraph
