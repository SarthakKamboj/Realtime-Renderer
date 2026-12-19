#include "model.h"

#include <stdlib.h>

#include "assimp_importer.h"

static sk_model_manager_t sk_model_manager;

// can add specific implementations for other file paths separately now
sk_model_id_t sk_model_load(const char* path) {
    sk_model_t* model = sk_assimp_load_model(path);
	return sk_model_register(model);
}

/* ------------------------------------------------------------------ */
/* Freeing                                                             */
/* ------------------------------------------------------------------ */
void sk_model_free(sk_model_t* model)
{
    size_t i, j;
    if (!model) return;

    for (i = 0; i < model->mesh_count; ++i) {
        sk_mesh_t* m = &model->meshes[i];
        free(m->name);
        free(m->vertices);
        free(m->indices);
        for (j = 0; j < m->bone_count; ++j)
            free(m->bones[j].name);
        free(m->bones);
    }
    free(model->meshes);

    for (i = 0; i < model->material_count; ++i) {
        free(model->materials[i].name);
        free(model->materials[i].textures);
    }
    free(model->materials);

    for (i = 0; i < model->texture_count; ++i) {
        free(model->textures[i].source);
        free(model->textures[i].path);
        free(model->textures[i].data);
    }
    free(model->textures);

    for (i = 0; i < model->node_count; ++i) {
        free(model->nodes[i].name);
        free(model->nodes[i].mesh_indices);
    }
    free(model->nodes);

    free(model->path);
    free(model->directory);
    free(model);
}

const char* sk_model_last_error(void) {
    return sk_assimp_model_last_error();
}

sk_model_id_t sk_model_register(sk_model_t* model) {
	if (!model) return -1;
	if (sk_model_manager.num_registered_models == SK_MAX_MODELS) return -1;
	for (int i = 0; i < sk_model_manager.num_registered_models; i++) {
		if (sk_model_manager.models[i] == model) return i;
	}
	sk_model_manager.models[sk_model_manager.num_registered_models] = model;
	sk_model_manager.num_registered_models++;
	return sk_model_manager.num_registered_models-1;
}

sk_model_t* sk_model_get(sk_model_id_t model_id) {
	if (model_id < 0 || model_id >= sk_model_manager.num_registered_models) return NULL;
	return sk_model_manager.models[model_id];
}
