#ifndef SK_RENDER_QUEUE
#define SK_RENDER_QUEUE

#include <stdlib.h>

#include "fileio/model.h"
#include "math/sk_transform.h"
#include "shader.h"

#define SK_MAX_RENDER_JOBS 256

typedef struct sk_render_job_t {
    sk_shader_id_t shader;
    sk_model_id_t model_id;
    sk_transform_t transform;
} sk_render_job_t;

typedef struct sk_render_queue_t {
    sk_render_job_t render_jobs[SK_MAX_RENDER_JOBS];
    unsigned int num_jobs;
    sk_camera_t camera;
} sk_render_queue_t;

void sk_render_queue_begin_frame();
void sk_render_queue_set_camera(const sk_camera_t* camera);
void sk_render_queue_submit(sk_render_job_t* render_job);
void sk_render_queue_flush();

#endif // SK_RENDER_QUEUE
