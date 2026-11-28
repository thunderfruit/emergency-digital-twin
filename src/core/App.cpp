#include "core/App.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "animation/AvatarFile.h"
#include "metrics/Report.h"
#include "navigation/Route.h"
#include "simulation/States.h"
#include "render/AvatarRenderer.h"
#include "render/Cameras.h"
#include "render/DebugGeometry.h"
#include "render/Effects.h"
#include "render/LightUniforms.h"
#include "render/LineRenderer.h"
#include "render/Shader.h"
#include "render/SceneRenderer.h"
#include "ui/Hud.h"
#include "ui/Theme.h"

App::App() {
    if (!glfwInit()) throw std::runtime_error("GLFW no pudo iniciar");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    window_ = glfwCreateWindow(1280, 720, "Gemelo digital", nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("No se pudo crear un contexto OpenGL 3.3 Core");
    }
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    if (!gladLoadGL(glfwGetProcAddress)) {
        glfwDestroyWindow(window_);
        glfwTerminate();
        throw std::runtime_error("GLAD no pudo cargar OpenGL");
    }
    route_.start = floor_.rooms.front().node;
    params_.running = true;  // on screen people may run; experiments choose with --correr
    params_.origin = floor_.centre;
    startScenario(ScenarioKind::None);

    const glm::vec3 centre = floor_.centre;
    // yaw 90 degrees: looking down the corridor, towards +X.
    cameras_.push_back(std::make_unique<FreeCamera>(floor_.freeStart, 1.5708f));
    cameras_.push_back(std::make_unique<OrbitCamera>(centre, 80.0f));
    cameras_.push_back(std::make_unique<FollowCamera>());
    cameras_.push_back(std::make_unique<TopDownCamera>(centre, 75.0f));
    cameras_.push_back(std::make_unique<InspectCamera>(centre));

    glfwSetWindowUserPointer(window_, this);
    glfwSetKeyCallback(window_, [](GLFWwindow* w, int key, int, int action, int) {
        // Letters typed into the order box are not shortcuts.
        if (action == GLFW_PRESS && !ImGui::GetIO().WantTextInput)
            static_cast<App*>(glfwGetWindowUserPointer(w))->onKey(key);
    });
    glfwSetScrollCallback(window_, [](GLFWwindow* w, double, double y) {
        if (!ImGui::GetIO().WantCaptureMouse)
            static_cast<App*>(glfwGetWindowUserPointer(w))->scroll_ += static_cast<float>(y);
    });
    glfwSetMouseButtonCallback(window_, [](GLFWwindow* w, int button, int action, int) {
        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && !ImGui::GetIO().WantCaptureMouse)
            static_cast<App*>(glfwGetWindowUserPointer(w))->clickPending_ = true;
    });

    // After our callbacks: the ImGui backend chains to them.
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    int framebuffer = 0, window = 0;
    glfwGetFramebufferSize(window_, &framebuffer, nullptr);
    glfwGetWindowSize(window_, &window, nullptr);
    theme::load(ASSET_DIR "/fonts", window > 0 && framebuffer > 0 ? static_cast<float>(framebuffer) / window : 1.0f);
}

App::~App() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window_);
    glfwTerminate();
}

// x, y: framebuffer pixel from the top left.
void App::select(float x, float y, int width, int height) {
    const Camera& camera = *cameras_[active_];
    const Ray ray = rayFromPixel(x, y, width, height, camera.view(),
                                 camera.projection(static_cast<float>(width) / height));
    selection_.pixel = {x, y};
    selection_.ray = ray;
    selection_.hit = pick(objects_, unitCube(), ray);
    if (selection_.hit) {
        const glm::mat4 model = objects_[selection_.hit->object].model();
        selection_.local = glm::vec3(glm::inverse(model) * glm::vec4(selection_.hit->point, 1.0f));
    }
}

