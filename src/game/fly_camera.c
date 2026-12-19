#include "fly_camera.h"

#include <math.h>

#include <SDL3/SDL.h>

#include "app/app.h"
#include "app/input.h"
#include "editor/editor.h"
#include "math/sk_math.h"

extern sk_app_t app;

static const sk_vec3 world_up = { 0.0f, 1.0f, 0.0f };

sk_vec3 fly_camera_forward(const sk_fly_camera_t* cam) {
    float yaw = sk_radians(cam->yaw);
    float pitch = sk_radians(cam->pitch);
    return sk_vec3_normalize(sk_vec3_make(
        cosf(pitch) * cosf(yaw),
        sinf(pitch),
        cosf(pitch) * sinf(yaw)
    ));
}

static void sync_target(sk_fly_camera_t* cam) {
    cam->camera.target = sk_vec3_add(cam->camera.position, fly_camera_forward(cam));
}

void fly_camera_init(sk_fly_camera_t* cam) {
    cam->camera = sk_camera_default();
    cam->yaw = -90.0f;
    cam->pitch = 0.0f;
    cam->move_speed = 3.0f;
    cam->look_sensitivity = 0.15f;
    cam->orbit_distance = sk_vec3_length(cam->camera.position); /* default camera looks at the origin */
    cam->looking = 0;
    cam->panning = 0;
    cam->orbiting = 0;
    cam->focusing = 0;
    cam->focus_destination = cam->camera.position;
    sync_target(cam);
}

sk_vec3 fly_camera_pivot(const sk_fly_camera_t* cam) {
    /* While a focus move is in flight, the pivot is where the camera is heading to look at. */
    sk_vec3 eye = cam->focusing ? cam->focus_destination : cam->camera.position;
    return sk_vec3_add(eye, sk_vec3_scale(fly_camera_forward(cam), cam->orbit_distance));
}

void fly_camera_focus(sk_fly_camera_t* cam, sk_vec3 point, float distance) {
    sk_vec3 forward = fly_camera_forward(cam);
    cam->focus_destination = sk_vec3_sub(point, sk_vec3_scale(forward, distance));
    cam->orbit_distance = distance;
    cam->focusing = 1;
}

static void set_relative_mouse(sk_fly_camera_t* cam) {
    bool relative = cam->looking || cam->orbiting;
    if (SDL_GetWindowRelativeMouseMode(app.window) != relative) {
        SDL_SetWindowRelativeMouseMode(app.window, relative);
    }
}

static void orbit(sk_fly_camera_t* cam) {
    sk_vec3 pivot = fly_camera_pivot(cam);

    cam->yaw += sk_mouse.delta_x * cam->look_sensitivity;
    cam->pitch -= sk_mouse.delta_y * cam->look_sensitivity;
    cam->pitch = sk_clamp(cam->pitch, -89.0f, 89.0f);
    cam->yaw = fmodf(cam->yaw, 360.0f);

    sk_vec3 eye = sk_vec3_sub(pivot, sk_vec3_scale(fly_camera_forward(cam), cam->orbit_distance));
    if (cam->focusing) {
        /* Keep gliding toward the object, just from the new angle. */
        cam->focus_destination = eye;
    } else {
        cam->camera.position = eye;
    }
}

/* Pinch zoom: scale the distance to the pivot, so zooming slows down as you get close. */
static void pinch_zoom(sk_fly_camera_t* cam, float pinch_scale) {
    sk_vec3 pivot = fly_camera_pivot(cam);
    cam->orbit_distance = sk_clamp(cam->orbit_distance / pinch_scale, 0.1f, 10000.0f);

    sk_vec3 eye = sk_vec3_sub(pivot, sk_vec3_scale(fly_camera_forward(cam), cam->orbit_distance));
    if (cam->focusing) {
        /* Keep gliding toward the object, just ending up closer / further. */
        cam->focus_destination = eye;
    } else {
        cam->camera.position = eye;
    }
}

