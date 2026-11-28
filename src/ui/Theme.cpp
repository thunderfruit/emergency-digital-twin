#include "ui/Theme.h"

#include <algorithm>
#include <cstring>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace theme {

namespace {

Fonts loaded;
constexpr float kKeyHeight = 18.0f;

// Soft halo around a rectangle: several outlines, each wider and fainter.
void glow(ImDrawList* draw, ImVec2 min, ImVec2 max, int r, int g, int b, float rounding) {
    for (int i = 1; i <= 5; ++i)
        draw->AddRect(ImVec2(min.x - i, min.y - i), ImVec2(max.x + i, max.y + i), IM_COL32(r, g, b, 80 / (i + 1)),
                      rounding + i);
}

}  // namespace

const Fonts& fonts() { return loaded; }

void load(const char* directory, float scale) {
    ImGuiIO& io = ImGui::GetIO();
    const std::string folder = std::string(directory) + "/";
    const auto font = [&](const char* file, float size) {
        ImFont* result = io.Fonts->AddFontFromFileTTF((folder + file).c_str(), size * scale);
        if (!result) throw std::runtime_error("No se pudo cargar la fuente " + folder + file);
        return result;
    };
    loaded.body = font("Montserrat-Medium.ttf", 13.0f);
    loaded.title = font("MarcellusSC-Regular.ttf", 25.0f);
    loaded.heading = font("MarcellusSC-Regular.ttf", 15.0f);
    loaded.figure = font("Montserrat-Medium.ttf", 38.0f);
    loaded.caption = font("Montserrat-Medium.ttf", 19.0f);
    loaded.huge = font("Montserrat-Medium.ttf", 52.0f);
    io.FontGlobalScale = 1.0f / scale;  // drawn at their nominal size, with sharp pixels

    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    style.WindowRounding = 14.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 8.0f;
    style.ChildRounding = 8.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.WindowPadding = ImVec2(12, 11);
    style.FramePadding = ImVec2(9, 5);
    style.ItemSpacing = ImVec2(6, 5);
    style.ScrollbarSize = 9.0f;
    const auto color = [&](ImGuiCol id, ImU32 value) { style.Colors[id] = ImGui::ColorConvertU32ToFloat4(value); };
    color(ImGuiCol_Text, kInk);
    color(ImGuiCol_TextDisabled, kSoft);
    color(ImGuiCol_WindowBg, kGlass);
    color(ImGuiCol_Border, kHair);
    color(ImGuiCol_FrameBg, IM_COL32(255, 255, 255, 15));
    color(ImGuiCol_FrameBgHovered, IM_COL32(255, 255, 255, 32));
    color(ImGuiCol_FrameBgActive, IM_COL32(255, 255, 255, 45));
    color(ImGuiCol_Button, IM_COL32(255, 255, 255, 0));
    color(ImGuiCol_ButtonHovered, IM_COL32(255, 255, 255, 26));
    color(ImGuiCol_ButtonActive, IM_COL32(255, 255, 255, 48));
    color(ImGuiCol_SliderGrab, kInk);
    color(ImGuiCol_SliderGrabActive, kInk);
    color(ImGuiCol_CheckMark, kSafe);
    color(ImGuiCol_Separator, kEdge);
    color(ImGuiCol_ScrollbarBg, IM_COL32(0, 0, 0, 0));
}

void place(float x, float y, float width, float height) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(std::max(width, 40.0f), std::max(height, 30.0f)), ImGuiCond_Always);
}

void panel(const char* id, float x, float y, float width, float height, bool glass) {
    place(x, y, width, height);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   (glass ? 0 : ImGuiWindowFlags_NoBackground);
    ImGui::Begin(id, nullptr, flags & ~(glass ? ImGuiWindowFlags_NoScrollbar : 0));
}

void heading(const char* text) {
    ImGui::PushFont(loaded.heading);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(ImVec2(at.x, at.y - 2), ImVec2(at.x + ImGui::GetContentRegionAvail().x, at.y - 2), kEdge);
    ImGui::Dummy(ImVec2(0, 2));
}

