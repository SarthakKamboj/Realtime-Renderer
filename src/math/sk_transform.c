#include "sk_transform.h"

sk_transform_t sk_transform_identity(void)
{
    sk_transform_t t;
    t.position = sk_vec3_make(0.0f, 0.0f, 0.0f);
    t.rotation = sk_vec3_make(0.0f, 0.0f, 0.0f);
    t.scale    = sk_vec3_make(1.0f, 1.0f, 1.0f);
    return t;
}

sk_mat4 sk_transform_to_mat4(const sk_transform_t* transform)
{
    sk_mat4 m = sk_mat4_from_translation(transform->position);
    m = sk_mat4_rotate(m, sk_radians(transform->rotation.z), sk_vec3_make(0.0f, 0.0f, 1.0f));
    m = sk_mat4_rotate(m, sk_radians(transform->rotation.y), sk_vec3_make(0.0f, 1.0f, 0.0f));
    m = sk_mat4_rotate(m, sk_radians(transform->rotation.x), sk_vec3_make(1.0f, 0.0f, 0.0f));
    m = sk_mat4_scale(m, transform->scale);
    return m;
}

sk_camera_t sk_camera_default(void)
{
    sk_camera_t c;
    c.position = sk_vec3_make(0.0f, 0.0f, 3.0f);
    c.target   = sk_vec3_make(0.0f, 0.0f, 0.0f);
    c.up       = sk_vec3_make(0.0f, 1.0f, 0.0f);
    c.fov_y    = 60.0f;
    c.near_z   = 0.1f;
    c.far_z    = 1000.0f;
    return c;
}

sk_mat4 sk_camera_view_mat(const sk_camera_t* camera)
{
    return sk_mat4_look_at(camera->position, camera->target, camera->up);
}

sk_mat4 sk_camera_projection_mat(const sk_camera_t* camera, float aspect)
{
    return sk_mat4_perspective(sk_radians(camera->fov_y), aspect, camera->near_z, camera->far_z);
}
