#ifndef SK_GAME
#define SK_GAME

#include "fly_camera.h"

#define SK_FOCUS_DISTANCE 3.0f

void game_init();
void game_update(float dt);

sk_fly_camera_t* game_get_camera(void);
/* Move the camera to look at a scene object from SK_FOCUS_DISTANCE units away. */
void game_focus_object(int object_idx);

#endif // SK_GAME
