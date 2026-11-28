# Emergency Digital Twin

[Español](README.es.md)

An interactive 3D model of a university classroom floor that simulates emergencies, compares evacuation routes and takes voice orders through an avatar. C++17, OpenGL 3.3 Core and hand-written GLSL.

![Fire scenario with 40 agents](docs/img/fire.jpg)

**Status:** in progress (Computer Graphics final project). Dimensions are estimated, not measured, and the avatars are placeholders. **It is not a safety certification.** The interface and the documents in `docs/` are in Spanish.

## Screenshots

**Inspector: picking and the pipeline stages of a point**

![Inspector: picking and the pipeline stages of a point](docs/img/inspector.jpg)

**Top camera during a fire**

![Top camera during a fire](docs/img/top-view.jpg)

## Features

- **Rendering:** five cameras, Blinn-Phong lighting, shadows, normal mapping, SSAO, transparency, fire and smoke.
- **Inspection tools:** picking, transform gizmos, frustum culling view, normals and tangents, and the pipeline matrices step by step.
- **Navigation:** A* and Dijkstra with blockable passages and optional risk-aware routing.
- **Simulation:** fixed-step agents with explore, warn, evacuate, assist and wait states; alarm, fire, earthquake and congestion scenarios; per-agent CSV output.
- **Animation:** 24-joint skeleton with skinning, four clips and lip shapes; custom avatars can be loaded from glTF.
- **Voice:** fully local (Whisper, Ollama, Piper) with a closed list of twelve intents; user text is never executed.

## Architecture

| Module | Responsibility |
|---|---|
| `core`, `ui` | Window, main loop, panels |
| `render`, `scene` | Cameras, lights, effects, building model, glTF export |
| `physics`, `navigation`, `simulation` | Collisions, route planners, agents and scenarios (no OpenGL) |
| `animation` | Skeleton, clips, skinning |
| `voice`, `ai` | Audio, speech tools, intent parsing and command validation |
| `metrics` | CSV reports |

The simulation advances at 1/60 s independently of rendering, so the same seed and binary repeat a run. Class diagram and extension guide: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Getting started

Requires CMake 3.20+, a C++17 compiler, git and internet access on the first build. Tested only on Fedora 45.

```bash
sudo dnf install cmake gcc-c++ ninja-build git glfw-devel mesa-libGL-devel   # Fedora
git clone https://github.com/thunderfruit/emergency-digital-twin.git && cd emergency-digital-twin
cmake -S . -B build
cmake --build build
./build/digital_twin
```

Voice is optional: `./tools/setup_voice.sh` (about 1.5 GB; needs Ollama). See [docs/VOICE.md](docs/VOICE.md).

## Controls

| Key | Action |
|---|---|
| 1-5 | Choose camera |
| W A S D, Q E, right drag, wheel | Move, look, zoom |
| 6 7 8 9, 0 | Alarm, fire, earthquake, congestion; reset |
| Click, M, X, I | Pick a point, route from it, block a passage, switch A*/Dijkstra |
| Enter, C | Type or speak an order |
| B, H, Esc | Manual avatar control, presentation mode, quit |

The full list is in the [Spanish README](README.es.md).

## Tests and experiments

```bash
ctest --test-dir build --output-on-failure
./build/twin_experiment incendio 40 1        # scenario, agents, seed (no window)
python3 tools/run_experiments.py build
```

## Limitations

- No fire or structural model: no heat, toxicity, damage or panic; stairs are not simulated.
- Fixed phrases and no context between orders; voice has only been evaluated with synthetic speech.
- Windows and other distributions are untested.

## License

Code under [MIT](LICENSE). Textures taken from photos of university signs and the fonts in `assets/fonts` are not covered; see [docs/ASSETS_LICENSES.md](docs/ASSETS_LICENSES.md). Developed with assistance from Claude Code.
