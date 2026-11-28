#include <cstdlib>
#include <iostream>
#include <string>

#include "core/App.h"

// Optional, for smoke tests: --clean --mode 0..2 --benchmark --agents N --frames N --camera 1..5 --ortho --blackout --pick X Y --normals --gizmo N --freeze N --scenario N --warmup SECONDS --say "ORDER" --shot file.ppm
int main(int argc, char** argv) {
    AppOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--clean") options.clean = true;
        else if (arg == "--mode" && i + 1 < argc) options.mode = std::atoi(argv[++i]);
        else if (arg == "--benchmark") options.benchmark = true;
        else if (arg == "--no-effects") options.noEffects = true;
        else if (arg == "--agents" && i + 1 < argc) options.agents = std::atoi(argv[++i]);
        else if (arg == "--ortho") options.orthographic = true;
        else if (arg == "--pick" && i + 2 < argc) {
            options.pickAtStart = true;
            options.pickX = static_cast<float>(std::atof(argv[++i]));
            options.pickY = static_cast<float>(std::atof(argv[++i]));
        }
        else if (arg == "--scenario" && i + 1 < argc) options.scenario = std::atoi(argv[++i]);
        else if (arg == "--warmup" && i + 1 < argc) options.warmup = std::atof(argv[++i]);
        else if (arg == "--say" && i + 1 < argc) options.say = argv[++i];
        else if (arg == "--normals") options.normals = true;
        else if (arg == "--gizmo" && i + 1 < argc) options.gizmo = std::atoi(argv[++i]);
        else if (arg == "--freeze" && i + 1 < argc) options.freezeCamera = std::atoi(argv[++i]);
        else if (arg == "--blackout") options.blackout = true;
        else if (arg == "--frames" && i + 1 < argc) options.frames = std::atoi(argv[++i]);
        else if (arg == "--camera" && i + 1 < argc) options.camera = std::atoi(argv[++i]) - 1;
        else if (arg == "--shot" && i + 1 < argc) options.screenshot = argv[++i];
        else {
            std::cerr << "Argumento no reconocido: " << arg << '\n';
            return 1;
        }
    }
    try {
        App().run(options);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
