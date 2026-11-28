#include "ui/InspectorPanel.h"

#include <imgui.h>

#include "render/DebugGeometry.h"
#include "render/Pipeline.h"
#include "ui/Theme.h"

namespace {

// One of M, V, P, written as on paper: one row per line (GLM stores columns).
void matrices(const glm::mat4* model, const glm::mat4& V, const glm::mat4& P) {
    static int shown = 1;
    const char* const names[] = {"M", "V", "P"};
    const float third = (ImGui::GetContentRegionAvail().x - 12) / 3;
    for (int i = 0; i < 3; ++i) {
        if (i) ImGui::SameLine();
        if (theme::row(names[i], shown == i, third)) shown = i;
    }
    if (shown == 0 && !model) {
        ImGui::TextDisabled("Elige un objeto para ver su matriz M.");
        return;
    }
    const glm::mat4& m = shown == 0 ? *model : shown == 1 ? V : P;
    for (int row = 0; row < 4; ++row) {
        const float values[4] = {m[0][row], m[1][row], m[2][row], m[3][row]};
        ImGui::PushID(row);
        theme::columns("", values, 4, "%.3f", 0.0f);
        ImGui::PopID();
    }
}

void stages(const PipelineTrace& t) {
    theme::columns("Local", &t.local.x, 3);
    theme::columns("Mundo", &t.world.x, 3);
    theme::columns("Vista", &t.view.x, 3);
    theme::columns("Recorte", &t.clip.x, 4);  // x y z w
    theme::columns("NDC", &t.ndc.x, 3);
    theme::columns("Ventana", &t.window.x, 3);
    ImGui::TextUnformatted(t.insideClip ? "dentro del volumen de recorte" : "FUERA del volumen de recorte");
}

void tools(Tools& t, const Selection& selection, const std::vector<SceneObject>& objects) {
    theme::heading("Efectos");
    ImGui::Checkbox("Sombras", &t.effects.shadows);
    ImGui::SameLine(150);
    ImGui::Checkbox("Normal mapping", &t.effects.normalMaps);
    ImGui::Checkbox("SSAO", &t.effects.ssao);
    ImGui::SameLine(150);
    ImGui::Checkbox("Fuego y humo", &t.effects.particles);
    ImGui::Checkbox("Techos", &t.effects.roofs);
    theme::heading("Ver");
    ImGui::Checkbox("Normales (N)", &t.normals);
    ImGui::SameLine();
    ImGui::Checkbox("Tangentes (T)", &t.tangents);
    ImGui::TextUnformatted(t.frozen ? "frustum fijado (F): cambia de cámara para verlo"
                                    : "F: fijar el frustum de esta cámara");
    if (!t.frozen) return;

    int count[3] = {0, 0, 0};
    for (const auto& object : objects) ++count[static_cast<int>(classify(object.model(), t.frozenVP))];
    ImGui::Text("recorte: %d dentro, %d cruzan, %d fuera", count[0], count[1], count[2]);
    const char* names[] = {"izq", "der", "abajo", "arriba", "near", "far"};
    const auto planes = frustumPlanes(t.frozenVP);
    for (int i = 0; i < 6; ++i)
        ImGui::Text("%-6s %6.2fx %6.2fy %6.2fz %8.2f", names[i], planes[i].x, planes[i].y, planes[i].z, planes[i].w);
    if (selection.hit) {
        const glm::mat4 model = objects[selection.hit->object].model();
        glm::vec3 corner[3];
        for (int k = 0; k < 3; ++k)
            corner[k] = glm::vec3(model * glm::vec4(unitCube()[selection.hit->triangle * 3 + k].position, 1.0f));
        const size_t kept = clipTriangle(corner[0], corner[1], corner[2], t.frozenVP).size();
        ImGui::Text("triángulo elegido: %d vertices tras recortar", static_cast<int>(kept));
    }
}

}  // namespace

