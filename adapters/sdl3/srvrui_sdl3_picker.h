#ifndef SRVRUI_SDL3_PICKER_H
#define SRVRUI_SDL3_PICKER_H
#include <SDL3/SDL.h>
#include <stddef.h>

typedef enum srvrui_picker_status {
    SRVRUI_PICKER_IDLE, SRVRUI_PICKER_PENDING, SRVRUI_PICKER_SUCCESS,
    SRVRUI_PICKER_CANCELLED, SRVRUI_PICKER_ERROR, SRVRUI_PICKER_UNAVAILABLE
} srvrui_picker_status;
/* A backend returning true must invoke callback exactly once, possibly inline or
   on another thread. Returning false means it will never invoke callback. */
typedef bool (*srvrui_picker_backend)(SDL_DialogFileCallback callback, void *userdata,
                                      SDL_Window *window, void *backend_data);
/* Initialize before use; all owner operations run on the main thread.
   Do not copy an initialized picker. */
typedef struct srvrui_sdl3_picker { struct srvrui_picker_request *request; } srvrui_sdl3_picker;
void srvrui_sdl3_picker_init(srvrui_sdl3_picker *picker);
/* Main thread only. NULL backend selects SDL's native dialog. */
srvrui_picker_status srvrui_sdl3_picker_start(srvrui_sdl3_picker *picker, SDL_Window *window,
                                               srvrui_picker_backend backend, void *backend_data);
/* Success copies the owned path to buffer. Too small a buffer yields ERROR. */
srvrui_picker_status srvrui_sdl3_picker_poll(srvrui_sdl3_picker *picker, char *path, size_t capacity);
/* Cancellation detaches the result; it does not dismiss the native dialog.
   Keep SDL alive and pump events until its callback completes, including after
   teardown. A backend must eventually complete each accepted request. */
void srvrui_sdl3_picker_cancel(srvrui_sdl3_picker *picker);
void srvrui_sdl3_picker_destroy(srvrui_sdl3_picker *picker);
#endif
