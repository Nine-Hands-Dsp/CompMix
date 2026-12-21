// GÉNÉRÉ depuis design/assets/layout.json — ne pas éditer à la main.
#pragma once

namespace CompMix
{

constexpr int kDesignWidth  = 3600;
constexpr int kDesignHeight = 1080;

struct KnobSpec { const char* name; float cx, cy; int spriteX, spriteY, spriteSize; const char* frames;
                  int frameCount, frameCols, defaultFrame;
                  const char* gaugeTrack; const char* gaugeValues; int gaugeX, gaugeY, gaugeFrame; };
// ordre : GAIN, PEAK_REDUCTION, SC_HPF, HF, MIX, OUTPUT
inline constexpr KnobSpec kKnobs[] = {
    { "GAIN", 600.0f, 461.0f, 410, 271, 380, "Knob_Big_380_Frames.png", 129, 11, 64, "Gauge_Big_Track.png", "Gauge_Big_Values.png", 393, 254, 414 },
    { "PEAK_REDUCTION", 3000.0f, 461.0f, 2810, 271, 380, "Knob_Big_380_Frames.png", 129, 11, 64, "Gauge_Big_Track.png", "Gauge_Big_Values.png", 2793, 254, 414 },
    { "SC_HPF", 1075.0f, 365.46f, 980, 270, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallA_Track.png", "Gauge_SmallA_Values.png", 966, 256, 218 },
    { "HF", 1075.0f, 666.91f, 980, 572, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallB_Track.png", "Gauge_SmallB_Values.png", 966, 557, 218 },
    { "MIX", 2525.0f, 365.46f, 2430, 270, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallA_Track.png", "Gauge_SmallA_Values.png", 2416, 256, 218 },
    { "OUTPUT", 2525.0f, 666.91f, 2430, 572, 190, "Knob_Small_190_Frames.png", 129, 11, 64, "Gauge_SmallB_Track.png", "Gauge_SmallB_Values.png", 2416, 557, 218 },
};

struct ButtonSpec { const char* label; int x, y, w, h; float faceX, faceY; const char* off; const char* on; const char* pressOff; const char* pressOn; bool defaultOn; int radioGroup; };
// radioGroup : 0 = bouton indépendant (4X, MULTI) ; 1 = MODE (COMP / LIMIT) ; 2 = METER (GR / +4 / +10)
inline constexpr ButtonSpec kButtons[] = {
    { "COMP", 1342, 876, 162, 88, 1356.0f, 890.0f, "Btn_COMP_Off.png", "Btn_COMP_On.png", "Btn_COMP_PressOff.png", "Btn_COMP_PressOn.png", true, 1 },
    { "LIMIT", 1493, 876, 162, 88, 1507.0f, 890.0f, "Btn_LIMIT_Off.png", "Btn_LIMIT_On.png", "Btn_LIMIT_PressOff.png", "Btn_LIMIT_PressOn.png", false, 1 },
    { "GR", 1795, 876, 162, 88, 1809.0f, 890.0f, "Btn_GR_Off.png", "Btn_GR_On.png", "Btn_GR_PressOff.png", "Btn_GR_PressOn.png", true, 2 },
    { "+4", 1946, 876, 162, 88, 1960.0f, 890.0f, "Btn_plus4_Off.png", "Btn_plus4_On.png", "Btn_plus4_PressOff.png", "Btn_plus4_PressOn.png", false, 2 },
    { "+10", 2097, 876, 162, 88, 2111.0f, 890.0f, "Btn_plus10_Off.png", "Btn_plus10_On.png", "Btn_plus10_PressOff.png", "Btn_plus10_PressOn.png", false, 2 },
    { "MULTI", 3269, 876, 162, 88, 3283.5f, 890.0f, "Btn_MULTI_Off.png", "Btn_MULTI_On.png", "Btn_MULTI_PressOff.png", "Btn_MULTI_PressOn.png", false, 0 },
    { "4X", 169, 876, 162, 88, 183.5f, 890.0f, "Btn_4X_Off.png", "Btn_4X_On.png", "Btn_4X_PressOff.png", "Btn_4X_PressOn.png", true, 0 },
};

struct SpriteSpec { const char* file; int x, y, w, h; };
inline constexpr SpriteSpec kPanel        = { "Panel.png", 0, 0, 3600, 1080 };
inline constexpr SpriteSpec kPresetScreen = { "Preset_Screen.png", 1353, 100, 894, 70 };

struct LedSpec { const char* name; int x, y, w, h; const char* on; const char* off; bool defaultOn;
                 const char* halo; int haloX, haloY, haloW, haloH; };
// ordre : POWER (allumée par défaut), MULTI (éteinte par défaut)
inline constexpr LedSpec kLeds[] = {
    { "POWER", 220, 262, 60, 60, "LED_On.png", "LED_Off.png", true, "LED_Halo.png", 150, 192, 200, 200 },
    { "MULTI", 3320, 262, 60, 60, "LED_On.png", "LED_Off.png", false, "LED_Halo.png", 3250, 192, 200, 200 },
};

// ---------------- VU-mètre ----------------
inline constexpr SpriteSpec kVuBase    = { "VU_Base.png", 1330, 250, 940, 580 };
inline constexpr SpriteSpec kVuOverlay = { "VU_Overlay.png", 1330, 250, 940, 580 };
constexpr int kVuClipX = 40, kVuClipY = 40, kVuClipW = 860, kVuClipH = 500;
constexpr float kVuPivotX = 470.0f, kVuPivotY = 603.31f;
constexpr float kNeedleTipRadius = 492.987437586889f;
constexpr float kNeedleWidth     = 2.9433988778545572f;
constexpr float kNeedleDefaultDeg = 28.318722604884158f;
struct VuTick { float vu; float angleDeg; };
inline constexpr VuTick kVuTicks[] = {
    { -20.0f, -44.8028f },
    { -10.0f, -22.4014f },
    { -7.0f, -11.1302f },
    { -5.0f, 0.1409f },
    { -3.0f, 11.412f },
    { -2.0f, 17.0476f },
    { -1.0f, 22.6832f },
    { 0.0f, 28.3187f },
    { 1.0f, 33.9543f },
    { 2.0f, 39.5899f },
    { 3.0f, 44.8028f },
};

} // namespace CompMix