void drawInspector(Camera& camera, Tools& state, const Selection& selection,
                   const std::vector<SceneObject>& objects, int width, int height) {
    const glm::mat4 V = camera.view();
    const glm::mat4 P = camera.projection(static_cast<float>(width) / height);

    const ImVec2 window = ImGui::GetIO().DisplaySize;
    theme::panel("inspector", window.x - 340.0f, 72.0f, 318.0f, window.y - 72.0f - 42.0f);

    theme::heading(selection.hit ? theme::title(objects[selection.hit->object].name).c_str() : "Inspector");
    if (selection.hit)
        ImGui::TextDisabled("Triángulo %d, vértice %d, a %.2f m", selection.hit->triangle, selection.hit->vertex,
                            selection.hit->distance);
    else
        ImGui::TextDisabled("Clic izquierdo sobre un objeto.");
    const char* const gizmos[] = {"Elegir", "Mover (G)", "Rotar (R)", "Escalar (V)"};
    const float half = (ImGui::GetContentRegionAvail().x - 6) / 2;
    for (int i = 0; i < 4; ++i) {
        if (i % 2) ImGui::SameLine();
        if (theme::row(gizmos[i], static_cast<int>(state.gizmo) == i, half)) state.gizmo = static_cast<GizmoMode>(i);
    }

    if (selection.hit) {
        const Hit& hit = *selection.hit;
        const glm::mat4 model = objects[hit.object].model();
        theme::heading("El punto, etapa por etapa");
        stages(tracePoint(selection.local, model, V, P, width, height));
        matrices(&model, V, P);
    } else {
        theme::heading("Matrices");
        matrices(nullptr, V, P);
    }

    theme::heading("Cámara");
    ImGui::TextDisabled("%s, viewport %d x %d", camera.name(), width, height);
    ImGui::Checkbox("Ortográfica (P)", &camera.orthographic);
    ImGui::SetNextItemWidth(-90);
    ImGui::SliderFloat("Campo visual", &camera.fovDegrees, 20.0f, 120.0f, "%.1f");
    // near and far ranges do not overlap, so near < far always holds.
    ImGui::SetNextItemWidth(-90);
    ImGui::SliderFloat("Near", &camera.nearPlane, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetNextItemWidth(-90);
    ImGui::SliderFloat("Far", &camera.farPlane, 10.0f, 500.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
    tools(state, selection, objects);

    if (!selection.hit) {
        ImGui::End();
        return;
    }
    const Hit& hit = *selection.hit;
    const SceneObject& object = objects[hit.object];
    const glm::mat4 model = object.model();
    const glm::vec3 local = selection.local;

    theme::heading("Vértice más cercano");
    stages(tracePoint(unitCube()[hit.vertex].position, model, V, P, width, height));
    theme::heading("Rayo y objeto");
    ImGui::Text("pixel %.0f %.0f (origen arriba)", selection.pixel.x, selection.pixel.y);
    ImGui::Text("o  %.3f %.3f %.3f", selection.ray.origin.x, selection.ray.origin.y, selection.ray.origin.z);
    ImGui::Text("d  %.3f %.3f %.3f", selection.ray.direction.x, selection.ray.direction.y, selection.ray.direction.z);
    ImGui::Text("posición %.2f %.2f %.2f", object.position.x, object.position.y, object.position.z);
    ImGui::Text("escala %.2f %.2f %.2f", object.scale.x, object.scale.y, object.scale.z);
    ImGui::End();

    ImDrawList* draw = ImGui::GetBackgroundDrawList()  /* above the scene, below the panel */;
    const ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;

    // Gizmo: red X, green Y, blue Z.
    if (state.gizmo != GizmoMode::None) {
        const auto handles = gizmoHandles(object, state.gizmo, gizmoSize(camera, object.position));
        const ImU32 colors[] = {IM_COL32(240, 70, 70, 255), IM_COL32(80, 220, 80, 255), IM_COL32(80, 140, 255, 255)};
        for (int axis = 0; axis < 3; ++axis) {
            for (size_t i = 0; i + 1 < handles[axis].size(); ++i) {
                const PipelineTrace a = tracePoint(handles[axis][i], glm::mat4(1.0f), V, P, width, height);
                const PipelineTrace b = tracePoint(handles[axis][i + 1], glm::mat4(1.0f), V, P, width, height);
                if (a.clip.w <= 0.0f || b.clip.w <= 0.0f) continue;
                draw->AddLine(ImVec2(a.window.x / scale.x, (height - a.window.y) / scale.y),
                              ImVec2(b.window.x / scale.x, (height - b.window.y) / scale.y), colors[axis], 3.0f);
                if (state.gizmo != GizmoMode::Rotate) {
                    const ImVec2 tip(b.window.x / scale.x, (height - b.window.y) / scale.y);
                    if (state.gizmo == GizmoMode::Translate) draw->AddCircleFilled(tip, 6.0f, colors[axis]);
                    else draw->AddRectFilled(ImVec2(tip.x - 5, tip.y - 5), ImVec2(tip.x + 5, tip.y + 5), colors[axis]);
                }
            }
        }
    }

    // Outline of the triangle (yellow), the point (red) and the vertex (green).
    const auto screen = [&](const glm::vec3& position, ImVec2& out) {
        const PipelineTrace t = tracePoint(position, model, V, P, width, height);
        out = ImVec2(t.window.x / scale.x, (height - t.window.y) / scale.y);
        return t.clip.w > 0.0f;  // behind the eye cannot be drawn
    };
    const int first = hit.triangle * 3;
    ImVec2 corner[3], point, vertex;
    bool visible = true;
    for (int k = 0; k < 3; ++k) visible = screen(unitCube()[first + k].position, corner[k]) && visible;
    if (visible) draw->AddTriangle(corner[0], corner[1], corner[2], IM_COL32(255, 220, 0, 255), 2.0f);
    if (screen(local, point)) draw->AddCircleFilled(point, 5.0f, IM_COL32(255, 60, 60, 255));
    if (screen(unitCube()[hit.vertex].position, vertex)) draw->AddCircle(vertex, 7.0f, IM_COL32(80, 255, 120, 255), 0, 2.0f);
}

