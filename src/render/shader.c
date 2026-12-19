#include "shader.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sk_shader_t shaders[10];

static char g_error[512] = "";
 
static void set_error(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(g_error, sizeof(g_error), fmt, args);
    va_end(args);
}

char* read_text_file(const char* path, size_t* out_size)
{
    FILE*  file;
    long   file_size;
    size_t read_count;
    char*  buffer;
    size_t start = 0;
 
    g_error[0] = '\0';
    if (out_size) *out_size = 0;
 
    if (!path) {
        set_error("read_text_file: path is NULL");
        return NULL;
    }
 
    /* Binary mode so the size from ftell matches what fread returns
     * (text mode on Windows would translate \r\n and break that). */
    file = fopen(path, "rb");
    if (!file) {
        set_error("Could not open '%s'", path);
        return NULL;
    }
 
    if (fseek(file, 0, SEEK_END) != 0 || (file_size = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        set_error("Could not determine size of '%s'", path);
        fclose(file);
        return NULL;
    }
 
    buffer = (char*)malloc((size_t)file_size + 1);
    if (!buffer) {
        set_error("Out of memory reading '%s' (%ld bytes)", path, file_size);
        fclose(file);
        return NULL;
    }
 
    read_count = fread(buffer, 1, (size_t)file_size, file);
    fclose(file);
 
    if (read_count != (size_t)file_size) {
        set_error("Failed to read all of '%s'", path);
        free(buffer);
        return NULL;
    }
    buffer[read_count] = '\0';
 
    /* Skip a UTF-8 byte order mark if present. */
    if (read_count >= 3 &&
        (unsigned char)buffer[0] == 0xEF &&
        (unsigned char)buffer[1] == 0xBB &&
        (unsigned char)buffer[2] == 0xBF)
        start = 3;
 
    if (start > 0) {
        read_count -= start;
        memmove(buffer, buffer + start, read_count + 1);
    }
 
    if (out_size) *out_size = read_count;
    return buffer;
}

sk_shader_id_t sk_create_shader(const char* vert_file_path, const char* frag_file_path) { 

    static unsigned int running_id = 0; 

    sk_shader_t* shader = &shaders[running_id];
    shader->id = running_id;
    running_id++;

    char* vert_shader_src = read_text_file(vert_file_path, NULL);
    char* frag_shader_src = read_text_file(frag_file_path, NULL);
    if (!vert_shader_src || !frag_shader_src) {
        printf("ERROR::SHADER::READ_FAILED\n%s\n", g_error);
    }

    GLuint vert_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vert_shader, 1, (const char* const*)&vert_shader_src, NULL);
    glCompileShader(vert_shader);

    int success;
    char infoLog[512];
    glGetShaderiv(vert_shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vert_shader, 512, NULL, infoLog);
        printf("ERROR::SHADER::VERTEX::COMPILATION_FAILED\n%s\n", infoLog);
    }

    unsigned int frag_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(frag_shader, 1, (const char* const*)&frag_shader_src, NULL);
    glCompileShader(frag_shader);

    glGetShaderiv(frag_shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(frag_shader, 512, NULL, infoLog);
        printf("ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n%s\n", infoLog);
    }

    shader->shader_program = glCreateProgram();
    glAttachShader(shader->shader_program, vert_shader);
    glAttachShader(shader->shader_program, frag_shader);
    glLinkProgram(shader->shader_program);

    glGetProgramiv(shader->shader_program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader->shader_program, 512, NULL, infoLog);
        printf("ERROR::SHADER::PROGRAM::LINKING_FAILED\n%s\n", infoLog);
    }

    glDeleteShader(vert_shader);
    glDeleteShader(frag_shader);
    free(vert_shader_src);
    free(frag_shader_src);

    return shader->id;
}

void sk_bind_shader(sk_shader_id_t id) {
    glUseProgram(shaders[id].shader_program);
}

void sk_shader_set_mat4(sk_shader_id_t id, const char* name, const sk_mat4* mat) {
    GLint loc = glGetUniformLocation(shaders[id].shader_program, name);
    if (loc == -1) return;
    glUniformMatrix4fv(loc, 1, GL_FALSE, mat->m);
}

void sk_shader_set_int(sk_shader_id_t id, const char* name, const int val) {
    GLint loc = glGetUniformLocation(shaders[id].shader_program, name);
    if (loc == -1) return;
    glUniform1i(loc, val);
}
