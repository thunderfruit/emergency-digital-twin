#include "ui/Hud.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <imgui.h>

#include "ui/Theme.h"

namespace {

constexpr float kDockHeight = 162.0f, kDockBottom = 42.0f, kRightWidth = 318.0f, kSide = 22.0f;

ImVec2 screen() { return ImGui::GetIO().DisplaySize; }

std::string format(const char* pattern, double a) {
    char text[64];
    std::snprintf(text, sizeof(text), pattern, a);
    return text;
}

ImU32 stateColor(const char* state) {
    if (!std::strcmp(state, "advertir")) return theme::kWarn;
    if (!std::strcmp(state, "evacuar")) return theme::kSafe;
    if (!std::strcmp(state, "auxiliar")) return theme::kAssist;
    if (!std::strcmp(state, "esperar")) return theme::kAlarm;
    return theme::kExplore;
}

bool emergency(const HudState& s) { return std::strcmp(s.simulation.scenarioName(), "sin emergencia") != 0; }

std::string clockText(const HudState& s) {
    if (!emergency(s)) return s.paused ? "Sin emergencia, en pausa" : "Sin emergencia";
    std::string text = s.simulation.scenarioName();
    text[0] = static_cast<char>(text[0] - 'a' + 'A');
    for (size_t at = text.find('+'); at != std::string::npos; at = text.find('+', at + 3)) text.replace(at, 1, " + ");
    return text + format(", %.0f s", s.simulation.world().time) + (s.paused ? ", en pausa" : "");
}

// A rounded strip of toggle buttons; returns the index pressed or -1.
int pills(const char* id, const char* const* labels, const bool* active, int count, float right, float y) {
    float width = 10.0f;
    for (int i = 0; i < count; ++i) width += ImGui::CalcTextSize(labels[i]).x + 22.0f;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 18.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(5, 4));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    theme::panel(id, right - width, y, width, 36.0f);
    int pressed = -1;
    for (int i = 0; i < count; ++i) {
        if (i) ImGui::SameLine();
        if (theme::row(labels[i], active[i], ImGui::CalcTextSize(labels[i]).x + 22.0f, nullptr, 27.0f)) pressed = i;
    }
    ImGui::End();
    ImGui::PopStyleVar(3);
    return pressed;
}

float pillsWidth(const char* const* labels, int count) {
    float width = 10.0f;
    for (int i = 0; i < count; ++i) width += ImGui::CalcTextSize(labels[i]).x + 22.0f;
    return width;
}

// Live evacuation plan, seen from above, drawn from the same boxes and graph as the 3D building.
void plan(const HudState& s, float x, float y, float width, float height, HudActions& actions) {
    theme::panel("plano", x, y, width, height);
    const ImVec2 origin = ImGui::GetCursorScreenPos(), area = ImGui::GetContentRegionAvail();
    ImGui::InvisibleButton("clic", area, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);

    glm::vec2 low(1e9f), high(-1e9f);
    for (const auto& object : s.floor.objects) {
        low = glm::min(low, glm::vec2(object.position.x - object.scale.x / 2, object.position.z - object.scale.z / 2));
        high = glm::max(high, glm::vec2(object.position.x + object.scale.x / 2, object.position.z + object.scale.z / 2));
    }
    const float scale = std::min(area.x / (high.x - low.x), area.y / (high.y - low.y));
    const ImVec2 start(origin.x + (area.x - (high.x - low.x) * scale) / 2, origin.y + (area.y - (high.y - low.y) * scale) / 2);
    const auto to = [&](float wx, float wz) { return ImVec2(start.x + (wx - low.x) * scale, start.y + (wz - low.y) * scale); };

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const auto box = [&](const SceneObject& o, ImU32 color) {
        draw->AddRectFilled(to(o.position.x - o.scale.x / 2, o.position.z - o.scale.z / 2),
                            to(o.position.x + o.scale.x / 2, o.position.z + o.scale.z / 2), color);
    };
    for (const auto& object : s.floor.objects)
        if (object.name == "piso") box(object, IM_COL32(255, 255, 255, 22));
    for (const auto& object : s.floor.objects) {
        if (object.name == "escalon") box(object, IM_COL32(83, 200, 143, 110));
        if (object.name == "pared") {
            const ImVec2 a = to(object.position.x - object.scale.x / 2, object.position.z - object.scale.z / 2);
            const ImVec2 b = to(object.position.x + object.scale.x / 2, object.position.z + object.scale.z / 2);
            draw->AddRectFilled(a, ImVec2(std::max(b.x, a.x + 1), std::max(b.y, a.y + 1)), IM_COL32(217, 216, 210, 190));
        }
    }
    const World& world = s.simulation.world();
    for (const auto& room : s.floor.rooms)
        if (room.name.rfind("Aula ", 0) == 0) {
            const glm::vec3 at = world.graph.nodes[room.node];
            const ImVec2 p = to(at.x - 3.5f, at.z);
            draw->AddText(ImVec2(p.x, p.y - 7), theme::kSoft, room.name.c_str() + 5);
        }
    for (const auto& smoke : world.smoke)
        draw->AddCircleFilled(to(smoke.centre.x, smoke.centre.z), smoke.radius * scale, IM_COL32(238, 99, 82, 70), 40);
    for (const auto& edge : world.graph.edges)
        if (edge.blocked) {
            const glm::vec3 a = world.graph.nodes[edge.from], b = world.graph.nodes[edge.to];
            draw->AddLine(to(a.x, a.z), to(b.x, b.z), theme::kAlarm, 4.0f);
        }
    for (size_t i = 0; i < world.agents.size(); ++i) {
        const Agent& agent = world.agents[i];
        if (agent.evacuated) continue;
        const ImVec2 p = to(agent.position.x, agent.position.z);
        const bool guide = static_cast<int>(i) == s.avatar;
        draw->AddCircleFilled(p, guide ? 3.5f : 2.5f, guide ? IM_COL32_WHITE : stateColor(agent.state->name()));
    }
    const ImVec2 mark = to(s.origin.x, s.origin.z);
    draw->AddCircle(mark, 5.0f, theme::kWarn, 0, 1.5f);

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Clic: foco del incendio. Clic derecho: bloquear o liberar el paso.");
        const ImVec2 mouse = ImGui::GetMousePos();
        const glm::vec3 point((mouse.x - start.x) / scale + low.x, 0.0f, (mouse.y - start.y) / scale + low.y);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) actions.fireAt = point;
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) actions.blockAt = point;
    }
    ImGui::End();
}

