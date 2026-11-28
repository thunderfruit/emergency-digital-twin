# Arquitectura

## Módulos

| Módulo | Responsabilidad | Hoy |
|---|---|---|
| core | ventana, bucle de paso fijo | App |
| render | shaders, cámaras, luces, depuración visual | Shader, 5 cámaras, LightUniforms, SceneRenderer, AvatarRenderer, Effects (sombras, SSAO, partículas), LineRenderer, DebugGeometry, Pipeline |
| scene | mallas, materiales, edificio, exportación | SceneNode (jerarquía), Light, SceneObject, CubeMesh, Material, Floor3 (medidas estimadas), GltfExport |
| physics | colisiones, rejilla, rayo-triángulo | Picking, Collision (rejilla espacial) |
| animation | esqueleto, clips, skinning, visemas | Skeleton (24 articulaciones), AvatarMesh, Animator, AvatarFile (Assimp); sin OpenGL |
| voice | audio, STT, TTS | Audio, VoiceSession, WhisperStt, PiperTts, TurnDetector, Visemes, Wav |
| ui | paneles, inspector, controles locales | Theme (fuentes y estilo), Hud (modos, plano, tablero), InspectorPanel, OrderPanel, Gizmo (sin OpenGL) |
| navigation | grafo y planificadores | NavGraph, IPathPlanner, Dijkstra, A*, Route |
| simulation | mundo, agentes, estados, escenarios | World, Simulation, States, Scenarios |
| ai | intención, validación, comandos | KeywordModel, OllamaModel, CommandRegistry, Commands, Places, CommandProcessor |
| metrics | registro CSV | Report (CSV) |

## Clases

```mermaid
classDiagram
    App --> World
    App --> CommandProcessor
    CommandProcessor --> CommandRegistry
    CommandProcessor --> ILanguageModel
    CommandRegistry o-- ICommand
    ICommand <|-- Command
    ILanguageModel <|-- KeywordModel
    ISpeechToText <|-- FakeStt
    ITextToSpeech <|-- FakeTts
    World o-- Agent
    World o-- NavGraph
    Agent o-- IAgentState
    class Camera { <<interface>> }
    class IScenario { <<interface>> }
    class IPathPlanner { <<interface>> }
```

## Reglas

- `physics`, `navigation`, `simulation` y `ai` no incluyen OpenGL.
- `render` lee el mundo y no lo modifica.
- La simulación avanza a paso fijo (1/60 s), separada del render.
- Los hilos de voz solo dejan resultados en una cola que lee el hilo principal.
- La respuesta hablada se arma con `CommandResult::message`, o sea con datos del motor.

## Cómo agregar algo

| Quiero | Hago |
|---|---|
| una orden nueva | función en `ai/Commands.cpp`, una línea en `registerCommands` y sus frases en `KeywordModel.cpp` |
| un lugar con nombre | una fila en `ai/Places.cpp` |
| un escenario | heredar `IScenario` y añadirlo en `makeScenario` |
| un planificador | heredar `IPathPlanner` |
| un estado de agente | heredar `IAgentState`; `update` devuelve el estado siguiente |
| una cámara | heredar `Camera` |
| otro STT, TTS o modelo | heredar la interfaz y cambiar solo dónde se construye |

Todo `.cpp` nuevo se añade a `CMakeLists.txt` (a `twin_logic` si no usa OpenGL).

## Intenciones

`move`, `stop`, `follow`, `inspect`, `locate`, `evacuate`, `block_route`, `toggle_lights`, `status`, `compare_routes`, `start_scenario`, `explain`. Las doce tienen comando ([COMMANDS.md](COMMANDS.md)). Una orden compuesta produce varias en orden. Lo no reconocido o negado sale como `unknown` y se rechaza.

Límite de `KeywordModel`: busca frases fijas; no entiende contexto ni sinónimos fuera de la lista.

## Dependencias

| Dependencia | Para qué | Estado |
|---|---|---|
| GLFW | ventana y entrada | en uso |
| GLAD | cargar OpenGL 3.3 Core | en uso (generado en `third_party`) |
| GLM | vectores y matrices | en uso |
| Assimp 5.4.3 o la del sistema | cargar avatares glTF con huesos | en uso (solo el importador glTF) |
| stb_image | texturas PNG | en uso |
| Dear ImGui 1.91.9b | paneles e inspector (solo la interfaz; la matemática es propia) | en uso |
| miniaudio 0.11.22 | micrófono y reproducción | en uso |
| whisper.cpp 1.8.3 | STT local | externo, en `external/` |
| piper-tts, voz es_MX claude | TTS local en español | externo, en `external/` |
| Ollama, qwen2.5:1.5b | modelo de lenguaje local | externo |
| nlohmann/json 3.11.3 | JSON de Whisper y Ollama | en uso |
