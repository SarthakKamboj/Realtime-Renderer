#include "renderable_texture.h"

#include <stddef.h>
#include <stdio.h>

#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL_opengl.h>

static sk_renderable_texture_t renderable_textures[SK_MAX_RENDERABLE_TEXTURES];

sk_renderable_texture_id_t sk_create_renderable_texture(sk_texture_t* texture) {
	static unsigned int running_id = 0;

	if (running_id == SK_MAX_RENDERABLE_TEXTURES) return SK_INVALID_RENDERABLE_TEXTURE_ID;

	/* The model loader already decoded the image; data is NULL if that failed. */
	if (!texture || !texture->data) {
		printf("Skipping texture '%s': no pixel data\n", texture ? texture->source : "(null)");
		return SK_INVALID_RENDERABLE_TEXTURE_ID;
	}

	sk_renderable_texture_id_t id = running_id++;
	sk_renderable_texture_t* renderable_texture = &renderable_textures[id];

	glGenTextures(1, &renderable_texture->gl_tex_id);
	glBindTexture(GL_TEXTURE_2D, renderable_texture->gl_tex_id);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	/* Rows are tightly packed RGBA8, but don't rely on the default 4-byte alignment. */
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)texture->width, (GLsizei)texture->height,
	             0, GL_RGBA, GL_UNSIGNED_BYTE, texture->data);
	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	return id;
}

void sk_bind_renderable_texture(sk_renderable_texture_id_t texture_id, int idx) {
	glActiveTexture(GL_TEXTURE0 + idx);
	glBindTexture(GL_TEXTURE_2D, renderable_textures[texture_id].gl_tex_id);
}
