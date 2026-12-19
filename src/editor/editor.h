#ifndef SK_EDITOR
#define SK_EDITOR

/* C interface to the Dear ImGui editor (implemented in editor.cpp). */

#include <stdbool.h>
#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct sk_editor_settings_t {
    bool wireframe;
} sk_editor_settings_t;

void sk_editor_init(SDL_Window* window, SDL_GLContext gl_context);
void sk_editor_shutdown(void);

/* Forward an SDL event to ImGui. */
void sk_editor_process_event(const SDL_Event* event);

void sk_editor_begin_frame(void);
/* Build all editor windows. Call between begin_frame and render. */
void sk_editor_draw_ui(void);
/* Draw ImGui on top of the scene. */
void sk_editor_render(void);

/* True when ImGui is using the mouse / keyboard (cursor over a window, typing in a field, ...). */
bool sk_editor_wants_mouse(void);
bool sk_editor_wants_keyboard(void);

const sk_editor_settings_t* sk_editor_get_settings(void);

#ifdef __cplusplus
}
#endif

#endif // SK_EDITOR
