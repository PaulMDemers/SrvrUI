#include "srvrui_sdl3_picker.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

typedef struct fixture { SDL_DialogFileCallback callback; void *userdata; bool available; } fixture;
static bool backend(SDL_DialogFileCallback callback, void *userdata, SDL_Window *window, void *data) {
    fixture *f = data; (void)window;
    if (!f->available) return false;
    f->callback = callback; f->userdata = userdata; return true;
}
static bool inline_backend(SDL_DialogFileCallback cb, void *u, SDL_Window *w, void *d) {
    const char *files[] = {"inline.bmp", NULL};
    (void)w; (void)d; cb(u, files, 0); return true;
}
static int SDLCALL thread_complete(void *data) {
    fixture *f = data;
    const char *files[] = {"thread.bmp", NULL};
    f->callback(f->userdata, files, 0); return 0;
}
static int native_test(void) {
    SDL_Window *window;
    srvrui_sdl3_picker p;
    srvrui_picker_status status;
    char path[4096];
    Uint64 deadline;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    window = SDL_CreateWindow("Picker native test", 400, 200, 0);
    if (!window) { SDL_Quit(); return 1; }
    srvrui_sdl3_picker_init(&p);
    status = srvrui_sdl3_picker_start(&p, window, NULL, NULL);
    deadline = SDL_GetTicks() + 120000;
    while (status == SRVRUI_PICKER_PENDING && SDL_GetTicks() < deadline) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) { }
        status = srvrui_sdl3_picker_poll(&p, path, sizeof path);
        SDL_Delay(10);
    }
    if (status == SRVRUI_PICKER_SUCCESS) {
        SDL_Surface *surface = SDL_LoadBMP(path);
        printf("SUCCESS; BMP load %s\n", surface ? "succeeded" : "failed");
        if (surface) SDL_DestroySurface(surface);
        else status = SRVRUI_PICKER_ERROR;
    } else if (status == SRVRUI_PICKER_CANCELLED) puts("CANCELLED");
    else if (status == SRVRUI_PICKER_UNAVAILABLE) puts("UNAVAILABLE");
    else if (status == SRVRUI_PICKER_PENDING) puts("TIMEOUT: dialog remains pending; exiting process");
    else puts("ERROR");
    srvrui_sdl3_picker_destroy(&p);
    /* On timeout process exit owns cleanup: SDL_Quit while dialog callback is
       outstanding is unsafe. Normal completions permit orderly shutdown. */
    if (status != SRVRUI_PICKER_PENDING) { SDL_DestroyWindow(window); SDL_Quit(); }
    return status == SRVRUI_PICKER_SUCCESS || status == SRVRUI_PICKER_CANCELLED ? 0 : 1;
}
int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--native")) return native_test();
    srvrui_sdl3_picker p;
    fixture f = {0};
    char path[128], source[] = "example.bmp";
    const char *files[] = {source, NULL}, *empty[] = {NULL}, *empty_path[] = {"", NULL};
    srvrui_sdl3_picker_init(&p);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_IDLE);
#ifdef SRVRUI_NO_DIALOG
    assert(srvrui_sdl3_picker_start(&p, NULL, NULL, NULL) == SRVRUI_PICKER_UNAVAILABLE);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_IDLE);
#endif
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_UNAVAILABLE);
    f.available = true;
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_PENDING);
    f.callback(f.userdata, files, 0); source[0] = 'X';
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_SUCCESS);
    assert(!strcmp(path, "example.bmp"));
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    f.callback(f.userdata, empty, 0);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_CANCELLED);
    assert(!strcmp(path, "example.bmp"));
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    f.callback(f.userdata, empty_path, 0);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_CANCELLED);
    assert(!strcmp(path, "example.bmp"));
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    f.callback(f.userdata, NULL, 0);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_ERROR);
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    f.callback(f.userdata, files, 0);
    assert(srvrui_sdl3_picker_poll(&p, path, 1) == SRVRUI_PICKER_ERROR);
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    srvrui_sdl3_picker_cancel(&p); f.callback(f.userdata, files, 0);
    assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
    srvrui_sdl3_picker_destroy(&p); f.callback(f.userdata, empty, 0);
    assert(srvrui_sdl3_picker_start(&p, NULL, inline_backend, NULL) == SRVRUI_PICKER_PENDING);
    assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_SUCCESS);
    assert(!strcmp(path, "inline.bmp"));
    for (int i = 0; i < 100; ++i) {
        SDL_Thread *thread;
        assert(srvrui_sdl3_picker_start(&p, NULL, backend, &f) == SRVRUI_PICKER_PENDING);
        thread = SDL_CreateThread(thread_complete, "picker test", &f);
        assert(thread);
        if (i & 1) srvrui_sdl3_picker_cancel(&p);
        else srvrui_sdl3_picker_destroy(&p);
        SDL_WaitThread(thread, NULL);
        assert(srvrui_sdl3_picker_poll(&p, path, sizeof path) == SRVRUI_PICKER_IDLE);
    }
    return 0;
}