// Left button: grab a gizmo handle if there is one under the cursor, otherwise select.
void App::mouse(int width, int height) {
    // The cursor is in window units; the framebuffer may be scaled (HiDPI).
    double x = 0.0, y = 0.0;
    int windowWidth = 0, windowHeight = 0;
    glfwGetCursorPos(window_, &x, &y);
    glfwGetWindowSize(window_, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0) return;
    const glm::vec2 pixel(x * width / windowWidth, y * height / windowHeight);

    const Camera& camera = *cameras_[active_];
    const glm::mat4 V = camera.view();
    const glm::mat4 P = camera.projection(static_cast<float>(width) / height);
    const Ray ray = rayFromPixel(pixel.x, pixel.y, width, height, V, P);

    if (clickPending_) {
        clickPending_ = false;
        if (mode_ == Mode::Inspector && tools_.gizmo != GizmoMode::None && selection_.hit) {
            const SceneObject& object = objects_[selection_.hit->object];
            const auto handles = gizmoHandles(object, tools_.gizmo, gizmoSize(camera, object.position));
            dragAxis_ = pickHandle(handles, pixel, V, P, width, height, 12.0f * width / windowWidth);
            if (dragAxis_ >= 0) {
                dragStart_ = object;
                dragRay_ = ray;
                return;
            }
        }
        select(pixel.x, pixel.y, width, height);
        return;
    }
    if (dragAxis_ < 0) return;
    if (glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS || !selection_.hit) {
        dragAxis_ = -1;
        return;
    }
    dragGizmo(objects_[selection_.hit->object], dragStart_, tools_.gizmo, dragAxis_, dragRay_, ray);
}

// The route shown in green: from the chosen point to the closest stairs, with the chosen planner.
void App::replan() {
    const IPathPlanner& planner = route_.useAStar ? static_cast<const IPathPlanner&>(astar_) : dijkstra_;
    route_.nodes = planToExit(planner, world_.graph, route_.start, world_.exits, &route_.expanded);
    route_.length = routeLength(world_.graph, route_.nodes);
    routeVersion_ = world_.graphVersion;
}

void App::startScenario(ScenarioKind kind) {
    // A fire starts where the user last clicked, if they did.
    if (selection_.hit) params_.origin = {selection_.hit->point.x, 0.0f, selection_.hit->point.z};
    // An emergency on top of one in progress adds to it; 0 (or the end of the evacuation) starts over.
    if (kind != ScenarioKind::None && simulation_.emergency() && !simulation_.finished()) {
        message_ = simulation_.add(kind, params_) ? "" : "esa emergencia ya está activa (0 reinicia)";
        selection_.hit.reset();
        replan();
        return;
    }
    simulation_.start(kind, params_);
    animators_.clear();  // new people: nothing to fade from
    headings_.clear();
    selection_.hit.reset();  // object indices change with the number of agents
    dragAxis_ = -1;
    paused_ = false;
    message_.clear();
    replan();
    syncObjects();
}

void App::exportReport() {
    try {
        message_ = "CSV: " + writeReport(simulation_, DATA_DIR);
    } catch (const std::exception& error) {
        message_ = error.what();
    }
}

// One entry point for orders: typed today, spoken later.
void App::sendOrder(const std::string& text) {
    answer(text, orders_.process(text));
}

// Shows, records and speaks what the engine did.
void App::answer(const std::string& text, const std::vector<Reply>& replies) {
    if (replies.empty()) return;
    orderBox_.add(text, replies);
    try {
        appendLog(DATA_DIR "/../transcripts/commands.csv", text, replies);
    } catch (const std::exception& error) {
        message_ = error.what();
    }
    // An order may have restarted the scenario or blocked a passage.
    selection_.hit.reset();
    dragAxis_ = -1;
    paused_ = false;
    syncObjects();
    replan();
    std::string spoken;
    for (const auto& reply : replies) spoken += reply.message + " ";
    if (speak_) voice_.say(spoken);
}

std::string App::sceneSummary() {
    const Agent& avatar = world_.agents.at(static_cast<size_t>(orders_.avatar()));
    return std::string("escenario ") + simulation_.scenarioName() + ", " + std::to_string(world_.agents.size()) +
           " agentes, evacuados " + std::to_string(simulation_.evacuated()) + ", avatar en x " +
           std::to_string(static_cast<int>(avatar.position.x)) + ", estado " + avatar.state->name() +
           ". Lugares: aulas 301, 302, 304, 305 y 306, oficinas, comision, escaleras oeste, central y este.";
}

void App::listen() { voice_.talk(sceneSummary()); }

void App::toggleManual() {
    const int guide = orders_.avatar();
    const bool manual = std::string(world_.agents.at(static_cast<size_t>(guide)).state->name()) == "manual";
    world_.agents[guide].drive = glm::vec2(0.0f);
    if (manual) giveState(world_, guide, std::make_unique<ExploreState>());
    else giveState(world_, guide, std::make_unique<ManualState>());
    message_ = manual ? "avatar autónomo" : "control manual: flechas mueven y giran, Mayús corre, retroceso reacciona (B sale)";
}

