#ifndef SRVRUI_SDL3_ACCESS_H
#define SRVRUI_SDL3_ACCESS_H
#include <srvros/desk_semantics.h>
#include <SDL3/SDL_video.h>
/* Optional focus announcements only; this does not expose an accessibility tree.
 * Calls, including teardown, must occur on the initializing thread. Callback text
 * is borrowed for the duration of the call. Initialize once, then destroy. */
typedef int (*srvrui_access_announce_fn)(void *context, const char *utf8);
struct srvrui_sdl3_access {
    srvrui_access_announce_fn announce;
    void *context;
    void *native_voice;
    void *native_properties;
    void *native_window;
    int com_initialized;
};
/* Returns nonzero when the requested provider is available. Passing NULL selects
 * the optional Windows SAPI speech provider; other hosts report unavailable.
 * Define SRVRUI_NO_SPEECH when compiling the adapter to disable SAPI. */
int srvrui_sdl3_access_init(struct srvrui_sdl3_access *, srvrui_access_announce_fn, void *);
/* Alternative MSAA window-description provider; destroy before the window.
 * This annotates the client object, not a tree of controls. */
int srvrui_sdl3_access_window(struct srvrui_sdl3_access *, SDL_Window *);
void srvrui_sdl3_access_clear(struct srvrui_sdl3_access *);
int srvrui_sdl3_access_available(const struct srvrui_sdl3_access *);
/* Only focused snapshots are announced; edit contents are never spoken. Returns nonzero if accepted. */
int srvrui_sdl3_access_focus(struct srvrui_sdl3_access *, const struct desk_semantics *);
void srvrui_sdl3_access_destroy(struct srvrui_sdl3_access *);
#endif
