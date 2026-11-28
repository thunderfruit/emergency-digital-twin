#pragma once
#include <string>
#include <imgui.h>

// Look of the interface, from the approved mockup (mockup/index.html): dark translucent panels,
// serif small-caps titles and a white glow on whatever is selected.
namespace theme {

inline const ImU32 kInk = IM_COL32(236, 235, 230, 255);
inline const ImU32 kSoft = IM_COL32(169, 170, 166, 255);
inline const ImU32 kEdge = IM_COL32(255, 255, 255, 66);
inline const ImU32 kHair = IM_COL32(255, 255, 255, 31);
inline const ImU32 kGlass = IM_COL32(17, 18, 20, 205);
inline const ImU32 kSafe = IM_COL32(83, 200, 143, 255);
inline const ImU32 kAlarm = IM_COL32(238, 99, 82, 255);
inline const ImU32 kWarn = IM_COL32(237, 167, 74, 255);
inline const ImU32 kExplore = IM_COL32(100, 168, 238, 255);
inline const ImU32 kAssist = IM_COL32(181, 140, 239, 255);

struct Fonts {
    ImFont *body = nullptr, *title = nullptr, *heading = nullptr, *figure = nullptr, *caption = nullptr, *huge = nullptr;
};
const Fonts& fonts();

// Loads the fonts at the screen's pixel density (scale = framebuffer / window) and sets the style.
// Throws if a font file is missing.
void load(const char* fontDirectory, float scale);

// Fixed areas that follow the window; applied every frame.
void place(float x, float y, float width, float height);
// A window without title bar at a fixed place; call ImGui::End() afterwards.
void panel(const char* id, float x, float y, float width, float height, bool glass = true);

void heading(const char* text);  // serif title with a rule under it
// A row with a thin border that glows when selected. `key` is drawn as a round keycap.
bool row(const char* label, bool selected, float width = 0.0f, const char* key = nullptr, float height = 0.0f);
// "label ........ value" inside a thin border.
void field(const char* label, const char* value);
// A label followed by right-aligned numbers in equal columns (the font is not monospaced).
void columns(const char* label, const float* values, int count, const char* format = "%.3f", float labelWidth = 58.0f);
std::string title(const std::string& name);  // internal name to what a person reads
void keycap(ImDrawList* draw, ImVec2 position, const char* key);  // position: top left
float keycapWidth(const char* key);

}  // namespace theme