void App::drive() {
    Agent& guide = world_.agents.at(static_cast<size_t>(orders_.avatar()));
    // An order replaces the manual state; whatever was being pressed must not stay applied.
    if (std::string(guide.state->name()) != "manual" || ImGui::GetIO().WantTextInput) {
        guide.drive = glm::vec2(0.0f);
        return;
    }
    const auto axis = [this](int positive, int negative) {
        return static_cast<float>(glfwGetKey(window_, positive) == GLFW_PRESS) -
               static_cast<float>(glfwGetKey(window_, negative) == GLFW_PRESS);
    };
    guide.drive = {axis(GLFW_KEY_RIGHT, GLFW_KEY_LEFT), axis(GLFW_KEY_UP, GLFW_KEY_DOWN)};
    if (glfwGetKey(window_, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) guide.drive.y *= 2.0f;  // run
}

void App::animate(float dt) {
    animators_.resize(world_.agents.size());
    headings_.resize(world_.agents.size(), 0.0f);
    for (size_t i = 0; i < world_.agents.size(); ++i) {
        const Agent& agent = world_.agents[i];
        const std::string state = agent.state->name();
        const float turned = std::atan2(std::sin(agent.heading - headings_[i]), std::cos(agent.heading - headings_[i]));
        headings_[i] = agent.heading;
        if (dt <= 0.0f) continue;
        // Startled: the ground shakes, the alarm just reached them, they warn or have no way out.
        const bool reacting = world_.shaking || state == "advertir" || state == "esperar" ||
                              (world_.alarm && state == "explorar") ||
                              (state == "manual" && glfwGetKey(window_, GLFW_KEY_BACKSPACE) == GLFW_PRESS);
        const float speed = glm::length(agent.velocity);
        // Whoever is still walking keeps walking: the reaction is a standing clip and would slide.
        animators_[i].update(dt, speed, turned / dt, reacting && speed < 0.3f);
    }
}

void App::syncObjects() {
    objects_.resize(floor_.objects.size() + world_.agents.size() + world_.obstacles.size());
    // A classroom door shuts when the passage through it is blocked.
    for (const Door& door : floor_.doors) {
        const bool closed = world_.graph.edges[door.edge].blocked || world_.graph.edges[door.edge + 1].blocked;
        const auto leaves = doorLeaves(door, closed);
        std::copy(leaves.begin(), leaves.end(), objects_.begin() + static_cast<long>(door.object));
    }
    size_t i = floor_.objects.size();
    for (const auto& agent : world_.agents) {
        const std::string state = agent.state->name();
        glm::vec3 color(0.2f, 0.6f, 0.95f);  // exploring
        if (state == "advertir") color = {1.0f, 0.6f, 0.1f};
        else if (state == "evacuar") color = {0.2f, 0.85f, 0.35f};
        else if (state == "auxiliar") color = {0.7f, 0.35f, 0.9f};
        else if (state == "esperar") color = {0.95f, 0.2f, 0.2f};
        const float height = agent.reducedMobility ? 1.3f : 1.7f;
        SceneObject& object = objects_[i++];
        object.name = agent.name + " (" + state + ")";
        // Whoever is out is parked under the floor.
        object.position = {agent.position.x, agent.evacuated ? -50.0f : height / 2, agent.position.z};
        object.scale = {0.4f, height, 0.4f};
        if (i == floor_.objects.size() + 1 + static_cast<size_t>(orders_.avatar())) color = {0.95f, 0.95f, 0.95f};
        object.color = color;
    }
    for (const auto& box : world_.obstacles) {
        const glm::vec2 centre = (box.min + box.max) * 0.5f, size = box.max - box.min;
        objects_[i++] = makeBox("obstaculo", {centre.x, 0.5f, centre.y}, {size.x, 1.0f, size.y}, {0.8f, 0.7f, 0.1f});
    }
}

// Draws the screens of the current mode and carries out what was pressed.
void App::drawHud(int width, int height, const glm::mat4& view, const glm::mat4& projection,
                  const std::string& voiceStatus) {
    HudActions actions;
    const HudState state{mode_,      active_, paused_,      simulation_, floor_,
                         route_,     message_, voiceStatus, orders_.avatar(), params_.origin};
    drawFrame(state, actions);
    if (mode_ == Mode::Simulation) {
        drawSimulationMode(state, params_, orderBox_, actions);
        if (selection_.hit) {  // where M, X and the fire would apply
            const PipelineTrace at = tracePoint(selection_.hit->point, glm::mat4(1.0f), view, projection, width, height);
            const ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
            if (at.clip.w > 0.0f)
                ImGui::GetBackgroundDrawList()->AddCircleFilled(
                    ImVec2(at.window.x / scale.x, (height - at.window.y) / scale.y), 5.0f, theme::kAlarm);
        }
    } else if (mode_ == Mode::Present) {
        drawPresentation(state, orderBox_);
    } else {
        drawInspector(*cameras_[active_], tools_, selection_, objects_, width, height);
        if (selection_.hit && tools_.gizmo == GizmoMode::None) {
            const PipelineTrace at = tracePoint(selection_.hit->point, glm::mat4(1.0f), view, projection, width, height);
            const ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
            if (at.clip.w > 0.0f)
                drawPickActions({at.window.x / scale.x, (height - at.window.y) / scale.y},
                                objects_[selection_.hit->object].name.c_str(), actions);
        }
    }

    if (actions.mode) mode_ = *actions.mode;
    if (actions.camera) active_ = *actions.camera;
    if (actions.light) toggleGroup(world_.lights, *actions.light);
    if (actions.pause) paused_ = !paused_;
    if (actions.exportCsv) exportReport();
    if (actions.listen) listen();
    if (actions.planner) onKey(GLFW_KEY_I);
    if (actions.startHere) onKey(GLFW_KEY_M);
    if (actions.block) onKey(GLFW_KEY_X);
    if (actions.fireAt) {
        params_.origin = *actions.fireAt;
        selection_.hit.reset();  // otherwise the picked point would win over the plan
    }
    if (actions.blockAt) {
        const int edge = nearestEdge(world_.graph, *actions.blockAt);
        if (edge >= 0) world_.setBlocked(edge, !world_.graph.edges[edge].blocked);
        replan();
    }
    if (actions.start) startScenario(*actions.start);
    if (actions.order) sendOrder(*actions.order);
    if (actions.camera) showTitle();
}

void App::onKey(int key) {
    if (key >= GLFW_KEY_1 && key < GLFW_KEY_1 + static_cast<int>(cameras_.size())) active_ = key - GLFW_KEY_1;
    else if (key >= GLFW_KEY_6 && key <= GLFW_KEY_9) startScenario(static_cast<ScenarioKind>(key - GLFW_KEY_6 + 1));
    else if (key == GLFW_KEY_0) startScenario(ScenarioKind::None);
    else if (key == GLFW_KEY_SPACE) paused_ = !paused_;
    else if (key == GLFW_KEY_O) exportReport();
    else if (key == GLFW_KEY_B) toggleManual();
    else if (key == GLFW_KEY_C) listen();
    else if (key == GLFW_KEY_Z) voice_.repeat();
    else if (key == GLFW_KEY_Y) voice_.useModel = !voice_.useModel;
    else if (key == GLFW_KEY_U) voice_.lipSync = !voice_.lipSync;
    else if (key == GLFW_KEY_ENTER) {
        mode_ = Mode::Simulation;
        orderBox_.focus = true;
    }
    else if (key == GLFW_KEY_P) cameras_[active_]->orthographic = !cameras_[active_]->orthographic;
    else if (key == GLFW_KEY_J) toggleGroup(world_.lights, Light::Group::Sun);
    else if (key == GLFW_KEY_L) toggleGroup(world_.lights, Light::Group::Main);
    else if (key == GLFW_KEY_K) toggleGroup(world_.lights, Light::Group::Emergency);
    else if (key == GLFW_KEY_G || key == GLFW_KEY_R || key == GLFW_KEY_V) {
        const GizmoMode mode = key == GLFW_KEY_G ? GizmoMode::Translate
                             : key == GLFW_KEY_R ? GizmoMode::Rotate : GizmoMode::Scale;
        tools_.gizmo = tools_.gizmo == mode ? GizmoMode::None : mode;
        mode_ = Mode::Inspector;
    }
    else if (key == GLFW_KEY_I) {
        route_.useAStar = !route_.useAStar;
        replan();
    }
    else if (key == GLFW_KEY_M && selection_.hit) {  // start from the node nearest to the picked point
        route_.start = nearestNode(world_.graph, selection_.hit->point);
        replan();
    }
    else if (key == GLFW_KEY_X && selection_.hit) {  // block or free the passage nearest to it
        const int edge = nearestEdge(world_.graph, selection_.hit->point);
        if (edge >= 0) world_.setBlocked(edge, !world_.graph.edges[edge].blocked);
        replan();
    }
    else if (key == GLFW_KEY_H) mode_ = mode_ == Mode::Present ? Mode::Simulation : Mode::Present;
    else if (key == GLFW_KEY_N) tools_.normals = !tools_.normals;
    else if (key == GLFW_KEY_T) tools_.tangents = !tools_.tangents;
    else if (key == GLFW_KEY_F) {
        tools_.frozen = !tools_.frozen;
        int width = 0, height = 0;
        glfwGetFramebufferSize(window_, &width, &height);
        if (height > 0)
            tools_.frozenVP = cameras_[active_]->projection(static_cast<float>(width) / height) * cameras_[active_]->view();
    }
    else if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window_, GLFW_TRUE);
    showTitle();
}

