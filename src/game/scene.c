#include "scene.h"

#include <string.h>

#include "render/render_queue.h"

static sk_scene_object_t scene_objects[SK_MAX_SCENE_OBJECTS];
static int num_scene_objects = 0;

int scene_add_object(const char* name, sk_model_id_t model_id, sk_shader_id_t shader, sk_transform_t transform) {
    if (num_scene_objects == SK_MAX_SCENE_OBJECTS) return -1;

    sk_scene_object_t* obj = &scene_objects[num_scene_objects];
    strncpy(obj->name, name ? name : "object", SK_SCENE_OBJECT_NAME_LEN - 1);
    obj->name[SK_SCENE_OBJECT_NAME_LEN - 1] = '\0';
    obj->model_id = model_id;
    obj->shader = shader;
    obj->transform = transform;
    return num_scene_objects++;
}

int scene_num_objects(void) {
    return num_scene_objects;
}

sk_scene_object_t* scene_get_object(int idx) {
    if (idx < 0 || idx >= num_scene_objects) return NULL;
    return &scene_objects[idx];
}

void scene_submit_render_jobs(void) {
    for (int i = 0; i < num_scene_objects; i++) {
        sk_scene_object_t* obj = &scene_objects[i];
        if (obj->model_id < 0) continue;

        sk_render_job_t render_job;
        render_job.shader = obj->shader;
        render_job.model_id = obj->model_id;
        render_job.transform = obj->transform;
        sk_render_queue_submit(&render_job);
    }
}
