/*
 * model.h - Model data types (meshes, materials, textures, node hierarchy) and
 * the model registry. C API, safe to include from C++. Files are loaded by
 * fileio/assimp_importer.c.
 *
 * Conventions:
 *   - All matrices are 16 floats, COLUMN-major (OpenGL/Vulkan/GLM friendly).
 *   - Indices are uint32_t, triangles only.
 *   - sk_bone_t ids stored in sk_vertex_t are indices into the owning sk_mesh_t's `bones` array.
 *   - Requires Assimp 5.x.
 */
#ifndef SK_MODEL_H
#define SK_MODEL_H

#include <stddef.h>
#include <stdint.h>

#define SK_MAX_BONES_PER_VERTEX 4

/* ------------------------------------------------------------------ */
/* sk_vertex_t data (interleaved, ready to upload to a GPU vertex buffer)   */
/* ------------------------------------------------------------------ */
typedef struct sk_vertex_t {
    float   position[3];
    float   normal[3];
    float   tangent[3];
    float   bitangent[3];
    float   uv[2];                                    /* UV channel 0   */
    float   color[4];                                 /* color set 0, default 1,1,1,1 */
    int32_t bone_ids[SK_MAX_BONES_PER_VERTEX];     /* index into sk_mesh_t.bones */
    float   bone_weights[SK_MAX_BONES_PER_VERTEX]; /* 0 = unused slot */
} sk_vertex_t;

/* ------------------------------------------------------------------ */
/* Textures & materials                                                */
/* ------------------------------------------------------------------ */
typedef enum sk_texture_type_t {
    SK_TEXTURE_TYPE_DIFFUSE = 0,
    SK_TEXTURE_TYPE_BASE_COLOR,        /* glTF PBR base color */
    SK_TEXTURE_TYPE_SPECULAR,
    SK_TEXTURE_TYPE_NORMALS,
    SK_TEXTURE_TYPE_HEIGHT,
    SK_TEXTURE_TYPE_EMISSIVE,
    SK_TEXTURE_TYPE_AMBIENT,
    SK_TEXTURE_TYPE_AMBIENT_OCCLUSION,
    SK_TEXTURE_TYPE_METALNESS,
    SK_TEXTURE_TYPE_ROUGHNESS,
    SK_TEXTURE_TYPE_OPACITY,
    SK_TEXTURE_TYPE_LIGHTMAP,
    SK_TEXTURE_TYPE_UNKNOWN,           /* glTF packs metallic-roughness here */
    SK_TEXTURE_TYPE_COUNT
} sk_texture_type_t;

/* One unique image referenced by the model. */
typedef struct sk_texture_t {
    char*    source;        /* path string exactly as stored in the model ("*0" for embedded) */
    char*    path;          /* resolved path relative to the model file; NULL if embedded */
    int      is_embedded;
    char     format_hint[9];/* embedded only: e.g. "png", "jpg"; "" if stored as raw pixels */

    /* Decoded image, ready for glTexImage2D(GL_RGBA, GL_UNSIGNED_BYTE).
     * NULL (and width/height 0) if the image couldn't be loaded or decoded. */
    uint32_t width;         /* pixels */
    uint32_t height;        /* pixels */
    uint8_t* data;          /* width*height*4 RGBA8, bottom row first */
    size_t   data_size;     /* size of `data` in bytes */
} sk_texture_t;

/* A reference from a material to an entry in sk_model_t.textures. */
typedef struct sk_material_texture_t {
    sk_texture_type_t type;
    int32_t     texture_index;  /* index into sk_model_t.textures */
    uint32_t    uv_channel;
} sk_material_texture_t;

typedef struct sk_material_t {
    char*  name;
    float  base_color[4];       /* base color (glTF) or diffuse color */
    float  specular[4];
    float  emissive[4];
    float  shininess;
    float  opacity;
    float  metallic;            /* factor, 0 if not specified */
    float  roughness;           /* factor, 1 if not specified */
    int    two_sided;

    sk_material_texture_t* textures;
    size_t           texture_count;
} sk_material_t;

/* ------------------------------------------------------------------ */
/* Meshes                                                              */
/* ------------------------------------------------------------------ */
typedef struct sk_bone_t {
    char* name;                 /* matches a sk_node_t name */
    float offset[16];           /* inverse bind matrix (mesh space -> bone space) */
} sk_bone_t;

typedef struct sk_mesh_t {
    char*     name;

    sk_vertex_t*   vertices;
    size_t    vertex_count;
    uint32_t* indices;
    size_t    index_count;

    uint32_t  material_index;   /* index into sk_model_t.materials */

    sk_bone_t*     bones;
    size_t    bone_count;

    int       has_normals;
    int       has_tangents;
    int       has_uvs;
    int       has_colors;

    float     aabb_min[3];      /* mesh-local space */
    float     aabb_max[3];
} sk_mesh_t;

/* ------------------------------------------------------------------ */
/* sk_node_t hierarchy                                                      */
/* ------------------------------------------------------------------ */
/* Nodes are stored flattened in depth-first order, so a node's parent
 * always appears before it. nodes[0] is the root. */
typedef struct sk_node_t {
    char*     name;
    int32_t   parent;           /* index into sk_model_t.nodes, -1 for root */
    float     transform[16];    /* local transform relative to parent */
    uint32_t* mesh_indices;     /* meshes drawn by this node */
    size_t    mesh_count;
} sk_node_t;

/* ------------------------------------------------------------------ */
/* sk_model_t                                                               */
/* ------------------------------------------------------------------ */
typedef struct sk_model_t {
    char*     path;             /* path passed to sk_model_load */
    char*     directory;        /* directory of the model, with trailing slash ("" if none) */

    sk_mesh_t*     meshes;      size_t mesh_count;
    sk_material_t* materials;   size_t material_count;
    sk_texture_t*  textures;    size_t texture_count;   /* unique images */
    sk_node_t*     nodes;       size_t node_count;

    float     aabb_min[3];      /* union of mesh AABBs (ignores node transforms) */
    float     aabb_max[3];
} sk_model_t;

/* Extra loading options for load_model_ex (OR together). */
enum {
    SK_MODEL_LOAD_FLIP_UVS     = 1 << 0,  /* flip V coordinate (e.g. for D3D-style UVs) */
    SK_MODEL_LOAD_FLIP_WINDING = 1 << 1   /* flip triangle winding order */
};

typedef int sk_model_id_t;

/*
 * Load a model from disk and register it. Returns the model id, or -1 on
 * failure; call sk_model_last_error() for a message.
 */
sk_model_id_t sk_model_load(const char* path);

void sk_model_free(sk_model_t* model);

/* Message for the most recent load failure (not thread-safe). */
const char* sk_model_last_error(void);

#define SK_MAX_MODELS 500
typedef struct sk_model_manager_t {
	int model_ids[SK_MAX_MODELS];
	sk_model_t* models[SK_MAX_MODELS];
	int num_registered_models;
} sk_model_manager_t;

sk_model_id_t sk_model_register(sk_model_t* model);
sk_model_t* sk_model_get(sk_model_id_t model_id);


#endif /* SK_MODEL_H */