void App::showTitle() {
    const Camera& camera = *cameras_[active_];
    const std::string title = std::string("Gemelo digital | camara ") + camera.name() + " | " +
                              (camera.orthographic ? "ortografica" : "perspectiva") +
                              "";
    glfwSetWindowTitle(window_, title.c_str());
}

// Right button drags to look; the left button stays free for picking.
CameraInput App::readInput() {
    const auto axis = [this](int positive, int negative) {
        return static_cast<float>(glfwGetKey(window_, positive) == GLFW_PRESS) -
               static_cast<float>(glfwGetKey(window_, negative) == GLFW_PRESS);
    };
    CameraInput input;
    if (!ImGui::GetIO().WantTextInput)
        input.move = {axis(GLFW_KEY_D, GLFW_KEY_A), axis(GLFW_KEY_E, GLFW_KEY_Q), axis(GLFW_KEY_W, GLFW_KEY_S)};
    double x = 0.0, y = 0.0;
    glfwGetCursorPos(window_, &x, &y);
    if (glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS && !ImGui::GetIO().WantCaptureMouse)
        input.look = {static_cast<float>(x - cursorX_) * 0.005f, static_cast<float>(cursorY_ - y) * 0.005f};
    cursorX_ = x;
    cursorY_ = y;
    input.zoom = scroll_;
    scroll_ = 0.0f;
    return input;
}

