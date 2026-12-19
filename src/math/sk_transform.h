#ifndef SK_TRANSFORM_H
#define SK_TRANSFORM_H

#include "sk_math.h"

typedef struct sk_transform_t {
    sk_vec3 position;
    sk_vec3 rotation;
    sk_vec3 scale;
} sk_transform_t;

typedef struct sk_camera_t {
    sk_vec3 position;
    sk_vec3 target;
    sk_vec3 up;
    float   fov_y;
    float   near_z;
    float   far_z;
} sk_camera_t;

sk_transform_t sk_transform_identity(void);
sk_mat4        sk_transform_to_mat4(const sk_transform_t* transform);

sk_camera_t    sk_camera_default(void);
sk_mat4        sk_camera_view_mat(const sk_camera_t* camera);
sk_mat4        sk_camera_projection_mat(const sk_camera_t* camera, float aspect);

#endif /* SK_TRANSFORM_H */
