#include "app.h"

#include <stdio.h>
#include <math.h>
#include <time.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL_opengl.h>

#include "app/input.h"
#include "editor/editor.h"
#include "game/game.h"
#include "render/shader.h"
#include "render/render_queue.h"
#include "render/render_state.h"
#include "render/renderable_mesh.h"

int sk_app_run(sk_app_t* app) {
    sk_app_init(app);
    sk_app_run_loop(app);
    sk_app_shutdown(app);
    return 0;
}

void sk_app_init(sk_app_t* app) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Could not initialize SDL3 video", NULL);
        return;
	}

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    app->window = SDL_CreateWindow(
        "SK Realtime Renderer", 
        800, 600, 
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    app->gl_context = SDL_GL_CreateContext(app->window);
    if (!app->gl_context) {
        printf("OpenGL Context creation failed: %s", SDL_GetError());
        SDL_DestroyWindow(app->window);
        SDL_Quit();
    }

    int width, height;
    SDL_GetWindowSizeInPixels(app->window, &width, &height);
    sk_render_set_viewport(width, height);
    sk_render_enable_depth_test();

    sk_editor_init(app->window, app->gl_context);
}

void sk_app_shutdown(sk_app_t* app) {
    sk_editor_shutdown();
    SDL_GL_DestroyContext(app->gl_context);
    SDL_DestroyWindow(app->window);
    SDL_Quit();
}

void sk_app_run_loop(sk_app_t* app) {
    app->running = true;

    float r = 0;
    float g = 0;
    float b = 0;

    struct timespec prev = {
        .tv_sec = 0,
        .tv_nsec = 0
    }; 

    game_init();

    while (app->running) {
        struct timespec cur;
        clock_gettime(CLOCK_MONOTONIC, &cur);

        if (prev.tv_sec != 0 || prev.tv_nsec != 0) {
            app->delta_time = (cur.tv_sec - prev.tv_sec) + ((cur.tv_nsec - prev.tv_nsec) / ((float)1e9));
        }

        sk_app_poll_events(app);

        sk_editor_begin_frame();

        sk_render_queue_begin_frame();

        sk_render_set_clear_color(fmod(r, 1.0f), fmod(g, 1.0f), fmod(b, 1.0f));
        sk_render_clear();
        
        game_update(app->delta_time);

        sk_editor_draw_ui();

        sk_render_set_wireframe_mode(sk_editor_get_settings()->wireframe ? 1 : 0);
        sk_render_queue_flush();

        sk_editor_render();

        SDL_GL_SwapWindow(app->window);

        prev = cur;
    }
}

void sk_app_poll_events(sk_app_t* app) {

    sk_input_begin_frame();

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        sk_editor_process_event(&event);

        if (event.type == SDL_EVENT_QUIT) {
            app->running = false;
        } else if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
            sk_render_set_viewport(event.window.data1, event.window.data2);
        } else if (event.type == SDL_EVENT_KEY_DOWN && sk_editor_wants_keyboard()) {
            /* Don't trigger game hotkeys while typing into an ImGui field.
             * (Key-ups still go through so keys can't get stuck down.) */
        } else {
            sk_input_handle_event(&event);
        }
    }
}
