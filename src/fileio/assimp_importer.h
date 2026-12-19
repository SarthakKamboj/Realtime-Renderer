/*
 * assimp_importer.h - Loads any format Assimp supports (glTF/GLB, FBX, OBJ, DAE, ...)
 * into an sk_model_t. C API, safe to include from C++.
 *
 * Copies out meshes, vertices, indices, normals, tangents, UVs, vertex colors,
 * bone weights, materials, decoded textures (external + embedded) and the
 * node hierarchy.
 *
 * Conventions:
 *   - All matrices are 16 floats, COLUMN-major (OpenGL/Vulkan/GLM friendly).
 *   - Indices are uint32_t, triangles only.
 *   - sk_bone_t ids stored in sk_vertex_t are indices into the owning sk_mesh_t's `bones` array.
 *   - Requires Assimp 5.x.
 */
#ifndef ASSIMP_IMPORTER_H
#define ASSIMP_IMPORTER_H

#include <stddef.h>
#include <stdint.h>

#include "model.h"

// #ifdef __cplusplus
// extern "C" {
// #endif

/*
 * Load a model from disk. Returns NULL on failure; call sk_model_last_error()
 * for a message. Everything is copied out of Assimp, so the returned sk_model_t is
 * fully self-contained. Free it with sk_model_free().
 */
sk_model_t*      sk_assimp_load_model(const char* path);
sk_model_t*      sk_assimp_load_model_ex(const char* path, unsigned int flags);

/* Message for the most recent load failure (not thread-safe). */
const char* sk_assimp_model_last_error(void);

// #ifdef __cplusplus
// }
// #endif

#endif /* ASSIMP_IMPORTER_H */