struct Counts {
    int n[5] = {};
    int total = 0, out = 0;
};

const char* const kStates[] = {"explorar", "advertir", "evacuar", "auxiliar", "esperar"};
const char* const kStateNames[] = {"Explorar", "Advertir", "Evacuar", "Auxiliar", "Esperar"};

Counts count(const World& world) {
    Counts c;
    c.total = static_cast<int>(world.agents.size());
    for (const auto& agent : world.agents) {
        c.out += agent.evacuated;
        for (int i = 0; i < 5; ++i) c.n[i] += !agent.evacuated && !std::strcmp(agent.state->name(), kStates[i]);
    }
    return c;
}

void status(const HudState& s, float x, float y, float width, float height) {
    const Counts c = count(s.simulation.world());
    theme::panel("estado", x, y, width, height);
    ImGui::PushFont(theme::fonts().figure);
    ImGui::Text("%d", c.out);
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 20);
    ImGui::Text("de %d fuera", c.total);
    ImGui::TextDisabled("%s", clockText(s).c_str());

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float full = ImGui::GetContentRegionAvail().x;
    draw->AddRectFilled(at, ImVec2(at.x + full, at.y + 5), theme::kHair);
    float left = at.x;
    for (int i = 0; i < 5; ++i) {
        const float part = full * c.n[i] / std::max(c.total, 1);
        draw->AddRectFilled(ImVec2(left, at.y), ImVec2(left + part, at.y + 5), stateColor(kStates[i]));
        left += part;
    }
    // Two columns, placed by hand: dot, name and count.
    const float line = ImGui::GetTextLineHeight() + 2;
    for (int i = 0; i < 5; ++i) {
        const ImVec2 p(at.x + (i % 2) * (full / 2 + 4), at.y + 11 + (i / 2) * line);
        draw->AddCircleFilled(ImVec2(p.x + 4, p.y + 7), 3.5f, stateColor(kStates[i]));
        draw->AddText(ImVec2(p.x + 13, p.y), theme::kInk, kStateNames[i]);
        const std::string value = std::to_string(c.n[i]);
        draw->AddText(ImVec2(p.x + full / 2 - 8 - ImGui::CalcTextSize(value.c_str()).x, p.y), theme::kInk, value.c_str());
    }
    ImGui::End();
}

