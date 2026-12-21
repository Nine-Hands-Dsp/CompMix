// Exemple d'éditeur : met le contenu 3600x1080 à l'échelle (ici 50 % -> 1800x540). Adapter au processeur du plugin.
#pragma once
#include <JuceHeader.h>
#include "GraphUI.h"

class GraphEditorExample : public juce::AudioProcessorEditor
{
public:
    explicit GraphEditorExample (juce::AudioProcessor& p, float scale = 0.5f) : juce::AudioProcessorEditor (p)
    {
        addAndMakeVisible (content);
        content.setTransform (juce::AffineTransform::scale (scale));
        setSize (juce::roundToInt (CompMixGraph::kDesignWidth * scale), juce::roundToInt (CompMixGraph::kDesignHeight * scale));
        // Liaison : content.knobs[i] (PEAK_RED, GAIN, MIX), content.buttons[i] (COMP, LIMIT, LIN, MIN), content.screens[0]->paintContent = ...;
    }
private:
    CompMixGraph::GraphContent content;
};
