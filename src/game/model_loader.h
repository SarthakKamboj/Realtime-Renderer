#ifndef SK_MODEL_LOADER
#define SK_MODEL_LOADER

/* Loads model files and adds them to the scene as objects. */

#define SK_MODEL_PATH_MAX 4096

typedef struct sk_model_loader_t {
    int object_idx;                         /* most recently loaded object */
    char pending_path[SK_MODEL_PATH_MAX];   /* set by model_loader_request() */
    int has_pending;
} sk_model_loader_t;

void model_loader_init(void);
void model_loader_update(void);

/* Loads `path` now and adds it to the scene. */
void model_loader_load(const char* path);
/* Queues `path` to be loaded on the next model_loader_update(). The path is copied. */
void model_loader_request(const char* path);

#endif // SK_MODEL_LOADER
