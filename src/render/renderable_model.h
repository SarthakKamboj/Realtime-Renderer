#ifndef SK_RENDERABLE_MODEL
#define SK_RENDERABLE_MODEL

#include "fileio/model.h"
#include "math/sk_math.h"
#include "renderable_mesh.h"
#include "renderable_texture.h"
#include "shader.h"

typedef struct sk_renderable_model_t {
    int uploaded;
    sk_renderable_mesh_id_t* renderable_meshes;
	sk_renderable_texture_id_t* renderable_textures;
    sk_mat4* node_world_mats;
} sk_renderable_model_t;

void sk_draw_renderable_model(sk_model_id_t model_id, sk_shader_id_t shader, const sk_mat4* model_mat);

#endif // SK_RENDERABLE_MODEL
