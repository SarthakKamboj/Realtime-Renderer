#ifndef SK_RENDER_STATE
#define SK_RENDER_STATE

/* Global GPU / framebuffer state that isn't tied to a particular shader. */

void sk_render_set_viewport(int width, int height);
void sk_render_get_viewport(int* width, int* height);
void sk_render_enable_depth_test(void);
void sk_render_clear(void);
void sk_render_set_clear_color(float r, float g, float b);
void sk_render_set_wireframe_mode(int enabled);

#endif // SK_RENDER_STATE
