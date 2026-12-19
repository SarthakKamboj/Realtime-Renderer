#include "render_state.h"

#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL_opengl.h>

static int viewport_width = 800;
static int viewport_height = 600;

void sk_render_set_viewport(int width, int height) {
    viewport_width = width;
    viewport_height = height;
    glViewport(0, 0, width, height);
}

void sk_render_get_viewport(int* width, int* height) {
    *width = viewport_width;
    *height = viewport_height;
}

void sk_render_enable_depth_test(void) {
    glEnable(GL_DEPTH_TEST);
}

void sk_render_clear(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void sk_render_set_clear_color(float r, float g, float b) {
    glClearColor(r, g, b, 1.0f);
}

void sk_render_set_wireframe_mode(int enabled) {
    if (enabled == 1) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    else glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}
