#include "render_queue.h"

#include "render_state.h"

#include "renderable_model.h"

static sk_render_queue_t render_queue;

void sk_render_queue_begin_frame() {
    render_queue.num_jobs = 0;
}

void sk_render_queue_set_camera(const sk_camera_t* camera) {
    render_queue.camera = *camera;
}

void sk_render_queue_submit(sk_render_job_t* render_job) {
    if (render_queue.num_jobs == SK_MAX_RENDER_JOBS) return;
    unsigned int idx = render_queue.num_jobs;
    render_queue.render_jobs[idx] = *render_job;
    render_queue.num_jobs++;
}

void sk_render_queue_flush() {
    int width, height;
    sk_render_get_viewport(&width, &height);
    float aspect = height > 0 ? (float)width / (float)height : 1.0f;

    sk_mat4 view_mat = sk_camera_view_mat(&render_queue.camera);
    sk_mat4 projection_mat = sk_camera_projection_mat(&render_queue.camera, aspect);

    for (unsigned int i = 0; i < render_queue.num_jobs; i++) {
        sk_render_job_t* job = &render_queue.render_jobs[i];
        sk_mat4 model_mat = sk_transform_to_mat4(&job->transform);

        sk_bind_shader(job->shader);
        sk_shader_set_mat4(job->shader, "view_mat", &view_mat);
        sk_shader_set_mat4(job->shader, "projection_mat", &projection_mat);
        sk_draw_renderable_model(job->model_id, job->shader, &model_mat);
    }
}
