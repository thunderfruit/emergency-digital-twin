cmake_minimum_required(VERSION 3.20)
project(DigitalTwin LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8 /W4)
else()
  add_compile_options(-Wall -Wextra)
endif()

include(FetchContent)
find_package(OpenGL REQUIRED)

find_package(glfw3 3.3 QUIET)
if(NOT glfw3_FOUND)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "")
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "")
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "")
  FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4)
  FetchContent_MakeAvailable(glfw)
endif()

find_package(glm QUIET)
if(NOT glm_FOUND)
  FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1)
  FetchContent_MakeAvailable(glm)
endif()

FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.9b)
FetchContent_MakeAvailable(imgui)
add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d)
FetchContent_MakeAvailable(json)

FetchContent_Declare(miniaudio GIT_REPOSITORY https://github.com/mackron/miniaudio.git GIT_TAG 0.11.22
  SOURCE_SUBDIR none)  # one header: do not run its own build
FetchContent_MakeAvailable(miniaudio)

FetchContent_Declare(stb GIT_REPOSITORY https://github.com/nothings/stb.git
  GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
  SOURCE_SUBDIR none)  # single headers
FetchContent_MakeAvailable(stb)

find_package(assimp QUIET)
if(NOT assimp_FOUND)
  # Only the glTF importer: avatars are the one thing read from a file.
  set(BUILD_SHARED_LIBS OFF)
  foreach(option ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT
          ASSIMP_BUILD_TESTS ASSIMP_BUILD_ASSIMP_TOOLS ASSIMP_INSTALL ASSIMP_WARNINGS_AS_ERRORS)
    set(${option} OFF CACHE BOOL "")
  endforeach()
  set(ASSIMP_NO_EXPORT ON CACHE BOOL "")
  set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "")
  FetchContent_Declare(assimp GIT_REPOSITORY https://github.com/assimp/assimp.git GIT_TAG v5.4.3 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(assimp)
endif()

add_library(glad STATIC third_party/glad/src/gl.c)
target_include_directories(glad PUBLIC third_party/glad/include)

# Logic without OpenGL: testable without a window.
add_library(twin_logic STATIC src/ai/KeywordModel.cpp src/render/Cameras.cpp src/physics/Picking.cpp src/render/DebugGeometry.cpp src/ui/Gizmo.cpp
  src/navigation/Planners.cpp src/navigation/Route.cpp src/scene/Floor3.cpp
  src/physics/Collision.cpp src/simulation/States.cpp src/simulation/Scenarios.cpp src/simulation/Simulation.cpp
  src/metrics/Report.cpp
  src/ai/Places.cpp src/ai/Commands.cpp src/ai/CommandProcessor.cpp
  src/animation/Skeleton.cpp src/animation/AvatarMesh.cpp src/animation/Animator.cpp src/animation/AvatarFile.cpp src/scene/GltfExport.cpp
  src/ai/OllamaModel.cpp src/voice/Visemes.cpp src/voice/Wav.cpp src/voice/ExternalTools.cpp)
target_include_directories(twin_logic PUBLIC src)
target_link_libraries(twin_logic PUBLIC glm::glm)
target_link_libraries(twin_logic PRIVATE nlohmann_json::nlohmann_json assimp::assimp)

add_executable(digital_twin src/main.cpp src/core/App.cpp src/render/Shader.cpp src/render/SceneRenderer.cpp src/render/AvatarRenderer.cpp src/render/Effects.cpp src/render/LightUniforms.cpp src/ui/InspectorPanel.cpp src/render/LineRenderer.cpp src/ui/Theme.cpp src/ui/Hud.cpp src/ui/OrderPanel.cpp src/voice/Audio.cpp src/voice/VoiceSession.cpp)
target_include_directories(digital_twin SYSTEM PRIVATE ${miniaudio_SOURCE_DIR} ${stb_SOURCE_DIR})
find_package(Threads REQUIRED)
target_link_libraries(digital_twin PRIVATE twin_logic glad imgui glfw OpenGL::GL Threads::Threads ${CMAKE_DL_LIBS})
target_compile_definitions(digital_twin PRIVATE SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders" ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
  DATA_DIR="${CMAKE_SOURCE_DIR}/data/experiments" EXTERNAL_DIR="${CMAKE_SOURCE_DIR}/external")

enable_testing()
add_executable(test_commands tests/test_commands.cpp)
target_link_libraries(test_commands PRIVATE twin_logic)
add_test(NAME commands COMMAND test_commands)
add_executable(test_cameras tests/test_cameras.cpp)
target_link_libraries(test_cameras PRIVATE twin_logic)
add_test(NAME cameras COMMAND test_cameras)
add_executable(test_lights tests/test_lights.cpp)
target_link_libraries(test_lights PRIVATE twin_logic)
add_test(NAME lights COMMAND test_lights)
add_executable(test_picking tests/test_picking.cpp)
target_link_libraries(test_picking PRIVATE twin_logic)
add_test(NAME picking COMMAND test_picking)
add_executable(test_tools tests/test_tools.cpp)
target_link_libraries(test_tools PRIVATE twin_logic)
add_test(NAME tools COMMAND test_tools)
add_executable(test_navigation tests/test_navigation.cpp)
target_link_libraries(test_navigation PRIVATE twin_logic)
add_test(NAME navigation COMMAND test_navigation)
add_executable(test_simulation tests/test_simulation.cpp)
target_link_libraries(test_simulation PRIVATE twin_logic)
add_test(NAME simulation COMMAND test_simulation)

add_executable(test_scene tests/test_scene.cpp)
target_link_libraries(test_scene PRIVATE twin_logic)
target_compile_definitions(test_scene PRIVATE ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")
add_test(NAME scene COMMAND test_scene)

add_executable(test_animation tests/test_animation.cpp)
target_link_libraries(test_animation PRIVATE twin_logic)
add_test(NAME animation COMMAND test_animation)

add_executable(test_defense tests/test_defense.cpp)
target_link_libraries(test_defense PRIVATE twin_logic)
add_test(NAME defense COMMAND test_defense)
add_executable(test_gltf tests/test_gltf.cpp)
target_link_libraries(test_gltf PRIVATE twin_logic)
add_test(NAME gltf COMMAND test_gltf)
add_executable(twin_export tools/export_gltf.cpp)
target_link_libraries(twin_export PRIVATE twin_logic)
target_compile_definitions(twin_export PRIVATE ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")

add_executable(twin_experiment tools/experiment.cpp)
target_link_libraries(twin_experiment PRIVATE twin_logic)
target_compile_definitions(twin_experiment PRIVATE DATA_DIR="${CMAKE_SOURCE_DIR}/data/experiments")
add_executable(test_orders tests/test_orders.cpp)
target_link_libraries(test_orders PRIVATE twin_logic)
add_test(NAME orders COMMAND test_orders)
add_executable(test_voice tests/test_voice.cpp)
target_link_libraries(test_voice PRIVATE twin_logic)
add_test(NAME voice COMMAND test_voice)

add_executable(twin_voice_check tools/voice_check.cpp)
target_link_libraries(twin_voice_check PRIVATE twin_logic)
target_compile_definitions(twin_voice_check PRIVATE EXTERNAL_DIR="${CMAKE_SOURCE_DIR}/external"
  DATA_DIR="${CMAKE_SOURCE_DIR}/data/experiments")
