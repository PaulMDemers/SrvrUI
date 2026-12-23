#include "srvrui_sdl3_picker.h"
#include <string.h>

struct srvrui_picker_request {
    SDL_Mutex *mutex;
    int refs;
    srvrui_picker_status status;
    char *path;
};
static void release(struct srvrui_picker_request *r) {
    bool last;
    SDL_LockMutex(r->mutex);
    last = --r->refs == 0;
    SDL_UnlockMutex(r->mutex);
    if (last) { SDL_DestroyMutex(r->mutex); SDL_free(r->path); SDL_free(r); }
}
static void SDLCALL completed(void *userdata, const char * const *files, int filter) {
    struct srvrui_picker_request *r = userdata;
    char *copy = NULL;
    srvrui_picker_status status;
    (void)filter;
    if (!files) status = SRVRUI_PICKER_ERROR;
    else if (!files[0] || !files[0][0]) status = SRVRUI_PICKER_CANCELLED;
    else { copy = SDL_strdup(files[0]); status = copy ? SRVRUI_PICKER_SUCCESS : SRVRUI_PICKER_ERROR; }
    SDL_LockMutex(r->mutex);
    r->path = copy;
    r->status = status;
    SDL_UnlockMutex(r->mutex);
    release(r);
}
static bool native_backend(SDL_DialogFileCallback callback, void *userdata, SDL_Window *window, void *data) {
#ifdef SRVRUI_NO_DIALOG
    (void)callback; (void)userdata; (void)window; (void)data;
    return false;
#else
    static const SDL_DialogFileFilter filters[] = {{"BMP images", "bmp"}};
    (void)data;
    SDL_ShowOpenFileDialog(callback, userdata, window, filters, 1, NULL, false);
    return true;
#endif
}
void srvrui_sdl3_picker_init(srvrui_sdl3_picker *p) { p->request = NULL; }
void srvrui_sdl3_picker_cancel(srvrui_sdl3_picker *p) {
    struct srvrui_picker_request *r = p->request;
    p->request = NULL;
    if (r) release(r);
}
void srvrui_sdl3_picker_destroy(srvrui_sdl3_picker *p) { srvrui_sdl3_picker_cancel(p); }
srvrui_picker_status srvrui_sdl3_picker_start(srvrui_sdl3_picker *p, SDL_Window *window,
                                               srvrui_picker_backend backend, void *data) {
    struct srvrui_picker_request *r;
    if (p->request) return SRVRUI_PICKER_PENDING;
    r = SDL_calloc(1, sizeof(*r));
    if (!r) return SRVRUI_PICKER_ERROR;
    r->mutex = SDL_CreateMutex();
    if (!r->mutex) { SDL_free(r); return SRVRUI_PICKER_ERROR; }
    r->refs = 2; r->status = SRVRUI_PICKER_PENDING; p->request = r;
    if (!(backend ? backend : native_backend)(completed, r, window, data)) {
        p->request = NULL; release(r); release(r); return SRVRUI_PICKER_UNAVAILABLE;
    }
    return SRVRUI_PICKER_PENDING;
}
srvrui_picker_status srvrui_sdl3_picker_poll(srvrui_sdl3_picker *p, char *path, size_t capacity) {
    struct srvrui_picker_request *r = p->request;
    srvrui_picker_status status;
    if (!r) return SRVRUI_PICKER_IDLE;
    SDL_LockMutex(r->mutex);
    status = r->status;
    if (status == SRVRUI_PICKER_SUCCESS) {
        size_t n = strlen(r->path) + 1;
        if (!path || capacity < n) status = SRVRUI_PICKER_ERROR;
        else memcpy(path, r->path, n);
    }
    SDL_UnlockMutex(r->mutex);
    if (status != SRVRUI_PICKER_PENDING) srvrui_sdl3_picker_cancel(p);
    return status;
}
