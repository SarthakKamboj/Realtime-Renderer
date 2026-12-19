/*
 * assimp_importer.c - Loads model files through Assimp into sk_model_t
 * (meshes, materials, decoded textures, node hierarchy).
 */
#include "assimp_importer.h"

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/material.h>

#include <float.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Assimp compiles its own (non-static) copy of stb_image, so keep ours private
 * to this file to avoid duplicate symbols at link time. */
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

/* ------------------------------------------------------------------ */
/* Error handling                                                      */
/* ------------------------------------------------------------------ */
static char g_error[512] = "";

static void sk_assimp_set_error(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(g_error, sizeof(g_error), fmt, args);
    va_end(args);
}

const char* sk_assimp_model_last_error(void)
{
    return g_error;
}

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */
static char* str_dup(const char* s)
{
    size_t n = strlen(s) + 1;
    char* p = (char*)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* Assimp matrices are row-major; convert to column-major float[16]. */
static void copy_matrix(float out[16], const struct aiMatrix4x4* m)
{
    out[0]  = (float)m->a1; out[1]  = (float)m->b1; out[2]  = (float)m->c1; out[3]  = (float)m->d1;
    out[4]  = (float)m->a2; out[5]  = (float)m->b2; out[6]  = (float)m->c2; out[7]  = (float)m->d2;
    out[8]  = (float)m->a3; out[9]  = (float)m->b3; out[10] = (float)m->c3; out[11] = (float)m->d3;
    out[12] = (float)m->a4; out[13] = (float)m->b4; out[14] = (float)m->c4; out[15] = (float)m->d4;
}

static void set4(float* out, float a, float b, float c, float d)
{
    out[0] = a; out[1] = b; out[2] = c; out[3] = d;
}

/* Returns the directory part of `path` including the trailing slash. */
static char* get_directory(const char* path)
{
    const char* slash  = strrchr(path, '/');
    const char* bslash = strrchr(path, '\\');
    const char* last   = slash > bslash ? slash : bslash;
    size_t len = last ? (size_t)(last - path) + 1 : 0;

    char* dir = (char*)malloc(len + 1);
    if (!dir) return NULL;
    memcpy(dir, path, len);
    dir[len] = '\0';
    return dir;
}

static int is_absolute_path(const char* p)
{
    return p[0] == '/' || p[0] == '\\' || (p[0] && p[1] == ':');
}

/* Joins directory + texture path and normalizes backslashes to '/'. */
static char* resolve_texture_path(const char* dir, const char* raw)
{
    size_t dlen = is_absolute_path(raw) ? 0 : strlen(dir);
    size_t rlen = strlen(raw);
    char* out = (char*)malloc(dlen + rlen + 1);
    size_t i;
    if (!out) return NULL;
    if (dlen) memcpy(out, dir, dlen);
    memcpy(out + dlen, raw, rlen + 1);
    for (i = 0; out[i]; ++i)
        if (out[i] == '\\') out[i] = '/';
    return out;
}

/* ------------------------------------------------------------------ */
/* Meshes                                                              */
/* ------------------------------------------------------------------ */
static int sk_assimp_load_bones(sk_mesh_t* out, const struct aiMesh* m)
{
    unsigned int b, w;

    if (m->mNumBones == 0) return 1;

    out->bones = (sk_bone_t*)calloc(m->mNumBones, sizeof(sk_bone_t));
    if (!out->bones) return 0;
    out->bone_count = m->mNumBones;

    for (b = 0; b < m->mNumBones; ++b) {
        const struct aiBone* bone = m->mBones[b];

        out->bones[b].name = str_dup(bone->mName.data);
        if (!out->bones[b].name) return 0;
        copy_matrix(out->bones[b].offset, &bone->mOffsetMatrix);

        for (w = 0; w < bone->mNumWeights; ++w) {
            unsigned int vid   = bone->mWeights[w].mVertexId;
            float        weight = (float)bone->mWeights[w].mWeight;
            sk_vertex_t*      v;
            int          slot = -1, k;

            if (vid >= out->vertex_count || weight <= 0.0f) continue;
            v = &out->vertices[vid];

            /* Use a free slot, otherwise replace the smallest weight if ours is larger. */
            for (k = 0; k < SK_MAX_BONES_PER_VERTEX; ++k) {
                if (v->bone_weights[k] == 0.0f) { slot = k; break; }
            }
            if (slot < 0) {
                int smallest = 0;
                for (k = 1; k < SK_MAX_BONES_PER_VERTEX; ++k)
                    if (v->bone_weights[k] < v->bone_weights[smallest]) smallest = k;
                if (weight > v->bone_weights[smallest]) slot = smallest;
            }
            if (slot >= 0) {
                v->bone_ids[slot]     = (int32_t)b;
                v->bone_weights[slot] = weight;
            }
        }
    }
    return 1;
}

static int sk_assimp_load_mesh(sk_mesh_t* out, const struct aiMesh* m)
{
    unsigned int i, f;
    size_t tri_count = 0, idx = 0;

    out->name = str_dup(m->mName.data);
    if (!out->name) return 0;

    out->material_index = m->mMaterialIndex;
    out->has_normals    = m->mNormals != NULL;
    out->has_tangents   = m->mTangents != NULL && m->mBitangents != NULL;
    out->has_uvs        = m->mTextureCoords[0] != NULL;
    out->has_colors     = m->mColors[0] != NULL;

    /* ---- vertices ---- */
    if (m->mNumVertices > 0) {
        out->vertices = (sk_vertex_t*)calloc(m->mNumVertices, sizeof(sk_vertex_t));
        if (!out->vertices) return 0;
    }
    out->vertex_count = m->mNumVertices;

    out->aabb_min[0] = out->aabb_min[1] = out->aabb_min[2] =  FLT_MAX;
    out->aabb_max[0] = out->aabb_max[1] = out->aabb_max[2] = -FLT_MAX;

    for (i = 0; i < m->mNumVertices; ++i) {
        sk_vertex_t* v = &out->vertices[i];
        int k;

        v->position[0] = (float)m->mVertices[i].x;
        v->position[1] = (float)m->mVertices[i].y;
        v->position[2] = (float)m->mVertices[i].z;

        for (k = 0; k < 3; ++k) {
            if (v->position[k] < out->aabb_min[k]) out->aabb_min[k] = v->position[k];
            if (v->position[k] > out->aabb_max[k]) out->aabb_max[k] = v->position[k];
        }

        if (out->has_normals) {
            v->normal[0] = (float)m->mNormals[i].x;
            v->normal[1] = (float)m->mNormals[i].y;
            v->normal[2] = (float)m->mNormals[i].z;
        }
        if (out->has_tangents) {
            v->tangent[0]   = (float)m->mTangents[i].x;
            v->tangent[1]   = (float)m->mTangents[i].y;
            v->tangent[2]   = (float)m->mTangents[i].z;
            v->bitangent[0] = (float)m->mBitangents[i].x;
            v->bitangent[1] = (float)m->mBitangents[i].y;
            v->bitangent[2] = (float)m->mBitangents[i].z;
        }
        if (out->has_uvs) {
            v->uv[0] = (float)m->mTextureCoords[0][i].x;
            v->uv[1] = (float)m->mTextureCoords[0][i].y;
        }
        if (out->has_colors) {
            v->color[0] = (float)m->mColors[0][i].r;
            v->color[1] = (float)m->mColors[0][i].g;
            v->color[2] = (float)m->mColors[0][i].b;
            v->color[3] = (float)m->mColors[0][i].a;
        } else {
            set4(v->color, 1.0f, 1.0f, 1.0f, 1.0f);
        }
    }

    if (m->mNumVertices == 0) {
        memset(out->aabb_min, 0, sizeof(out->aabb_min));
        memset(out->aabb_max, 0, sizeof(out->aabb_max));
    }

    /* ---- indices (triangles only; points/lines are skipped) ---- */
    for (f = 0; f < m->mNumFaces; ++f)
        if (m->mFaces[f].mNumIndices == 3) tri_count++;

    if (tri_count > 0) {
        out->indices = (uint32_t*)malloc(tri_count * 3 * sizeof(uint32_t));
        if (!out->indices) return 0;
    }
    for (f = 0; f < m->mNumFaces; ++f) {
        const struct aiFace* face = &m->mFaces[f];
        if (face->mNumIndices != 3) continue;
        out->indices[idx++] = face->mIndices[0];
        out->indices[idx++] = face->mIndices[1];
        out->indices[idx++] = face->mIndices[2];
    }
    out->index_count = idx;

    /* ---- bones / skinning ---- */
    return sk_assimp_load_bones(out, m);
}

/* ------------------------------------------------------------------ */
/* Textures & materials                                                */
/* ------------------------------------------------------------------ */
static const struct {
    enum aiTextureType ai;
    sk_texture_type_t type;
} k_texture_map[] = {
    { aiTextureType_DIFFUSE,           SK_TEXTURE_TYPE_DIFFUSE           },
    { aiTextureType_BASE_COLOR,        SK_TEXTURE_TYPE_BASE_COLOR        },
    { aiTextureType_SPECULAR,          SK_TEXTURE_TYPE_SPECULAR          },
    { aiTextureType_NORMALS,           SK_TEXTURE_TYPE_NORMALS           },
    { aiTextureType_HEIGHT,            SK_TEXTURE_TYPE_HEIGHT            },
    { aiTextureType_EMISSIVE,          SK_TEXTURE_TYPE_EMISSIVE          },
    { aiTextureType_AMBIENT,           SK_TEXTURE_TYPE_AMBIENT           },
    { aiTextureType_AMBIENT_OCCLUSION, SK_TEXTURE_TYPE_AMBIENT_OCCLUSION },
    { aiTextureType_METALNESS,         SK_TEXTURE_TYPE_METALNESS         },
    { aiTextureType_DIFFUSE_ROUGHNESS, SK_TEXTURE_TYPE_ROUGHNESS         },
    { aiTextureType_OPACITY,           SK_TEXTURE_TYPE_OPACITY           },
    { aiTextureType_LIGHTMAP,          SK_TEXTURE_TYPE_LIGHTMAP          },
    { aiTextureType_UNKNOWN,           SK_TEXTURE_TYPE_UNKNOWN           },
};
#define TEXTURE_MAP_COUNT (sizeof(k_texture_map) / sizeof(k_texture_map[0]))

static const struct aiTexture* sk_assimp_find_embedded(const struct aiScene* scene, const char* raw)
{
    unsigned int i;
    if (raw[0] == '*') {
        unsigned long idx = strtoul(raw + 1, NULL, 10);
        return idx < scene->mNumTextures ? scene->mTextures[idx] : NULL;
    }
    for (i = 0; i < scene->mNumTextures; ++i) {
        const struct aiTexture* t = scene->mTextures[i];
        if (t->mFilename.length > 0 && strcmp(t->mFilename.data, raw) == 0)
            return t;
    }
    return NULL;
}

/* Textures are decoded here at load time to RGBA8, so the renderer can hand
 * sk_texture_t.data straight to OpenGL. Decoded images are flipped so the bottom
 * row comes first: OpenGL's UV origin, which is how Assimp returns UVs (v = 0 at
 * the bottom). */
static int sk_assimp_store_pixels(sk_texture_t* out, uint8_t* pixels, int width, int height)
{
    out->data = pixels;
    out->width = (uint32_t)width;
    out->height = (uint32_t)height;
    out->data_size = (size_t)width * (size_t)height * 4;
    return 1;
}

static int sk_assimp_decode_embedded_texture(sk_texture_t* out, const struct aiTexture* t)
{
    int width, height;
    uint8_t* pixels;

    out->is_embedded = 1;
    memcpy(out->format_hint, t->achFormatHint, sizeof(out->format_hint) - 1);
    out->format_hint[sizeof(out->format_hint) - 1] = '\0';

    if (t->mHeight == 0) {
        /* A whole image file (png/jpg/...) held in memory; mWidth is its byte size. */
        stbi_set_flip_vertically_on_load(1);
        pixels = stbi_load_from_memory((const stbi_uc*)t->pcData, (int)t->mWidth,
                                       &width, &height, NULL, 4);
        if (!pixels) {
            printf("Failed to decode embedded texture '%s': %s\n",
                   t->mFilename.data, stbi_failure_reason());
            return 0;
        }
        return sk_assimp_store_pixels(out, pixels, width, height);
    }

    /* Already raw pixels. aiTexel is BGRA; convert to RGBA8. Stored in Assimp's
     * row order (not flipped): this form is rare, so flip it if it shows up upside down. */
    {
        size_t n = (size_t)t->mWidth * t->mHeight, i;
        pixels = (uint8_t*)malloc(n * 4);
        if (!pixels) return 0;
        for (i = 0; i < n; ++i) {
            pixels[i * 4 + 0] = t->pcData[i].r;
            pixels[i * 4 + 1] = t->pcData[i].g;
            pixels[i * 4 + 2] = t->pcData[i].b;
            pixels[i * 4 + 3] = t->pcData[i].a;
        }
        return sk_assimp_store_pixels(out, pixels, (int)t->mWidth, (int)t->mHeight);
    }
}

static int sk_assimp_decode_file_texture(sk_texture_t* out)
{
    int width, height;
    uint8_t* pixels;

    stbi_set_flip_vertically_on_load(1);
    pixels = stbi_load(out->path, &width, &height, NULL, 4);
    if (!pixels) {
        printf("Failed to load texture '%s': %s\n", out->path, stbi_failure_reason());
        return 0;
    }
    return sk_assimp_store_pixels(out, pixels, width, height);
}

/* Returns the index into model->textures, adding it if new. -1 on failure.
 * model->textures must have been allocated with enough capacity. */
static int32_t sk_assimp_find_or_add_texture(sk_model_t* model, const struct aiScene* scene, const char* raw)
{
    size_t i;
    sk_texture_t* t;
    const struct aiTexture* embedded;

    for (i = 0; i < model->texture_count; ++i)
        if (strcmp(model->textures[i].source, raw) == 0)
            return (int32_t)i;

    t = &model->textures[model->texture_count];
    memset(t, 0, sizeof(*t));

    t->source = str_dup(raw);
    if (!t->source) return -1;

    /* A texture that can't be decoded (missing file, unsupported format) is
     * kept with data == NULL rather than failing the whole model. */
    embedded = sk_assimp_find_embedded(scene, raw);
    if (embedded) {
        sk_assimp_decode_embedded_texture(t, embedded);
    } else {
        t->path = resolve_texture_path(model->directory, raw);
        if (!t->path) {
            free(t->source);
            memset(t, 0, sizeof(*t));
            return -1;
        }
        sk_assimp_decode_file_texture(t);
    }

    return (int32_t)model->texture_count++;
}

static void sk_assimp_load_material_scalars(sk_material_t* out, const struct aiMaterial* mat)
{
    struct aiString name;
    struct aiColor4D c;
    ai_real f;
    int n;

    set4(out->base_color, 1.0f, 1.0f, 1.0f, 1.0f);
    set4(out->specular,   0.0f, 0.0f, 0.0f, 1.0f);
    set4(out->emissive,   0.0f, 0.0f, 0.0f, 1.0f);
    out->shininess = 0.0f;
    out->opacity   = 1.0f;
    out->metallic  = 0.0f;
    out->roughness = 1.0f;
    out->two_sided = 0;

    if (aiGetMaterialString(mat, AI_MATKEY_NAME, &name) == aiReturn_SUCCESS)
        out->name = str_dup(name.data);
    else
        out->name = str_dup("");

    if (aiGetMaterialColor(mat, AI_MATKEY_BASE_COLOR, &c) == aiReturn_SUCCESS ||
        aiGetMaterialColor(mat, AI_MATKEY_COLOR_DIFFUSE, &c) == aiReturn_SUCCESS)
        set4(out->base_color, (float)c.r, (float)c.g, (float)c.b, (float)c.a);

    if (aiGetMaterialColor(mat, AI_MATKEY_COLOR_SPECULAR, &c) == aiReturn_SUCCESS)
        set4(out->specular, (float)c.r, (float)c.g, (float)c.b, (float)c.a);

    if (aiGetMaterialColor(mat, AI_MATKEY_COLOR_EMISSIVE, &c) == aiReturn_SUCCESS)
        set4(out->emissive, (float)c.r, (float)c.g, (float)c.b, (float)c.a);

    if (aiGetMaterialFloat(mat, AI_MATKEY_SHININESS, &f) == aiReturn_SUCCESS)
        out->shininess = (float)f;
    if (aiGetMaterialFloat(mat, AI_MATKEY_OPACITY, &f) == aiReturn_SUCCESS)
        out->opacity = (float)f;
    if (aiGetMaterialFloat(mat, AI_MATKEY_METALLIC_FACTOR, &f) == aiReturn_SUCCESS)
        out->metallic = (float)f;
    if (aiGetMaterialFloat(mat, AI_MATKEY_ROUGHNESS_FACTOR, &f) == aiReturn_SUCCESS)
        out->roughness = (float)f;
    if (aiGetMaterialInteger(mat, AI_MATKEY_TWOSIDED, &n) == aiReturn_SUCCESS)
        out->two_sided = n != 0;
}

static int sk_assimp_load_materials(sk_model_t* model, const struct aiScene* scene)
{
    unsigned int m, t, i;
    size_t total_refs = 0;

    if (scene->mNumMaterials == 0) return 1;

    model->materials = (sk_material_t*)calloc(scene->mNumMaterials, sizeof(sk_material_t));
    if (!model->materials) return 0;
    model->material_count = scene->mNumMaterials;

    /* Upper bound for unique textures: total number of texture references. */
    for (m = 0; m < scene->mNumMaterials; ++m)
        for (t = 0; t < TEXTURE_MAP_COUNT; ++t)
            total_refs += aiGetMaterialTextureCount(scene->mMaterials[m], k_texture_map[t].ai);

    if (total_refs > 0) {
        model->textures = (sk_texture_t*)calloc(total_refs, sizeof(sk_texture_t));
        if (!model->textures) return 0;
    }

    for (m = 0; m < scene->mNumMaterials; ++m) {
        const struct aiMaterial* mat = scene->mMaterials[m];
        sk_material_t* out = &model->materials[m];
        size_t refs = 0;

        sk_assimp_load_material_scalars(out, mat);
        if (!out->name) return 0;

        for (t = 0; t < TEXTURE_MAP_COUNT; ++t)
            refs += aiGetMaterialTextureCount(mat, k_texture_map[t].ai);
        if (refs == 0) continue;

        out->textures = (sk_material_texture_t*)calloc(refs, sizeof(sk_material_texture_t));
        if (!out->textures) return 0;

        for (t = 0; t < TEXTURE_MAP_COUNT; ++t) {
            unsigned int count = aiGetMaterialTextureCount(mat, k_texture_map[t].ai);

            for (i = 0; i < count; ++i) {
                struct aiString path;
                unsigned int uv_index = 0;
                int32_t tex_index;
                size_t k;
                int duplicate = 0;

                if (aiGetMaterialTexture(mat, k_texture_map[t].ai, i, &path,
                                         NULL, &uv_index, NULL, NULL, NULL, NULL)
                    != aiReturn_SUCCESS)
                    continue;

                tex_index = sk_assimp_find_or_add_texture(model, scene, path.data);
                if (tex_index < 0) return 0;

                /* glTF reports base color under both DIFFUSE and BASE_COLOR; keep one. */
                if (k_texture_map[t].type == SK_TEXTURE_TYPE_BASE_COLOR) {
                    for (k = 0; k < out->texture_count; ++k)
                        if (out->textures[k].type == SK_TEXTURE_TYPE_DIFFUSE &&
                            out->textures[k].texture_index == tex_index)
                            duplicate = 1;
                }
                if (duplicate) continue;

                out->textures[out->texture_count].type          = k_texture_map[t].type;
                out->textures[out->texture_count].texture_index = tex_index;
                out->textures[out->texture_count].uv_channel    = uv_index;
                out->texture_count++;
            }
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* sk_node_t hierarchy                                                      */
/* ------------------------------------------------------------------ */
static size_t sk_assimp_count_nodes(const struct aiNode* n)
{
    size_t total = 1;
    unsigned int i;
    for (i = 0; i < n->mNumChildren; ++i)
        total += sk_assimp_count_nodes(n->mChildren[i]);
    return total;
}

static int sk_assimp_flatten_nodes(sk_model_t* model, const struct aiNode* n, int32_t parent, size_t* cursor)
{
    size_t idx = (*cursor)++;
    sk_node_t* out = &model->nodes[idx];
    unsigned int i;

    out->name = str_dup(n->mName.data);
    if (!out->name) return 0;

    out->parent = parent;
    copy_matrix(out->transform, &n->mTransformation);

    if (n->mNumMeshes > 0) {
        out->mesh_indices = (uint32_t*)malloc(n->mNumMeshes * sizeof(uint32_t));
        if (!out->mesh_indices) return 0;
        for (i = 0; i < n->mNumMeshes; ++i)
            out->mesh_indices[i] = n->mMeshes[i];
        out->mesh_count = n->mNumMeshes;
    }

    for (i = 0; i < n->mNumChildren; ++i)
        if (!sk_assimp_flatten_nodes(model, n->mChildren[i], (int32_t)idx, cursor))
            return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */
sk_model_t* sk_assimp_load_model(const char* path)
{
    return sk_assimp_load_model_ex(path, 0);
}

sk_model_t* sk_assimp_load_model_ex(const char* path, unsigned int flags)
{
    const struct aiScene* scene;
    sk_model_t* model;
    unsigned int post =
        aiProcess_Triangulate           |
        aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals      |  /* only if the file has no normals */
        aiProcess_CalcTangentSpace      |  /* needs normals + UVs */
        aiProcess_GenUVCoords           |
        aiProcess_LimitBoneWeights      |  /* max 4 influences per vertex */
        aiProcess_SortByPType           |
        aiProcess_ImproveCacheLocality;
    unsigned int i;
    size_t cursor = 0;

    g_error[0] = '\0';

    if (!path) {
        sk_assimp_set_error("sk_model_load: path is NULL");
        return NULL;
    }
    if (flags & SK_MODEL_LOAD_FLIP_UVS)     post |= aiProcess_FlipUVs;
    if (flags & SK_MODEL_LOAD_FLIP_WINDING) post |= aiProcess_FlipWindingOrder;

    scene = aiImportFile(path, post);
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        sk_assimp_set_error("Assimp failed to load '%s': %s", path, aiGetErrorString());
        if (scene) aiReleaseImport(scene);
        return NULL;
    }

    model = (sk_model_t*)calloc(1, sizeof(sk_model_t));
    if (!model) goto oom;

    model->path      = str_dup(path);
    model->directory = get_directory(path);
    if (!model->path || !model->directory) goto oom;

    /* ---- meshes ---- */
    if (scene->mNumMeshes > 0) {
        model->meshes = (sk_mesh_t*)calloc(scene->mNumMeshes, sizeof(sk_mesh_t));
        if (!model->meshes) goto oom;
        model->mesh_count = scene->mNumMeshes;

        for (i = 0; i < scene->mNumMeshes; ++i)
            if (!sk_assimp_load_mesh(&model->meshes[i], scene->mMeshes[i])) goto oom;
    }

    /* ---- model-wide bounding box ---- */
    model->aabb_min[0] = model->aabb_min[1] = model->aabb_min[2] =  FLT_MAX;
    model->aabb_max[0] = model->aabb_max[1] = model->aabb_max[2] = -FLT_MAX;
    for (i = 0; i < model->mesh_count; ++i) {
        const sk_mesh_t* m = &model->meshes[i];
        int k;
        if (m->vertex_count == 0) continue;
        for (k = 0; k < 3; ++k) {
            if (m->aabb_min[k] < model->aabb_min[k]) model->aabb_min[k] = m->aabb_min[k];
            if (m->aabb_max[k] > model->aabb_max[k]) model->aabb_max[k] = m->aabb_max[k];
        }
    }
    if (model->aabb_min[0] > model->aabb_max[0]) {   /* no geometry */
        memset(model->aabb_min, 0, sizeof(model->aabb_min));
        memset(model->aabb_max, 0, sizeof(model->aabb_max));
    }

    /* ---- materials & textures ---- */
    if (!sk_assimp_load_materials(model, scene)) goto oom;

    /* ---- node hierarchy ---- */
    model->nodes = (sk_node_t*)calloc(sk_assimp_count_nodes(scene->mRootNode), sizeof(sk_node_t));
    if (!model->nodes) goto oom;
    model->node_count = sk_assimp_count_nodes(scene->mRootNode);
    if (!sk_assimp_flatten_nodes(model, scene->mRootNode, -1, &cursor)) goto oom;

    aiReleaseImport(scene);   /* everything has been copied out */
    return model;

oom:
    sk_assimp_set_error("sk_model_load: out of memory while loading '%s'", path);
    sk_model_free(model);
    aiReleaseImport(scene);
    return NULL;
}