void fly_camera_update(sk_fly_camera_t* cam, float dt) {
    int ui_has_mouse = sk_editor_wants_mouse();

    /* Only start a look / pan / orbit drag if the click didn't land on an ImGui window. */
    int dragging = cam->looking || cam->panning || cam->orbiting;
    if (sk_mouse.right.down_this_frame && !ui_has_mouse && !dragging) {
        cam->looking = 1;
    } else if (sk_mouse.middle.down_this_frame && !ui_has_mouse && !dragging) {
        cam->panning = 1;
    } else if (sk_mouse.left.down_this_frame && !ui_has_mouse && !dragging) {
        cam->orbiting = 1;
    }
    if (cam->looking && !sk_mouse.right.down) cam->looking = 0;
    if (cam->panning && !sk_mouse.middle.down) cam->panning = 0;
    if (cam->orbiting && !sk_mouse.left.down) cam->orbiting = 0;
    set_relative_mouse(cam);

    if (cam->orbiting) {
        orbit(cam);
    }
    if (sk_mouse.pinch_scale != 1.0f && !ui_has_mouse && !cam->looking) {
        pinch_zoom(cam, sk_mouse.pinch_scale);
    }

    sk_vec3 forward = fly_camera_forward(cam);
    sk_vec3 right = sk_vec3_normalize(sk_vec3_cross(forward, world_up));
    sk_vec3 up = sk_vec3_cross(right, forward);

    sk_vec3 move = sk_vec3_make(0.0f, 0.0f, 0.0f);
    int user_moved = 0;

    if (cam->looking) {
        cam->yaw += sk_mouse.delta_x * cam->look_sensitivity;
        cam->pitch -= sk_mouse.delta_y * cam->look_sensitivity;
        cam->pitch = sk_clamp(cam->pitch, -89.0f, 89.0f);
        cam->yaw = fmodf(cam->yaw, 360.0f);

        forward = fly_camera_forward(cam);
        right = sk_vec3_normalize(sk_vec3_cross(forward, world_up));
        up = sk_vec3_cross(right, forward);

        const bool* keys = SDL_GetKeyboardState(NULL);
        if (keys[SDL_SCANCODE_W]) move = sk_vec3_add(move, forward);
        if (keys[SDL_SCANCODE_S]) move = sk_vec3_sub(move, forward);
        if (keys[SDL_SCANCODE_D]) move = sk_vec3_add(move, right);
        if (keys[SDL_SCANCODE_A]) move = sk_vec3_sub(move, right);
        if (keys[SDL_SCANCODE_E]) move = sk_vec3_add(move, world_up);
        if (keys[SDL_SCANCODE_Q]) move = sk_vec3_sub(move, world_up);

        if (sk_vec3_length_sq(move) > 0.0f) {
            float speed = cam->move_speed;
            if (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) speed *= 4.0f;
            move = sk_vec3_scale(sk_vec3_normalize(move), speed * dt);
            user_moved = 1;
        }

        /* Scrolling while flying adjusts speed instead of dollying. */
        if (sk_mouse.scroll_y != 0.0f) {
            cam->move_speed *= powf(1.2f, sk_mouse.scroll_y);
            cam->move_speed = sk_clamp(cam->move_speed, 0.05f, 500.0f);
        }
    } else if (!ui_has_mouse && sk_mouse.scroll_y != 0.0f) {
        float dolly = sk_mouse.scroll_y * cam->move_speed * 0.1f;
        move = sk_vec3_add(move, sk_vec3_scale(forward, dolly));
        /* Moving toward the pivot brings it closer; don't dolly through it. */
        cam->orbit_distance = sk_max(cam->orbit_distance - dolly, 0.1f);
        user_moved = 1;
    }

    if (cam->panning && (sk_mouse.delta_x != 0.0f || sk_mouse.delta_y != 0.0f)) {
        float pan_scale = cam->move_speed * 0.004f;
        move = sk_vec3_sub(move, sk_vec3_scale(right, sk_mouse.delta_x * pan_scale));
        move = sk_vec3_add(move, sk_vec3_scale(up, sk_mouse.delta_y * pan_scale));
        user_moved = 1;
    }

    if (user_moved) {
        cam->focusing = 0;
        cam->camera.position = sk_vec3_add(cam->camera.position, move);
    } else if (cam->focusing) {
        float t = 1.0f - expf(-12.0f * dt);
        cam->camera.position = sk_vec3_lerp(cam->camera.position, cam->focus_destination, t);
        if (sk_vec3_distance(cam->camera.position, cam->focus_destination) < 0.001f) {
            cam->camera.position = cam->focus_destination;
            cam->focusing = 0;
        }
    }

    sync_target(cam);
}
