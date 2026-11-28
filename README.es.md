# Gemelo digital para emergencias

[English](README.md)

![Escenario de incendio con 40 agentes](docs/img/fire.jpg)

Proyecto final de Computación Gráfica (UNT, 2026-II). Gemelo digital interactivo de un pabellón de la facultad: simula emergencias, evalúa rutas de evacuación y responde por voz a través de avatares. C++17, OpenGL 3.3 Core y GLSL propio. No es una certificación de seguridad.

Documentación: [arquitectura](docs/ARCHITECTURE.md), [simulación](docs/SIMULATION.md), [órdenes](docs/COMMANDS.md), [voz](docs/VOICE.md), [avatares](docs/AVATARS.md), [pruebas](docs/TESTING.md), [privacidad](docs/PRIVACY.md) y [licencias de recursos](docs/ASSETS_LICENSES.md).

## Capturas

**Inspector: picking y las etapas del pipeline de un punto**

![Inspector: picking y las etapas del pipeline de un punto](docs/img/inspector.jpg)

**Cámara cenital durante un incendio**

![Cámara cenital durante un incendio](docs/img/top-view.jpg)

## Estado

Abre el tercer piso del pool de aulas (bloque principal, tres escaleras) con **medidas estimadas** (no medidas): texturas sacadas de fotos propias o generadas, cinco cámaras, luces Blinn-Phong, colisión de la cámara libre, inspector y picking, gizmos, rutas con A* y Dijkstra, agentes animados con esqueleto y skinning, tres emergencias, registro en CSV, órdenes escritas y por voz local (Whisper, Ollama, Piper) con movimiento de labios. Los cuatro avatares son **provisionales**, hechos por código, hasta capturar personas reales. Faltan: medidas reales, fotos de interiores, avatares reales y pruebas con micrófono y 3 hablantes.

## Compilar y ejecutar

Requisitos: CMake 3.20 o superior, compilador C++17, git e internet en la primera compilación (descarga Dear ImGui, stb, nlohmann/json y miniaudio; GLFW, GLM y Assimp solo si no están instalados, y Assimp tarda unos minutos en compilar).

