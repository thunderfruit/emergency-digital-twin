#pragma once
#include <memory>
#include <string>
#include <vector>

#include "ai/CommandProcessor.h"
#include "animation/Animator.h"
#include "navigation/Planners.h"
#include "render/Camera.h"
#include "scene/Floor3.h"
#include "scene/SceneObject.h"
#include "simulation/Simulation.h"
#include "ui/Hud.h"
#include "voice/VoiceSession.h"
#include "simulation/World.h"

struct GLFWwindow;

struct AppOptions {
    int frames = 0;          // > 0 runs that many frames and exits
    int camera = 0;          // starting camera, 0 to 4
    bool orthographic = false;
    int agents = 0;          // > 0 replaces the number of agents
    bool benchmark = false;  // no vsync; prints the mean frame time
    int mode = 0;            // 0 simulation, 1 inspector, 2 presentation
    bool clean = false;      // no interface at all
    bool noEffects = false;  // without shadows, normal maps, occlusion and particles
    bool blackout = false;   // start with only the emergency lights
    bool normals = false;
    int gizmo = 0;           // 0 none, 1 move, 2 rotate, 3 scale
    int scenario = 0;        // 0 none, 1 alarm, 2 fire, 3 earthquake, 4 crowd
    double warmup = 0.0;     // seconds simulated before the first frame
    int freezeCamera = 0;    // 1 to 5: keep that camera's frustum to look at it
    bool pickAtStart = false;
    float pickX = 0.0f, pickY = 0.0f;  // framebuffer pixel from the top left
    std::string say;         // an order sent at the first frame; replies go to the terminal
    std::string screenshot;  // PPM written on the last frame (needs frames > 0)
};

// Fixed simulation step, rendering as fast as vsync allows.
class App {
public:
    App();
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void run(const AppOptions& options);

private:
    void onKey(int key);
    void drawHud(int width, int height, const glm::mat4& view, const glm::mat4& projection,
                 const std::string& voiceStatus);
    void select(float x, float y, int width, int height);
    void mouse(int width, int height);
    void replan();
    void startScenario(ScenarioKind kind);
    void exportReport();
    void sendOrder(const std::string& text);
    void answer(const std::string& said, const std::vector<Reply>& replies);
    void listen();
    std::string sceneSummary();
    void toggleManual();
    void drive();  // arrow keys to the avatar under manual control
    void animate(float dt);
    void syncObjects();  // agents and obstacles as boxes after the building
    CameraInput readInput();
    void showTitle();
    void saveScreenshot(const std::string& path, int width, int height) const;

    GLFWwindow* window_ = nullptr;
    Floor3 floor_ = makeFloor3();
    Simulation simulation_{floor_};
    SpatialGrid walls_{simulation_.walls()};  // for the walking camera
    World& world_ = simulation_.world();  // stays valid: a restart assigns into it
    std::vector<SceneObject> objects_ = floor_.objects;
    Params params_;
    bool paused_ = false;
    std::string message_;
    int routeVersion_ = -1;
    CommandProcessor orders_{simulation_, floor_};
    std::vector<Animator> animators_;  // one per agent
    std::vector<float> headings_;      // last frame's, to know how fast they turn
    OrderBox orderBox_;
    VoiceSession voice_{EXTERNAL_DIR};
    bool speak_ = true;  // off in scripted runs
    std::vector<std::unique_ptr<Camera>> cameras_;
    int active_ = 0;
    double cursorX_ = 0.0;
    double cursorY_ = 0.0;
    float scroll_ = 0.0f;
    DijkstraPlanner dijkstra_;
    AStarPlanner astar_;
    RouteState route_;
    Selection selection_;
    bool clickPending_ = false;
    Tools tools_;
    Mode mode_ = Mode::Simulation;
    int dragAxis_ = -1;
    SceneObject dragStart_;
    Ray dragRay_;
};
