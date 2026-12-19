#include "renderable_model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sk_renderable_model_t renderable_models[SK_MAX_MODELS];

static void upload_model(sk_renderable_model_t* render_model, sk_model_t* model) {
    render_model->renderable_meshes = (sk_renderable_mesh_id_t*)malloc(sizeof(sk_renderable_mesh_id_t) * model->mesh_count);
    for (size_t i = 0; i < model->mesh_count; i++) {
        sk_mesh_t* mesh = &model->meshes[i];
        sk_create_renderable_mesh_info_t create_info;
        create_info.verts = mesh->vertices;
        create_info.num_verts = (unsigned int)mesh->vertex_count;
        create_info.indices = mesh->indices;
        create_info.num_indices = (unsigned int)mesh->index_count;
        render_model->renderable_meshes[i] = sk_create_renderable_mesh(&create_info);
    }

    render_model->renderable_textures = (sk_renderable_texture_id_t*)malloc(sizeof(sk_renderable_texture_id_t) * model->texture_count);
	for (size_t i = 0; i < model->texture_count; i++) {
		sk_texture_t* texture = &model->textures[i];
		render_model->renderable_textures[i] = sk_create_renderable_texture(texture);
	}

    render_model->node_world_mats = (sk_mat4*)malloc(sizeof(sk_mat4) * model->node_count);
    render_model->uploaded = 1;
}

void sk_draw_renderable_model(sk_model_id_t model_id, sk_shader_id_t shader, const sk_mat4* model_mat) {
    sk_model_t* model = sk_model_get(model_id);
    if (!model) return;

    sk_renderable_model_t* render_model = &renderable_models[model_id];
    if (!render_model->uploaded) {
        upload_model(render_model, model);
    }

    for (size_t i = 0; i < model->node_count; i++) {
        sk_node_t* node = &model->nodes[i];
        sk_mat4 local;
        memcpy(local.m, node->transform, sizeof(local.m));

        sk_mat4 parent_mat = node->parent < 0 ? *model_mat : render_model->node_world_mats[node->parent];
        sk_mat4 world = sk_mat4_mul(parent_mat, local);
        render_model->node_world_mats[i] = world;

        if (node->mesh_count == 0) continue;
        sk_shader_set_mat4(shader, "model_mat", &world);
        for (size_t m = 0; m < node->mesh_count; m++) {
            sk_renderable_mesh_id_t renderable_mesh = render_model->renderable_meshes[m];
            sk_bind_renderable_mesh(renderable_mesh);

			uint32_t mesh_idx = node->mesh_indices[m];
			sk_mesh_t* mesh = &model->meshes[mesh_idx];
			sk_material_t* mat = &model->materials[mesh->material_index];
			for (size_t j = 0; j < mat->texture_count; j++) {
				sk_material_texture_t* mat_tex = &mat->textures[j];
				if (mat_tex->type != SK_TEXTURE_TYPE_DIFFUSE) continue;
				sk_renderable_texture_id_t renderable_tex_id = render_model->renderable_textures[mat_tex->texture_index];
				sk_shader_set_int(shader, "u_diffuse", 0);
				sk_bind_renderable_texture(renderable_tex_id, 0);
			}

            sk_draw_renderable_mesh(renderable_mesh);
        }
    }
}
