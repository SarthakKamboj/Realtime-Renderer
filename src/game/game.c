#include "game.h"

#include "scene.h"
#include "model_loader.h"
#include "render/render_queue.h"

static sk_fly_camera_t fly_camera;

void game_init() {
    fly_camera_init(&fly_camera);
    model_loader_init();
}

void game_update(float dt) {
    fly_camera_update(&fly_camera, dt);
    model_loader_update();

    sk_render_queue_set_camera(&fly_camera.camera);
    scene_submit_render_jobs();
}

sk_fly_camera_t* game_get_camera(void) {
    return &fly_camera;
}

void game_focus_object(int object_idx) {
    sk_scene_object_t* obj = scene_get_object(object_idx);
    if (!obj) return;
    fly_camera_focus(&fly_camera, obj->transform.position, SK_FOCUS_DISTANCE);
}
