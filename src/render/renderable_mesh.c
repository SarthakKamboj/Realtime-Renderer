#include "renderable_mesh.h"

#include <stddef.h>

#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL_opengl.h>

static sk_renderable_mesh_t renderable_meshes[SK_MAX_RENDERABLE_MESHES];

sk_renderable_mesh_id_t sk_create_renderable_mesh(sk_create_renderable_mesh_info_t* create_info) {

    static unsigned int running_id = 0; 

    if (running_id == SK_MAX_RENDERABLE_MESHES) return 0;

    sk_renderable_mesh_t* mesh = &renderable_meshes[running_id];
    mesh->id = running_id;
    running_id++;

    mesh->num_verts = create_info->num_verts;
    mesh->num_indices = create_info->num_indices;

    glGenVertexArrays(1, &mesh->vao);
    glGenBuffers(1, &mesh->vbo);
    glGenBuffers(1, &mesh->ebo);

    glBindVertexArray(mesh->vao);

    glBindBuffer(GL_ARRAY_BUFFER, mesh->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sk_vertex_t) * create_info->num_verts, create_info->verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * create_info->num_indices, create_info->indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(sk_vertex_t), (void*)offsetof(sk_vertex_t, position));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(sk_vertex_t), (void*)offsetof(sk_vertex_t, normal));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(sk_vertex_t), (void*)offsetof(sk_vertex_t, uv));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(sk_vertex_t), (void*)offsetof(sk_vertex_t, color));
    glEnableVertexAttribArray(3);

    glBindVertexArray(0); 

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return mesh->id;
}

void sk_bind_renderable_mesh(sk_renderable_mesh_id_t id) {
    sk_renderable_mesh_t* mesh = &renderable_meshes[id];
    glBindVertexArray(mesh->vao); 
}

void sk_draw_renderable_mesh(sk_renderable_mesh_id_t id) {
    sk_renderable_mesh_t* mesh = &renderable_meshes[id];
    glDrawElements(GL_TRIANGLES, mesh->num_indices, GL_UNSIGNED_INT, 0);
}