| Sistema | Instalar |
|---|---|
| Fedora | `sudo dnf install cmake gcc-c++ ninja-build git glfw-devel mesa-libGL-devel` |
| CachyOS | `sudo pacman -S --needed base-devel cmake ninja git glfw glm mesa` |
| Windows 10 | Visual Studio 2022 Community con "Desarrollo para el escritorio con C++" (incluye CMake) y Git |

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Debug --output-on-failure
./build/digital_twin                 # Windows: build\Debug\digital_twin.exe
./build/digital_twin --frames 60     # prueba rápida: abre, dibuja y sale
```

Probado solo en Fedora 45. Los pasos de CachyOS y Windows están **[pendiente]** de probar. En Linux la ruta de `shaders/` queda fijada al compilar: si mueves la carpeta, vuelve a compilar desde cero.

## Controles

La ventana tiene tres modos (arriba a la izquierda): **Simulación** (plano en vivo, emergencias, ruta y órdenes), **Inspector** (pipeline, matrices, cámara, gizmos; G, R y V entran en él) y **Presentar**. El diseño sale de la maqueta `mockup/index.html`.

Con **Enter** se escribe una orden al avatar (el agente blanco); ver [docs/COMMANDS.md](docs/COMMANDS.md). Mientras se escribe, las teclas no actúan como atajos.

| Tecla | Acción |
|---|---|
| 1 a 5 | cámara libre, orbital, seguimiento, cenital, inspección |
| P | perspectiva u ortográfica |
| W A S D, Q E | mover (libre; en cenital W A S D desplaza); ninguna cámara baja del piso |
| clic derecho y arrastrar | mirar o girar |
| rueda | zoom (orbital, seguimiento, cenital, inspección) |
| clic izquierdo | inspeccionar el objeto, triángulo y punto bajo el cursor |
| G, R, V | gizmo para mover, rotar o escalar el objeto elegido; arrastrar un eje con clic izquierdo (rojo X, verde Y, azul Z) |
| N, T | ver normales o tangentes |
| F | fijar el frustum de la cámara actual (cambiar de cámara para verlo; baja `far` antes para verlo entero) |
| clic y luego M | la ruta sale desde el punto elegido |
| clic y luego X | bloquear o liberar el paso más cercano al punto |
| I | alternar A* y Dijkstra |
| 6, 7, 8, 9 | alarma, incendio (donde fue el último clic), sismo, congestión |
| 0, espacio, O | reiniciar, pausar, guardar CSV en `data/experiments/` |
| B | tomar o soltar el control manual del avatar (blanco): flechas arriba y abajo caminan, izquierda y derecha giran, retroceso reacciona; Mayús corre |
| 6 a 9 con otra en curso | la nueva emergencia se suma; 0 reinicia |
| H | modo presentación (solo la escena, el letrero y la respuesta) y volver |
| clic en el plano | foco del incendio; clic derecho: bloquear o liberar el paso |
| J, L, K | encender o apagar sol, luces del techo, luces de emergencia |
| Esc | salir |

La cámara activa se muestra en el título de la ventana. Con el frustum fijado, cada caja se marca en verde (dentro), amarillo (cruza) o rojo (fuera) y el panel muestra los seis planos. La camisa de cada agente es del color de su estado: azul explora, naranja advierte, verde evacúa, morado auxilia, rojo espera; los más bajos tienen movilidad reducida. Mover paredes con el gizmo no cambia las colisiones ni las rutas. El panel Inspector muestra el punto en cada etapa del pipeline y las matrices M, V y P; permite cambiar fov, near, far y la proyección. En el triángulo elegido: borde amarillo, punto de intersección rojo, vértice más cercano verde.

## Experimentos sin ventana

```bash
./build/twin_experiment incendio 40 1     # escenario, agentes, semilla
```

Escenarios: `alarma`, `incendio`, `sismo`, `congestion`. Escribe dos CSV en `data/experiments/`. Detalles en [docs/SIMULATION.md](docs/SIMULATION.md).

Los agentes se eligen con clic por su caja envolvente, no por la malla del cuerpo.

## glTF y avatares propios

```bash
./build/twin_export          # escribe assets/environment y assets/avatars/placeholder1..4.gltf
```

Un archivo `assets/avatars/avatar1.glb` (o `.gltf`), hasta `avatar4`, reemplaza al avatar provisional; requisitos en [docs/AVATARS.md](docs/AVATARS.md).

## Rendimiento y experimentos

```bash
python3 tools/run_experiments.py build                    # data/experiments/summary.csv y planners.csv
./build/digital_twin --benchmark --frames 600 --agents 100
```

Compilar con `-DCMAKE_BUILD_TYPE=Release` para medir. Pruebas de voz con personas: `python3 tools/voice_report.py archivo.csv` ([docs/TESTING.md](docs/TESTING.md)).

Efectos (sombras, normales, SSAO, fuego y humo, techos): casillas en el Inspector; `--no-effects` los apaga. Explicados en [docs/MATH_EFFECTS.md](docs/MATH_EFFECTS.md).

La casilla «ruta según riesgo» del panel de simulación activa la contribución original. Cálculos de ejemplo: [docs/MATH_DEFENSE.md](docs/MATH_DEFENSE.md).

## Voz

```bash
./tools/setup_voice.sh        # una vez: compila whisper.cpp, instala Piper y descarga los modelos (~1.5 GB)
OLLAMA_VULKAN=0 ollama serve  # en otra terminal, antes de abrir la aplicación (el script ya lo deja corriendo)
```

Requiere Ollama instalado y, para Piper, Python 3.14 o anterior. En la aplicación: **C** habla (otra vez C cancela o interrumpe), **Z** repite, **Y** alterna Ollama y frases fijas, **U** activa o quita el movimiento de labios. Sin estas herramientas todo lo demás funciona. Detalles en [docs/VOICE.md](docs/VOICE.md).

## Carpetas

```
src/          core, render, scene, animation, physics, navigation,
              simulation, ui, voice, ai, metrics
shaders/      GLSL
assets/       environment, avatars, textures, audio (solo lo publicable)
data/         experiments (CSV); captures y transcripts no se suben
tests/        pruebas sin ventana
third_party/  GLAD generado (OpenGL 3.3 Core)
docs/         documentación y entregables
```

## Licencia

Código bajo MIT (`LICENSE`). Las texturas tomadas de fotos de letreros de la UNT y las fuentes de `assets/fonts` no entran en esa licencia; ver [docs/ASSETS_LICENSES.md](docs/ASSETS_LICENSES.md).

Desarrollado con asistencia de Claude Code.