void sidePanel(const HudState& s, Params& params, HudActions& actions) {
    theme::panel("lateral", screen().x - kRightWidth - kSide, 72.0f, kRightWidth,
                 screen().y - 72.0f - kDockBottom - kDockHeight - 10.0f);
    theme::heading("Ruta de evacuación");
    const char* from = "punto del pasillo";
    for (const auto& room : s.floor.rooms)
        if (room.node == s.route.start) from = room.name.c_str();
    theme::field("Desde", from);
    if (s.route.nodes.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, theme::kAlarm);
        theme::field("Hasta", "SIN RUTA a ninguna escalera");
        ImGui::PopStyleColor();
    } else {
        std::string to = "Salida";
        for (const auto& exit : s.floor.exits)
            if (exit.node == s.route.nodes.back()) to = theme::title(exit.name);
        theme::field("Hasta", to.c_str());
        const std::string length = format("%.1f m", s.route.length) + format(", unos %.0f s", s.route.length / 1.2f);
        theme::field("Distancia", length.c_str());
    }
    if (theme::row(s.route.useAStar ? "Algoritmo: A*" : "Algoritmo: Dijkstra", false, 0.0f, "I", 25.0f))
        actions.planner = true;
    ImGui::TextDisabled("Examinó %d nodos.", s.route.expanded);

    theme::heading("Escenario");
    ImGui::SetNextItemWidth(-70);
    ImGui::SliderInt("Agentes", &params.agents, 1, 120);
    int seed = static_cast<int>(params.seed);
    ImGui::SetNextItemWidth(-70);
    if (ImGui::InputInt("Semilla", &seed)) params.seed = static_cast<unsigned>(std::max(seed, 0));
    ImGui::Checkbox("Pueden correr", &params.running);
    ImGui::Checkbox("Evitar humo y gente", &params.riskAware);
    const float third = (ImGui::GetContentRegionAvail().x - 12) / 3;
    if (theme::row(s.paused ? "Seguir##pausa" : "Pausar##pausa", s.paused, third)) actions.pause = true;
    ImGui::SameLine();
    if (theme::row("Reiniciar", false, third)) actions.start = ScenarioKind::None;
    ImGui::SameLine();
    if (theme::row("Guardar", false, third)) actions.exportCsv = true;
    ImGui::TextDisabled("Congestión %.0f agente-s, %d colisiones", s.simulation.congestionSeconds(),
                        s.simulation.collisions());
    if (!s.message.empty()) ImGui::TextWrapped("%s", s.message.c_str());
    ImGui::End();
}

}  // namespace

void drawFrame(const HudState& s, HudActions& actions) {
    const ImVec2 size = screen();
    ImDrawList* back = ImGui::GetBackgroundDrawList();
    // Darken the top and the bottom so text reads over any sky or floor.
    const ImU32 dark = IM_COL32(8, 9, 10, 150), none = IM_COL32(8, 9, 10, 0);
    back->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(size.x, 130), dark, dark, none, none);
    if (s.mode != Mode::Present)
        back->AddRectFilledMultiColor(ImVec2(0, size.y - 190), size, none, none, dark, dark);

    ImFont* title = theme::fonts().title;
    const float titleSize = title->FontSize * ImGui::GetIO().FontGlobalScale;
    const char* name = "Pool de aulas, tercer piso";
    back->AddText(title, titleSize, ImVec2(kSide + 1, 17), IM_COL32(0, 0, 0, 160), name);
    back->AddText(title, titleSize, ImVec2(kSide, 16), theme::kInk, name);

    if (s.mode != Mode::Present) {
        const char* const lights[] = {"Sol", "Techo", "Emergencia"};
        const Light::Group groups[] = {Light::Group::Sun, Light::Group::Main, Light::Group::Emergency};
        bool on[3] = {};
        for (const auto& light : s.simulation.world().lights)
            for (int i = 0; i < 3; ++i) on[i] = on[i] || (light.group == groups[i] && light.enabled);
        const int light = pills("luces", lights, on, 3, size.x - kSide, 12);
        if (light >= 0) actions.light = groups[light];

        const char* const cameras[] = {"Libre", "Orbital", "Seguir", "Planta", "Detalle"};
        bool active[5] = {};
        active[s.camera] = true;
        const float right = size.x - kSide - pillsWidth(lights, 3) - 14;
        if (right - pillsWidth(cameras, 5) > 330) {  // narrow windows keep the keys 1 to 5
            const int camera = pills("camaras", cameras, active, 5, right, 12);
            if (camera >= 0) actions.camera = camera;
        }
    }

    // Modes. Faded while presenting, so they do not compete with the scene.
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, s.mode == Mode::Present ? 0.35f : 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 7));
    theme::panel("modos", kSide - 6, 56, 202, 118, false);
    ImGui::PushFont(theme::fonts().heading);
    const char* const modes[] = {"Simulación", "Inspector", "Presentar"};
    for (int i = 0; i < 3; ++i) {
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddRectFilled(at, ImVec2(at.x + 190, at.y + 30), theme::kGlass, 4.0f);
        if (theme::row(modes[i], static_cast<int>(s.mode) == i, 190, nullptr, 30)) actions.mode = static_cast<Mode>(i);
    }
    ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleVar(3);

    if (s.mode == Mode::Present) return;
    const struct {
        const char *key, *what;
    } hints[] = {{"C", "Hablar"},     {"Enter", "Escribir"},     {"H", "Presentar"}, {"0", "Reiniciar"},
                 {"Espacio", "Pausa"}, {"O", "Guardar CSV"},       {"B", "Control manual"}, {"WASD", "Moverse"}};
    ImDrawList* front = ImGui::GetForegroundDrawList();
    float x = kSide;
    for (const auto& hint : hints) {
        const float width = theme::keycapWidth(hint.key) + 7 + ImGui::CalcTextSize(hint.what).x;
        if (x + width > size.x - kSide) break;
        theme::keycap(front, ImVec2(x, size.y - 29), hint.key);
        front->AddText(ImVec2(x + theme::keycapWidth(hint.key) + 7, size.y - 27), theme::kSoft, hint.what);
        x += width + 20;
    }
}

