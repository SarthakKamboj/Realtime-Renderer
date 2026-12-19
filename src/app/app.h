#ifndef SK_APP
#define SK_APP

#include <SDL3/SDL.h>

typedef struct sk_app_t {
    SDL_Window* window;
    SDL_GLContext gl_context;
    bool running;
	float delta_time;
} sk_app_t;

/* Runs the whole app: init, main loop, shutdown. Returns 0 on success. */
int  sk_app_run(sk_app_t* app);

void sk_app_init(sk_app_t* app);
void sk_app_run_loop(sk_app_t* app);
void sk_app_poll_events(sk_app_t* app);
void sk_app_shutdown(sk_app_t* app);

#endif // SK_APP
