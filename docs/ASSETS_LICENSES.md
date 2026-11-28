# Recursos 3D: procedencia y licencias

El escenario principal no puede ser un edificio genérico descargado.

| Archivo | Origen (propio o URL) | Autor | Licencia | Autorización | Fecha |
|---|---|---|---|---|---|
| `assets/textures/` brick, door, gate, window, cream, step, riser, sign_* (12) | recortes de nuestras fotos del 2026-11-27 (`tools/make_textures.py`) | equipo | propias; los letreros son de la UNT | permiso del pabellón **[pendiente]** | 2026-11-27 |
| `assets/textures/` floor, rough, board, glass y los mapas `_n` | generadas por código (los `_n` a partir de las texturas) | equipo | propias | no aplica | 2026-11-27 |
| `assets/environment/pool_floor3.gltf` | exportado de nuestro modelo (`twin_export`) | equipo | propia | no aplica | 2026-11-27 |
| `assets/avatars/placeholder1..4.gltf` | generados por código | equipo | propia | no aplica | 2026-11-27 |
| `assets/fonts/MarcellusSC-Regular.ttf` | https://github.com/google/fonts (ofl/marcellussc) | Astigmatic | SIL OFL 1.1 (`OFL-MarcellusSC.txt`) | no aplica | 2026-11-27 |
| `assets/fonts/Montserrat-Medium.ttf` | https://github.com/JulietaUla/Montserrat | The Montserrat Project Authors | SIL OFL 1.1 (`OFL-Montserrat.txt`) | no aplica | 2026-11-27 |

## Código de terceros

| Componente | Licencia |
|---|---|
| GLFW | zlib |
| GLAD (código generado) | ver cabecera de `third_party/glad/include/glad/gl.h`; incluye `khrplatform.h` de Khronos |
| GLM | MIT |
| stb_image | dominio público o MIT |
| Assimp | BSD-3-Clause |
| Dear ImGui | MIT |
| miniaudio | dominio público o MIT-0 |
| nlohmann/json | MIT |
| whisper.cpp y modelo Whisper small | MIT |
| piper-tts | GPL-3.0 (se usa como programa aparte) |
| voz es_MX claude (rhasspy/piper-voices) | datos de entrenamiento Apache-2.0 según su MODEL_CARD (revisado el 2026-11-27) |
| qwen2.5:1.5b | Apache-2.0 |