void drawSimulationMode(const HudState& s, Params& params, OrderBox& orders, HudActions& actions) {
    sidePanel(s, params, actions);

    const ImVec2 size = screen();
    const float y = size.y - kDockBottom - kDockHeight;
    const bool wide = size.x >= 1100;
    const float planWidth = std::min(392.0f, size.x * 0.31f);
    float x = kSide;
    plan(s, x, y, planWidth, kDockHeight, actions);
    x += planWidth + 10;

    // Emergencies as four tiles.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
    theme::panel("emergencias", x - 6, y - 6, 226, kDockHeight + 12, false);
    const char* const labels[] = {"Alarma", "Incendio", "Sismo", "Congestión"};
    const char* const keys[] = {"6", "7", "8", "9"};
    const ImVec2 tile(104, (kDockHeight - 6) / 2);
    for (int i = 0; i < 4; ++i) {
        if (i % 2) ImGui::SameLine();
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const bool active = s.simulation.active(static_cast<ScenarioKind>(i + 1));
        ImGui::GetWindowDrawList()->AddRectFilled(at, ImVec2(at.x + tile.x, at.y + tile.y),
                                                  active ? IM_COL32(120, 36, 30, 225) : theme::kGlass, 8.0f);
        if (theme::row(labels[i], active, tile.x, keys[i], tile.y)) actions.start = static_cast<ScenarioKind>(i + 1);
    }
    ImGui::End();
    ImGui::PopStyleVar();
    x += 224;

    if (wide) {
        status(s, x, y, 236, kDockHeight);
        x += 246;
    }
    actions.order = drawOrderPanel(orders, s.voice, x, y, std::max(size.x - kSide - x, 240.0f), kDockHeight,
                                   actions.listen);
}

void drawPresentation(const HudState& s, const OrderBox& orders) {
    const ImVec2 size = screen();
    const Counts c = count(s.simulation.world());
    ImGui::PushStyleColor(ImGuiCol_Border, emergency(s) ? theme::kAlarm : theme::kSafe);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 14));
    theme::panel("letrero", kSide, size.y - 170, 250, 148);
    theme::heading(clockText(s).c_str());
    ImGui::PushFont(theme::fonts().huge);
    ImGui::Text("%d / %d", c.out, c.total);
    ImGui::PopFont();
    ImGui::TextUnformatted("fuera");
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    if (orders.lines.empty()) return;
    // Subtitle: the reply without its "(intent, time)" prefix.
    std::string reply = orders.lines.back();
    const size_t prefix = reply.find(") ");
    if (prefix != std::string::npos) reply = reply.substr(prefix + 2);
    ImGui::PushFont(theme::fonts().caption);
    const float widest = std::min(520.0f, size.x - 320.0f);
    const ImVec2 text = ImGui::CalcTextSize(reply.c_str(), nullptr, false, widest - 26);
    const float width = text.x + 28;
    theme::panel("subtitulo", std::max((size.x - width) / 2, 290.0f), size.y - text.y - 52, width, text.y + 26);
    ImGui::TextWrapped("%s", reply.c_str());
    ImGui::End();
    ImGui::PopFont();
}

void drawPickActions(glm::vec2 at, const char* label, HudActions& actions) {
    const ImVec2 size = screen();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 18.0f);
    theme::panel("acciones", std::clamp(at.x + 18, 230.0f, size.x - kRightWidth - kSide - 220), std::clamp(at.y - 50, 80.0f, size.y - 160), 200, 104);
    ImGui::TextUnformatted(theme::title(label).c_str());
    if (theme::row("Salir desde aquí", false, 0.0f, "M", 27)) actions.startHere = true;
    if (theme::row("Bloquear paso", false, 0.0f, "X", 27)) actions.block = true;
    ImGui::End();
    ImGui::PopStyleVar();
}
