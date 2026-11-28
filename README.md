# Emergency Digital Twin

[Español](README.es.md)

An interactive 3D model of a university classroom floor that simulates emergencies, compares evacuation routes and answers voice orders through avatars. C++17, OpenGL 3.3 Core and hand-written GLSL.

![Fire scenario with 40 agents](docs/img/fire.jpg)

**Status:** in progress (Computer Graphics final project). Dimensions are estimated, not measured, and the avatars are placeholders. **It is not a safety certification.** The interface is in Spanish.

## Why it is interesting

- A* and Dijkstra routes, with blockable passages and risk-aware routing.
- Agents with skeletal animation and skinning; alarm, fire, earthquake and congestion scenarios, logged to CSV.
- Shadows, normal mapping, SSAO, fire and smoke.
- Fully local voice orders (Whisper, Ollama, Piper) with lip movement.

## Build and run

Requires CMake 3.20+, a C++17 compiler, git and internet access on the first build. Tested only on Fedora 45.

```bash
sudo dnf install cmake gcc-c++ ninja-build git glfw-devel mesa-libGL-devel   # Fedora
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/digital_twin
```

Controls, experiments and voice setup are described in the [Spanish README](README.es.md).

## License

Code under [MIT](LICENSE). Textures taken from photos of university signs and the fonts in `assets/fonts` are not covered; see [docs/ASSETS_LICENSES.md](docs/ASSETS_LICENSES.md). Developed with assistance from Claude Code.
