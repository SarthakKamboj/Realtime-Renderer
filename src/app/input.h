#ifndef SK_INPUT
#define SK_INPUT

#include <SDL3/SDL.h>

typedef struct sk_button_state_t {
    int down_this_frame;
    int down;
    int up;
} sk_button_state_t;

typedef struct sk_keyboard_t {
    sk_button_state_t space;
} sk_keyboard_t;

typedef struct sk_mouse_t {
    sk_button_state_t left;
    sk_button_state_t right;
    sk_button_state_t middle;
    /* Accumulated over the frame. */
    float delta_x;
    float delta_y;
    float scroll_y;
    /* Trackpad pinch, multiplied together over the frame: > 1 = fingers spreading (zoom in), < 1 = pinching (zoom out), 1 = none. */
    float pinch_scale;
} sk_mouse_t;

extern sk_keyboard_t sk_keyboard;
extern sk_mouse_t sk_mouse;

/* Clears the per-frame state (pressed-this-frame flags, mouse deltas). Call before polling events. */
void sk_input_begin_frame(void);
/* Records a keyboard / mouse / trackpad event. Other event types are ignored. */
void sk_input_handle_event(const SDL_Event* event);

#endif // SK_INPUT
