#include "ui/OrderPanel.h"

#include <cstdio>
#include <imgui.h>

#include "ui/Theme.h"

void OrderBox::add(const std::string& said, const std::vector<Reply>& replies) {
    lines.push_back("> " + said);
    for (const auto& reply : replies) {
        char time[32];
        std::snprintf(time, sizeof(time), "%.1f ms", reply.milliseconds);
        lines.push_back(std::string(reply.ok ? "  " : "  [rechazada] ") + "(" + reply.intent + ", " + time + ") " +
                        reply.message);
    }
    if (lines.size() > 60) lines.erase(lines.begin(), lines.end() - 60);
    scroll = true;
}

std::optional<std::string> drawOrderPanel(OrderBox& box, const std::string& status, float x, float y, float width,
                                          float height, bool& listen) {
    theme::panel("ordenes", x, y, width, height);
    ImGui::TextDisabled("%s", status.c_str());
    ImGui::BeginChild("conversacion", ImVec2(0, -34));
    if (box.lines.empty()) ImGui::TextWrapped("Escribe o di una orden al avatar de camisa blanca.");
    for (const auto& line : box.lines) ImGui::TextWrapped("%s", line.c_str());
    if (box.scroll) ImGui::SetScrollHereY(1.0f);
    box.scroll = false;
    ImGui::EndChild();

    std::optional<std::string> order;
    if (theme::row("Hablar", false, 66, nullptr, 29)) listen = true;
    ImGui::SameLine();
    if (box.focus) ImGui::SetKeyboardFocusHere();
    box.focus = false;
    ImGui::SetNextItemWidth(-66);
    bool send = ImGui::InputTextWithHint("##orden", "ve al aula 305", box.text, sizeof(box.text),
                                         ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    send = theme::row("Enviar", false, 60, nullptr, 29) || send;
    if (send && box.text[0] != '\0') {
        order = box.text;
        box.text[0] = '\0';
    }
    ImGui::End();
    return order;
}
