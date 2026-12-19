#include "model_loader.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "app/input.h"
#include "fileio/model.h"
#include "math/sk_transform.h"
#include "scene.h"
#include "render/shader.h"

static sk_model_loader_t model_loader;

/* "/path/to/kart.glb" -> "kart" */
static void name_from_path(const char* path, char* out, size_t out_len) {
    const char* base = strrchr(path, '/');
    base = base ? base + 1 : path;
    const char* dot = strrchr(base, '.');
    size_t len = dot ? (size_t)(dot - base) : strlen(base);
    if (len >= out_len) len = out_len - 1;
    memcpy(out, base, len);
    out[len] = '\0';
}

void model_loader_init(void) {
    // const char* model_path = "/Users/sarthakkamboj/projects/sk_realtime_renderer/assets/triangle.fbx";
    // const char* model_path = "/Users/sarthakkamboj/Downloads/rover.fbx";
    // const char* model_path = "/Users/sarthakkamboj/Downloads/artisan.fbx";
    // const char* model_path = "/Users/sarthakkamboj/Downloads/artisan.glb";
    // const char* model_path = "/Users/sarthakkamboj/Downloads/kart.glb";
	// const char* model_path = "/Users/sarthakkamboj/Downloads/monkey/monkey.fbx";
	//  
    // const char* model_path = "/Users/sarthakkamboj/Downloads/checkered_box.glb";
	// model_loader_load(model_path);
}

void model_loader_request(const char* path) {
    if (!path) return;
    strncpy(model_loader.pending_path, path, SK_MODEL_PATH_MAX - 1);
    model_loader.pending_path[SK_MODEL_PATH_MAX - 1] = '\0';
    model_loader.has_pending = 1;
}

void model_loader_update(void) {
    if (model_loader.has_pending) {
        model_loader.has_pending = 0;
        model_loader_load(model_loader.pending_path);
    }

    sk_scene_object_t* obj = scene_get_object(model_loader.object_idx);
    if (!obj) return;

    if (sk_keyboard.space.down_this_frame == 1) {
        obj->transform.rotation.z += 180.0f;
        obj->transform.rotation.z = fmodf(obj->transform.rotation.z, 360.0f);
    }
}

void model_loader_load(const char* model_path) {
	sk_model_id_t model_id = sk_model_load(model_path);
    if (model_id < 0) {
        printf("%s\n", sk_model_last_error());
    }

    const char* vert_filepath = "/Users/sarthakkamboj/projects/sk_realtime_renderer/assets/vert.glsl";
    const char* frag_filepath = "/Users/sarthakkamboj/projects/sk_realtime_renderer/assets/frag.glsl";
    sk_shader_id_t shader = sk_create_shader(vert_filepath, frag_filepath);

    sk_transform_t transform = sk_transform_identity();
    transform.scale = sk_vec3_make(0.5f, 0.5f, 0.5f);
    transform.rotation.y = 90.0f;

    char name[SK_SCENE_OBJECT_NAME_LEN];
    name_from_path(model_path, name, sizeof(name));
    model_loader.object_idx = scene_add_object(name, model_id, shader, transform);
}
