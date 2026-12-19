#ifndef SK_SHADER
#define SK_SHADER

#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL_opengl.h>

#include "math/sk_math.h"

typedef unsigned int sk_shader_id_t;

typedef struct sk_shader_t {
    sk_shader_id_t id; 
    unsigned int shader_program;
} sk_shader_t;

sk_shader_id_t sk_create_shader(const char* vert_file_path, const char* frag_file_path);
void sk_bind_shader(sk_shader_id_t id);
void sk_shader_set_mat4(sk_shader_id_t id, const char* name, const sk_mat4* mat);
void sk_shader_set_int(sk_shader_id_t id, const char* name, const int val);

#endif // SK_SHADER
