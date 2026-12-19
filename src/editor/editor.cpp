#include "editor.h"
#include "shader_editor.h"

#include <stdio.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_opengl3.h"

extern "C" {
#include "game/game.h"
#include "game/scene.h"
#include "game/model_loader.h"
}

static sk_editor_settings_t settings = {
    /* wireframe */ false,
};

static int selected_object = 0;
static bool open_settings_popup = false;
static bool show_shader_editor = false;

static SDL_Window* editor_window = nullptr;

/* ------------------------------------------------------------------ */
/* Open model dialog                                                   */
/* ------------------------------------------------------------------ */

/* SDL may call the dialog callback on another thread, so it only copies the
 * chosen path into `picked_path`; the main thread hands it to the model
 * loader on the next frame. */
static char picked_path[4096];
static SDL_AtomicInt path_picked;     /* 1 once picked_path holds a new path */
static SDL_AtomicInt dialog_open;     /* 1 while the dialog is showing */

static void SDLCALL on_model_file_picked(void* userdata, const char* const* filelist, int filter) {
    (void)userdata;
    (void)filter;

    if (!filelist) {
        printf("Open model dialog failed: %s\n", SDL_GetError());
    } else if (filelist[0]) {
        SDL_strlcpy(picked_path, filelist[0], sizeof(picked_path));
        SDL_SetAtomicInt(&path_picked, 1);
    }
    /* filelist[0] == NULL means the user cancelled. */
    SDL_SetAtomicInt(&dialog_open, 0);
}

static void open_model_dialog(void) {
    if (SDL_GetAtomicInt(&dialog_open)) return;
    SDL_SetAtomicInt(&dialog_open, 1);

    static const SDL_DialogFileFilter filters[] = {
        { "3D models", "fbx;glb;gltf;obj;dae;3ds;blend;ply;stl" },
        { "All files", "*" },
    };
    SDL_ShowOpenFileDialog(on_model_file_picked, nullptr, editor_window,
                           filters, SDL_arraysize(filters), nullptr, false);
}

static void hand_off_picked_model(void) {
    if (!SDL_GetAtomicInt(&path_picked)) return;
    char path[sizeof(picked_path)];
    SDL_strlcpy(path, picked_path, sizeof(path));
    SDL_SetAtomicInt(&path_picked, 0);
    model_loader_request(path);
}

void sk_editor_init(SDL_Window* window, SDL_GLContext gl_context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    editor_window = window;

    ImGui_ImplSDL3_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330 core");
}

void sk_editor_shutdown(void) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void sk_editor_process_event(const SDL_Event* event) {
    ImGui_ImplSDL3_ProcessEvent(event);
}

void sk_editor_begin_frame(void) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void sk_editor_render(void) {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool sk_editor_wants_mouse(void) {
    return ImGui::GetIO().WantCaptureMouse;
}

bool sk_editor_wants_keyboard(void) {
    return ImGui::GetIO().WantCaptureKeyboard;
}

const sk_editor_settings_t* sk_editor_get_settings(void) {
    return &settings;
}

/* ------------------------------------------------------------------ */
/* Windows                                                             */
/* ------------------------------------------------------------------ */

static void draw_top_bar(void) {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::MenuItem("Settings")) {
            open_settings_popup = true;
        }
        if (ImGui::MenuItem("Shader Editor", nullptr, show_shader_editor)) {
            show_shader_editor = !show_shader_editor;
        }
		if (ImGui::MenuItem("Open")) {
			open_model_dialog();
		}
        ImGui::EndMainMenuBar();
    }

    /* OpenPopup has to be called from the same ID stack as BeginPopupModal,
     * so it's deferred until we're out of the menu bar. */
    if (open_settings_popup) {
        ImGui::OpenPopup("Settings");
        open_settings_popup = false;
    }

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool popup_open = true;
    if (ImGui::BeginPopupModal("Settings", &popup_open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Checkbox("Wireframe mode", &settings.wireframe);

        ImGui::Spacing();
        if (ImGui::Button("Close", ImVec2(120.0f, 0.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

static void draw_object_inspector(void) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 10.0f, viewport->WorkPos.y + 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Object Inspector")) {
        ImGui::End();
        return;
    }

    int num_objects = scene_num_objects();
    if (num_objects == 0) {
        ImGui::TextDisabled("No objects in scene");
        ImGui::End();
        return;
    }

    if (selected_object >= num_objects) selected_object = 0;

    if (num_objects > 1) {
        sk_scene_object_t* current = scene_get_object(selected_object);
        if (ImGui::BeginCombo("Object", current->name)) {
            for (int i = 0; i < num_objects; i++) {
                ImGui::PushID(i);
                bool is_selected = (i == selected_object);
                if (ImGui::Selectable(scene_get_object(i)->name, is_selected)) {
                    selected_object = i;
                }
                if (is_selected) ImGui::SetItemDefaultFocus();
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::Separator();
    }

    sk_scene_object_t* obj = scene_get_object(selected_object);

    ImGui::InputText("Name", obj->name, SK_SCENE_OBJECT_NAME_LEN);

    if (ImGui::Button("Focus", ImVec2(-FLT_MIN, 0.0f))) {
        game_focus_object(selected_object);
    }

    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat3("Position", &obj->transform.position.x, 0.05f);
        ImGui::DragFloat3("Rotation", &obj->transform.rotation.x, 0.5f, 0.0f, 0.0f, "%.1f deg");
        ImGui::DragFloat3("Scale", &obj->transform.scale.x, 0.01f);
        if (ImGui::Button("Reset Transform")) {
            obj->transform = sk_transform_identity();
        }
    }

    ImGui::End();
}

static void draw_camera_hint(void) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f,
                                   viewport->WorkPos.y + viewport->WorkSize.y - 10.0f),
                            ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.35f);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                             ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;
    if (ImGui::Begin("##camera_hint", nullptr, flags)) {
        sk_fly_camera_t* cam = game_get_camera();
        ImGui::Text("Camera  %.2f, %.2f, %.2f   speed %.2f",
                    cam->camera.position.x, cam->camera.position.y, cam->camera.position.z, cam->move_speed);
        ImGui::TextDisabled("LMB drag: orbit  |  RMB: look + WASD/QE (Shift fast, wheel = speed)  |  MMB: pan  |  Wheel: dolly  |  Pinch: zoom");
    }
    ImGui::End();
}

void sk_editor_draw_ui(void) {
    hand_off_picked_model();
    draw_top_bar();
    draw_object_inspector();
    if (show_shader_editor) sk_shader_editor_draw(&show_shader_editor);
    draw_camera_hint();
}
