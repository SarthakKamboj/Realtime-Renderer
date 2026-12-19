#ifndef SK_RENDERABLE_MESH
#define SK_RENDERABLE_MESH

#include "fileio/model.h"

#define SK_MAX_RENDERABLE_MESHES 256

typedef unsigned int sk_renderable_mesh_id_t;

typedef struct sk_renderable_mesh_t {
    sk_renderable_mesh_id_t id;
    unsigned int vao, vbo, ebo;
    unsigned int num_indices;
    unsigned int num_verts;
} sk_renderable_mesh_t;

typedef struct sk_create_renderable_mesh_info_t {
    const sk_vertex_t* verts;
    unsigned int num_verts;
    const unsigned int* indices;
    unsigned int num_indices;
} sk_create_renderable_mesh_info_t;

sk_renderable_mesh_id_t sk_create_renderable_mesh(sk_create_renderable_mesh_info_t* create_info);
void sk_bind_renderable_mesh(sk_renderable_mesh_id_t id);
void sk_draw_renderable_mesh(sk_renderable_mesh_id_t id);

#endif // SK_RENDERABLE_MESH