void App::saveScreenshot(const std::string& path, int width, int height) const {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    for (int row = height - 1; row >= 0; --row)  // OpenGL rows start at the bottom
        file.write(reinterpret_cast<const char*>(pixels.data()) + static_cast<size_t>(row) * width * 3, width * 3);
    if (!file) throw std::runtime_error("No se pudo escribir " + path);
}

void App::run(const AppOptions& options) {
    active_ = std::clamp(options.camera, 0, static_cast<int>(cameras_.size()) - 1);
    cameras_[active_]->orthographic = options.orthographic;
    if (options.blackout) {
        setGroup(world_.lights, Light::Group::Sun, false);
        setGroup(world_.lights, Light::Group::Main, false);
        setGroup(world_.lights, Light::Group::Emergency, true);
    }
    showTitle();
    glfwGetCursorPos(window_, &cursorX_, &cursorY_);

    Shader shader(SHADER_DIR "/basic.vert", SHADER_DIR "/basic.frag");
    SceneRenderer renderer(ASSET_DIR "/textures");
    Shader skin(SHADER_DIR "/skin.vert", SHADER_DIR "/basic.frag");
    std::vector<SkinnedMesh> people;
    for (int i = 0; i < kAvatarCount; ++i) {
        // A member's own scan replaces the placeholder: assets/avatars/avatar1.glb (or .gltf) to 4.
        const std::string base = ASSET_DIR "/avatars/avatar" + std::to_string(i + 1);
        std::string file;
        for (const char* extension : {".glb", ".gltf"})
            if (std::filesystem::exists(base + extension)) file = base + extension;
        try {
            people.push_back(file.empty() ? buildAvatar(i) : loadAvatar(file));
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            people.push_back(buildAvatar(i));
        }
    }
    AvatarRenderer avatars(people);
    Shader sky(SHADER_DIR "/sky.vert", SHADER_DIR "/sky.frag");
    unsigned skyVao = 0;  // the sky triangle needs no vertices, but core profile needs a VAO
    glGenVertexArrays(1, &skyVao);
    Shader depth(SHADER_DIR "/basic.vert", SHADER_DIR "/shadow.frag");
    Shader skinDepth(SHADER_DIR "/skin.vert", SHADER_DIR "/shadow.frag");
    ShadowMap shadowMap;
    AmbientOcclusion occlusion(SHADER_DIR);
    FireParticles fire(SHADER_DIR);
    if (options.noEffects) tools_.effects = {false, false, false, false, true};
    // What the sun camera has to cover: the whole building.
    glm::vec3 low(1e9f), high(-1e9f);
    for (const auto& object : floor_.objects) {
        low = glm::min(low, object.position - object.scale * 0.5f);
        high = glm::max(high, object.position + object.scale * 0.5f);
    }
    LineRenderer lines(SHADER_DIR "/line.vert", SHADER_DIR "/line.frag");
    tools_.normals = options.normals;
    tools_.gizmo = static_cast<GizmoMode>(std::clamp(options.gizmo, 0, 3));
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    const double step = 1.0 / 60.0;
    if (options.agents > 0) {
        params_.agents = options.agents;
        startScenario(ScenarioKind::None);
    }
    // Scripted runs must end by themselves: a hidden window (Wayland) never gets the vsync signal.
    if (options.benchmark || options.frames > 0) glfwSwapInterval(0);
    if (options.scenario > 0) startScenario(static_cast<ScenarioKind>(std::clamp(options.scenario, 0, 4)));
    speak_ = options.frames == 0;
    mode_ = options.pickAtStart ? Mode::Inspector : static_cast<Mode>(std::clamp(options.mode, 0, 2));
    if (!options.say.empty()) {
        sendOrder(options.say);
        for (const auto& line : orderBox_.lines) std::cout << line << '\n';
    }
    for (double t = 0.0; t < options.warmup; t += step) simulation_.step(step);
    double previous = glfwGetTime();
    double pending = 0.0;
    const double began = glfwGetTime();
    int drawn = 0;
    for (int frame = 0; !glfwWindowShouldClose(window_) && (options.frames == 0 || frame < options.frames); ++frame) {
        glfwPollEvents();
        const double now = glfwGetTime();
        const double elapsed = std::min(now - previous, 0.25);  // avoid a burst of steps after a stall
        previous = now;
        pending += elapsed;
        world_.running = params_.running;
        drive();
        while (pending >= step) {
            if (!paused_ && !simulation_.finished()) simulation_.step(step);
            pending -= step;
        }
        syncObjects();
        animate(paused_ || simulation_.finished() ? 0.0f : static_cast<float>(elapsed));
        if (const auto heard = voice_.update()) {
            if (heard->transcript.text.empty() || heard->transcript.confidence < 0.4f) {
                orderBox_.lines.push_back("(voz) no te entendi: \"" + heard->transcript.text + "\"");
                orderBox_.scroll = true;
                voice_.say("No te entendi. Repite la orden.");
            } else {
                char note[96];
                std::snprintf(note, sizeof(note), "(voz) confianza %.2f, texto %.1f s, intencion %.1f s%s",
                              heard->transcript.confidence, heard->sttMs / 1000.0, heard->modelMs / 1000.0,
                              heard->keywordsOnly ? " [frases fijas]" : " [Ollama]");
                orderBox_.lines.push_back(note);
                answer(heard->transcript.text, orders_.run(heard->intents, heard->speechEnd));
            }
        }
        if (routeVersion_ != world_.graphVersion) replan();
        if (selection_.hit && selection_.hit->object >= static_cast<int>(objects_.size())) selection_.hit.reset();

        // Follow the selected agent, or else the first one still inside.
        const int firstAgent = static_cast<int>(floor_.objects.size());
        const int agentCount = static_cast<int>(world_.agents.size());
        int followed = selection_.hit ? selection_.hit->object - firstAgent : -1;
        if (std::string(world_.agents[orders_.avatar()].state->name()) == "manual") followed = orders_.avatar();
        if (followed < 0 || followed >= agentCount || world_.agents[followed].evacuated)
            for (followed = 0; followed + 1 < agentCount && world_.agents[followed].evacuated; ++followed) {}
        static_cast<FollowCamera&>(*cameras_[2]).setTarget(world_.agents[followed].position + glm::vec3(0.0f, 0.85f, 0.0f));

        Camera& camera = *cameras_[active_];
        auto* walker = dynamic_cast<FreeCamera*>(&camera);
        const glm::vec3 before = walker ? walker->position() : glm::vec3(0.0f);
        camera.update(elapsed, readInput());
        if (walker) walker->setPosition(slideCamera(before, walker->position(), walls_));

        int width = 0, height = 0;
        glfwGetFramebufferSize(window_, &width, &height);
        if (width > 0 && height > 0) {  // minimised windows report 0
            // Open air: the sky follows the sun switch.
            bool day = false;
            glm::vec3 sunDirection(0.0f, -1.0f, 0.0f);
            for (const auto& light : world_.lights)
                if (light.group == Light::Group::Sun) {
                    day = day || light.enabled;
                    sunDirection = light.direction;
                }
            const glm::mat4 view = camera.view();
            const glm::mat4 projection = camera.projection(static_cast<float>(width) / height);
            // w = 1: eye position (perspective). w = 0: one view direction for all (orthographic).
            const glm::mat4 world = glm::inverse(view);
            const glm::vec3 eyePosition(world[3]);
            const glm::vec4 eye = camera.orthographic ? glm::vec4(glm::vec3(world[2]), 0.0f) : world[3];

            // Ceilings are taken away when looking from above them (parked under the floor, as the
            // evacuated agents are, so nothing draws or picks them).
            const bool ceilings = tools_.effects.roofs && eyePosition.y < 3.2f;
            for (size_t i = 0; i < floor_.objects.size(); ++i)
                if (floor_.objects[i].name == "techo")
                    objects_[i].position.y = ceilings ? floor_.objects[i].position.y : -50.0f;

            // Each agent's pose and placement, used by the shadow pass and by the colour pass.
            std::vector<std::array<glm::mat4, kJoints>> bones(world_.agents.size());
            std::vector<glm::mat4> models(world_.agents.size());
            for (size_t i = 0; i < world_.agents.size(); ++i) {
                const Agent& agent = world_.agents[i];
                if (agent.evacuated) continue;
                Pose pose = animators_[i].pose();
                const bool guide = static_cast<int>(i) == orders_.avatar();
                applyViseme(pose, guide ? voice_.mouth() : Viseme::Rest);
                bones[i] = skinMatrices(pose, people[i % people.size()].offsets);
                models[i] = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), agent.position), agent.heading,
                                                   glm::vec3(0.0f, 1.0f, 0.0f)),
                                       glm::vec3(agent.reducedMobility ? 0.8f : 1.0f));
            }
            const auto drawAvatars = [&](const Shader& program) {
                for (size_t i = 0; i < world_.agents.size(); ++i)
                    if (!world_.agents[i].evacuated)
                        avatars.draw(program, i, models[i], bones[i], objects_[floor_.objects.size() + i].color);
            };

            // First pass: depth from the sun.
            const bool shadows = tools_.effects.shadows && day;
            const glm::mat4 sunView = ShadowMap::sunView(sunDirection, low, high);
            const glm::mat4 sunProjection = ShadowMap::sunProjection(low, high);
            if (shadows) {
                shadowMap.begin();
                for (const Shader* program : {&depth, &skinDepth}) {
                    program->use();
                    glUniformMatrix4fv(glGetUniformLocation(program->id(), "view"), 1, GL_FALSE, glm::value_ptr(sunView));
                    glUniformMatrix4fv(glGetUniformLocation(program->id(), "projection"), 1, GL_FALSE,
                                       glm::value_ptr(sunProjection));
                }
                depth.use();
                renderer.draw(depth, objects_, floor_.objects.size(), world_.agents.size());
                skinDepth.use();
                drawAvatars(skinDepth);
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
            shadowMap.bind(2);

            // Second pass: the picture, into textures when occlusion will be applied.
            const bool occlude = tools_.effects.ssao;
            if (occlude) occlusion.begin(width, height);
            glViewport(0, 0, width, height);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            const Smoke smoke = world_.smoke.empty() ? Smoke{glm::vec3(0.0f), 0.0f} : world_.smoke[0];
            // What the building and the avatars share.
            const auto frameUniforms = [&](const Shader& program, float specular) {
                program.use();
                const auto at = [&program](const char* name) { return glGetUniformLocation(program.id(), name); };
                glUniformMatrix4fv(at("view"), 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(at("projection"), 1, GL_FALSE, glm::value_ptr(projection));
                glUniform4fv(at("eye"), 1, glm::value_ptr(eye));
                glUniform1f(at("ambient"), day ? 0.42f : 0.08f);
                glUniform1f(at("specularStrength"), specular);
                glUniform4f(at("smoke"), smoke.centre.x, smoke.centre.y, smoke.centre.z, smoke.radius);
                glUniform1i(at("shadows"), shadows);
                glUniform1i(at("shadowMap"), 2);
                glUniformMatrix4fv(at("sunMatrix"), 1, GL_FALSE, glm::value_ptr(sunProjection * sunView));
                // Samplers of different kinds may not share a unit, even when unused.
                glUniform1i(at("diffuseMap"), 0);
                glUniform1i(at("normalMap"), 1);
                glUniform1f(at("opacity"), 1.0f);
                uploadLights(program, world_.lights);
            };
            // Behind everything: drawn first, without touching the depth buffer.
            sky.use();
            const glm::mat4 turnOnly = glm::inverse(projection * glm::mat4(glm::mat3(view)));
            glUniformMatrix4fv(glGetUniformLocation(sky.id(), "inverseViewProjection"), 1, GL_FALSE,
                               glm::value_ptr(turnOnly));
            glUniform1f(glGetUniformLocation(sky.id(), "day"), day ? 1.0f : 0.0f);
            glDisable(GL_DEPTH_TEST);
            glBindVertexArray(skyVao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glEnable(GL_DEPTH_TEST);

            frameUniforms(shader, 0.1f);
            renderer.draw(shader, objects_, floor_.objects.size(), world_.agents.size(), tools_.effects.normalMaps);
            frameUniforms(skin, 0.1f);
            glUniform1i(glGetUniformLocation(skin.id(), "textured"), 0);
            glUniform1i(glGetUniformLocation(skin.id(), "bumped"), 0);
            drawAvatars(skin);
            // Transparent things last: glass, then fire and smoke.
            shader.use();
            renderer.drawGlass(shader, objects_, eyePosition);
            if (tools_.effects.particles && smoke.radius > 0.0f)
                fire.draw(view, projection, smoke.centre, smoke.radius, static_cast<float>(world_.time), day ? 1.0f : 0.35f);
            if (occlude) occlusion.end(projection);

            if (options.freezeCamera >= 1 && options.freezeCamera <= static_cast<int>(cameras_.size()) && frame == 0) {
                Camera& source = *cameras_[options.freezeCamera - 1];
                source.farPlane = 25.0f;  // short enough to be seen whole
                tools_.frozenVP = source.projection(static_cast<float>(width) / height) * source.view();
                tools_.frozen = true;
            }
            mouse(width, height);
            if (options.pickAtStart && frame == 0) select(options.pickX, options.pickY, width, height);

            auto debug = debugLines(objects_, tools_.normals, tools_.tangents,
                                    tools_.frozen ? &tools_.frozenVP : nullptr);
            for (const auto& line : routeLines(world_.graph, route_.nodes)) debug.push_back(line);
            lines.draw(debug, projection * view);

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            if (!options.clean) {
                const std::string voiceStatus = voice_.status() + (voice_.useModel ? "  |  Y: Ollama" : "  |  Y: frases fijas") +
                                                (voice_.lipSync ? "  |  U: labios sí" : "  |  U: labios no");
                drawHud(width, height, view, projection, voiceStatus);
            }
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            if (!options.screenshot.empty() && frame == options.frames - 1)
                saveScreenshot(options.screenshot, width, height);
        }
        glfwSwapBuffers(window_);
        ++drawn;
    }
    if (options.benchmark && drawn > 0) {
        const double ms = (glfwGetTime() - began) * 1000.0 / drawn;
        std::cout << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << ", " << world_.agents.size()
                  << " agentes: " << ms << " ms por cuadro, " << 1000.0 / ms << " FPS\n";
    }

    if (const GLenum error = glGetError(); error != GL_NO_ERROR)
        throw std::runtime_error("Error de OpenGL " + std::to_string(error));
}
