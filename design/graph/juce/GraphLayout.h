// GÉNÉRÉ depuis design/graph/assets/layout.json — ne pas éditer à la main.
#pragma once

namespace CompMixGraph
{

constexpr int kDesignWidth  = 3600;
constexpr int kDesignHeight = 1080;

struct KnobSpec { const char* name; float cx, cy; int spriteX, spriteY, spriteSize; const char* frames;
                  int frameCount, frameCols, defaultFrame;
                  const char* gaugeTrack; const char* gaugeValues; int gaugeX, gaugeY, gaugeFrame; };
// ordre : PEAK_RED, GAIN, MIX
inline constexpr KnobSpec kKnobs[] = {
    { "PEAK_RED", 1178.76f, 912.5f, 1131, 865, 95, "Knob_95_Frames.png", 129, 11, 64, "Gauge_K1_Track.png", "Gauge_K1_Values.png", 1118, 852, 120 },
    { "GAIN", 1586.64f, 912.5f, 1539, 865, 95, "Knob_95_Frames.png", 129, 11, 64, "Gauge_K2_Track.png", "Gauge_K2_Values.png", 1526, 852, 120 },
    { "MIX", 1994.51f, 912.5f, 1947, 865, 95, "Knob_95_Frames.png", 129, 11, 64, "Gauge_K3_Track.png", "Gauge_K3_Values.png", 1934, 852, 120 },
};

struct ButtonSpec { const char* label; int x, y, w, h; float faceX, faceY; const char* off; const char* on; const char* pressOff; const char* pressOn; bool defaultOn; int radioGroup; };
// radioGroup : 1 = MODE (COMP / LIMIT) ; 2 = PHASE (LIN / MIN)
inline constexpr ButtonSpec kButtons[] = {
    { "COMP", 2665, 876, 162, 88, 2679.5f, 890.0f, "Btn_COMP_Off.png", "Btn_COMP_On.png", "Btn_COMP_PressOff.png", "Btn_COMP_PressOn.png", true, 1 },
    { "LIMIT", 2816, 876, 162, 88, 2830.5f, 890.0f, "Btn_LIMIT_Off.png", "Btn_LIMIT_On.png", "Btn_LIMIT_PressOff.png", "Btn_LIMIT_PressOn.png", false, 1 },
    { "LIN", 3118, 876, 162, 88, 3132.5f, 890.0f, "Btn_LIN_Off.png", "Btn_LIN_On.png", "Btn_LIN_PressOff.png", "Btn_LIN_PressOn.png", true, 2 },
    { "MIN", 3269, 876, 162, 88, 3283.5f, 890.0f, "Btn_MIN_Off.png", "Btn_MIN_On.png", "Btn_MIN_PressOff.png", "Btn_MIN_PressOn.png", false, 2 },
};

struct SpriteSpec { const char* file; int x, y, w, h; };
inline constexpr SpriteSpec kPanel = { "Panel.png", 0, 0, 3600, 1080 };

// Écrans : base (bevel + affichage noir) -> contenu dynamique -> verre. dispX/Y/W/H = zone d'affichage, relative au composant.
struct ScreenSpec { const char* name; int x, y, w, h; const char* base; const char* glass; const char* exampleContent;
                    float dispX, dispY, dispW, dispH; bool glassInDisplay; };
// ordre : Big (graphique, reflet uniquement dans le bevel), Small (infos, reflet complet)
inline constexpr ScreenSpec kScreens[] = {
    { "Big", 169, 74, 3262, 730, "Screen_Big_Base.png", "Screen_Big_Glass.png", nullptr, 31.5f, 31.0f, 3199.0f, 667.0f, false },
    { "Small", 169, 854, 313, 165, "Screen_Small_Base.png", "Screen_Small_Glass.png", "Screen_Small_Example_Content.png", 21.5f, 21.0f, 270.0f, 122.0f, true },
};

} // namespace CompMixGraph