float keycapWidth(const char* key) { return std::max(kKeyHeight, ImGui::CalcTextSize(key).x * 0.85f + 10.0f); }

void keycap(ImDrawList* draw, ImVec2 position, const char* key) {
    const float width = keycapWidth(key);
    draw->AddRect(position, ImVec2(position.x + width, position.y + kKeyHeight), kEdge, kKeyHeight / 2);
    const float size = loaded.body->FontSize * ImGui::GetIO().FontGlobalScale * 0.85f;
    const ImVec2 text = loaded.body->CalcTextSizeA(size, 1000.0f, 0.0f, key);
    draw->AddText(loaded.body, size,
                  ImVec2(position.x + (width - text.x) / 2, position.y + (kKeyHeight - text.y) / 2), kSoft, key);
}

bool row(const char* label, bool selected, float width, const char* key, float height) {
    if (width <= 0.0f) width = ImGui::GetContentRegionAvail().x;
    if (height <= 0.0f) height = 28.0f;
    const ImVec2 min = ImGui::GetCursorScreenPos(), max(min.x + width, min.y + height);
    ImGui::PushID(label);
    const bool pressed = ImGui::InvisibleButton("row", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float rounding = 4.0f;
    if (selected || hovered) draw->AddRectFilled(min, max, IM_COL32(255, 255, 255, 18), rounding);
    if (selected) glow(draw, min, max, 255, 255, 255, rounding);
    draw->AddRect(min, max, selected ? IM_COL32_WHITE : (hovered ? kEdge : kHair), rounding);
    const char* end = std::strstr(label, "##");  // after "##" is only part of the id
    const ImVec2 text = ImGui::CalcTextSize(label, end);
    const bool tall = height > 40.0f;  // tiles: label on top, keycap at the bottom
    const float x = tall || key ? min.x + 9 : min.x + (width - text.x) / 2;
    draw->AddText(ImVec2(x, tall ? min.y + 8 : min.y + (height - text.y) / 2), kInk, label, end);
    if (key)
        keycap(draw, ImVec2(max.x - keycapWidth(key) - 6, tall ? max.y - kKeyHeight - 6 : min.y + (height - kKeyHeight) / 2), key);
    return pressed;
}

void columns(const char* label, const float* values, int count, const char* format, float labelWidth) {
    const float left = ImGui::GetCursorPosX(), width = ImGui::GetContentRegionAvail().x;
    ImGui::TextDisabled("%s", label);
    const float column = (width - labelWidth) / count;
    for (int i = 0; i < count; ++i) {
        char text[32];
        std::snprintf(text, sizeof(text), format, values[i]);
        ImGui::SameLine(left + labelWidth + column * (i + 1) - ImGui::CalcTextSize(text).x);
        ImGui::TextUnformatted(text);
    }
}

std::string title(const std::string& name) {
    std::string text = name.rfind("la ", 0) == 0 ? name.substr(3) : name;
    const std::pair<const char*, const char*> known[] = {{"hoja", "Hoja de puerta"}, {"mesa", "Carpeta o mesa"},
                                                         {"decor", "Detalle"},        {"escalon", "Escalón"},
                                                         {"pared", "Pared"},          {"dintel", "Dintel"}};
    for (const auto& [from, to] : known)
        if (text == from) return to;
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

void field(const char* label, const char* value) {
    const ImVec2 min = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x, height = 25.0f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRect(min, ImVec2(min.x + width, min.y + height), kHair, 3.0f);
    const float y = min.y + (height - ImGui::GetTextLineHeight()) / 2;
    draw->AddText(ImVec2(min.x + 9, y), kInk, label);
    draw->AddText(ImVec2(min.x + width - ImGui::CalcTextSize(value).x - 9, y), kInk, value);
    ImGui::Dummy(ImVec2(width, height));
}

}  // namespace theme
