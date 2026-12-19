#ifndef SK_RENDERABLE_TEXTURE
#define SK_RENDERABLE_TEXTURE

#include "fileio/model.h"

#define SK_MAX_RENDERABLE_TEXTURES 256
#define SK_INVALID_RENDERABLE_TEXTURE_ID ((sk_renderable_texture_id_t)-1)

typedef unsigned int sk_renderable_texture_id_t;

typedef struct sk_renderable_texture_t {
	unsigned int gl_tex_id;
} sk_renderable_texture_t;

/* Uploads the already-decoded RGBA8 pixels in `texture->data` as a GL texture.
 * Returns SK_INVALID_RENDERABLE_TEXTURE_ID if there's no pixel data or the table is full. */
sk_renderable_texture_id_t sk_create_renderable_texture(sk_texture_t* texture);
void sk_bind_renderable_texture(sk_renderable_texture_id_t tex_id, int idx);

#endif // SK_RENDERABLE_TEXTURE
