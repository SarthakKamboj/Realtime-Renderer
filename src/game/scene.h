#ifndef SK_SCENE
#define SK_SCENE

#include "fileio/model.h"
#include "math/sk_transform.h"
#include "render/shader.h"

#define SK_MAX_SCENE_OBJECTS 64
#define SK_SCENE_OBJECT_NAME_LEN 64

typedef struct sk_scene_object_t {
    char name[SK_SCENE_OBJECT_NAME_LEN];
    sk_model_id_t model_id;
    sk_shader_id_t shader;
    sk_transform_t transform;
} sk_scene_object_t;

/* Returns the new object's index, or -1 if the scene is full. */
int scene_add_object(const char* name, sk_model_id_t model_id, sk_shader_id_t shader, sk_transform_t transform);
int scene_num_objects(void);
sk_scene_object_t* scene_get_object(int idx);
void scene_submit_render_jobs(void);

#endif // SK_SCENE
