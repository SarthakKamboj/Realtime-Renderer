#include "input.h"

sk_keyboard_t sk_keyboard;
sk_mouse_t sk_mouse;

static void reset_button(sk_button_state_t* button) {
    button->down_this_frame = 0;
    button->up = 0;
}

static void press_button(sk_button_state_t* button) {
    if (button->down == 0) {
        button->down_this_frame = 1;
    }
    button->down = 1;
}

static void release_button(sk_button_state_t* button) {
    button->down = 0;
    button->up = 1;
}

void sk_input_begin_frame(void) {
    reset_button(&sk_keyboard.space);

    reset_button(&sk_mouse.left);
    reset_button(&sk_mouse.right);
    reset_button(&sk_mouse.middle);
    sk_mouse.delta_x = 0.0f;
    sk_mouse.delta_y = 0.0f;
    sk_mouse.scroll_y = 0.0f;
    sk_mouse.pinch_scale = 1.0f;
}

static void handle_key_event(const SDL_Event* event) {
    if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_SPACE) {
        press_button(&sk_keyboard.space);
    } else if (event->type == SDL_EVENT_KEY_UP && event->key.key == SDLK_SPACE) {
        release_button(&sk_keyboard.space);
    }
}

static sk_button_state_t* mouse_button(Uint8 sdl_button) {
    switch (sdl_button) {
        case SDL_BUTTON_LEFT:   return &sk_mouse.left;
        case SDL_BUTTON_RIGHT:  return &sk_mouse.right;
        case SDL_BUTTON_MIDDLE: return &sk_mouse.middle;
        default:                return NULL;
    }
}

static void handle_mouse_event(const SDL_Event* event) {
    if (event->type == SDL_EVENT_MOUSE_MOTION) {
        sk_mouse.delta_x += event->motion.xrel;
        sk_mouse.delta_y += event->motion.yrel;
    } else if (event->type == SDL_EVENT_MOUSE_WHEEL) {
        sk_mouse.scroll_y += event->wheel.y;
    } else if (event->type == SDL_EVENT_PINCH_UPDATE) {
        if (event->pinch.scale > 0.0f) sk_mouse.pinch_scale *= event->pinch.scale;
    } else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        sk_button_state_t* button = mouse_button(event->button.button);
        if (button) press_button(button);
    } else if (event->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        sk_button_state_t* button = mouse_button(event->button.button);
        if (button) release_button(button);
    }
}

void sk_input_handle_event(const SDL_Event* event) {
    switch (event->type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            handle_key_event(event);
            break;
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_WHEEL:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        case SDL_EVENT_PINCH_UPDATE:
            handle_mouse_event(event);
            break;
        default:
            break;
    }
}
