cmake_minimum_required(VERSION 3.16)
project(sk_realtime_renderer LANGUAGES C CXX)

# set the output directory for built objects.
# This makes sure that the dynamic library goes into the build directory automatically.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

# This assumes the SDL source is available in vendored/SDL
add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)   # see note below about SDL
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

add_subdirectory(vendored/assimp EXCLUDE_FROM_ALL)

include_directories(src)

# Dear ImGui (cloned into vendored/imgui), built with the SDL3 + OpenGL3 backends.
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/vendored/imgui)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR})
target_compile_features(imgui PUBLIC cxx_std_11)
target_link_libraries(imgui PUBLIC SDL3::SDL3)

add_executable(sk_realtime_renderer
    src/main.c
    src/app/app.c
    src/app/input.c
    src/render/shader.c
    src/render/render_state.c
    src/render/render_queue.c
    src/render/renderable_mesh.c
    src/render/renderable_model.c
    src/render/renderable_texture.c
    src/game/game.c
    src/game/model_loader.c
    src/game/scene.c
    src/game/fly_camera.c
    src/editor/editor.cpp
    src/editor/shader_editor.cpp
    src/fileio/model.c
    src/fileio/assimp_importer.c
    src/math/sk_math.c
    src/math/sk_transform.c
)

target_include_directories(sk_realtime_renderer PRIVATE
    vendored/cglm/include
    vendored/assimp/contrib/stb   # stb_image.h (reuses the copy that ships with Assimp)
)

find_package(OpenGL REQUIRED)

# Link to the actual SDL3 library and the system OpenGL library.
target_link_libraries(sk_realtime_renderer PRIVATE
    SDL3::SDL3
    OpenGL::GL
    assimp::assimp
    imgui
)
