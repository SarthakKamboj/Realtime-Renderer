#ifndef SK_FLY_CAMERA
#define SK_FLY_CAMERA

#include "math/sk_transform.h"

/*
 * Free-fly editor camera.
 *   Right mouse (hold)  : look around, and enables WASD / Q E (down / up), Shift = faster
 *   Right mouse + wheel : change fly speed
 *   Middle mouse (drag) : pan
 *   Mouse wheel         : dolly forward / back
 *   Trackpad pinch      : zoom toward / away from the look-at point (spread = in, pinch = out)
 *   Left mouse (drag)   : orbit around the look-at point (one-finger press + drag on a trackpad)
 *
 * The look-at point (orbit pivot) is always `orbit_distance` units in front of the
 * camera. Focusing an object sets it to that object.
 */
typedef struct sk_fly_camera_t {
    sk_camera_t camera;
    float yaw;      /* degrees, -90 looks down -Z */
    float pitch;    /* degrees */
    float move_speed;
    float look_sensitivity;

    float orbit_distance;

    int looking;
    int panning;
    int orbiting;

    int focusing;
    sk_vec3 focus_destination;
} sk_fly_camera_t;

void fly_camera_init(sk_fly_camera_t* cam);
void fly_camera_update(sk_fly_camera_t* cam, float dt);
sk_vec3 fly_camera_forward(const sk_fly_camera_t* cam);
/* The point the camera orbits around. */
sk_vec3 fly_camera_pivot(const sk_fly_camera_t* cam);

/* Smoothly moves the camera so it looks at `point` from `distance` units away,
 * keeping the current viewing direction. */
void fly_camera_focus(sk_fly_camera_t* cam, sk_vec3 point, float distance);

#endif // SK_FLY_CAMERA
