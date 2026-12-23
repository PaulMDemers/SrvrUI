#ifndef SRVRUI_SDL3_CHROME_H
#define SRVRUI_SDL3_CHROME_H
#include "srvrui_sdl3.h"

/* Opt-in client decorations. The owner draws its own header and controls,
 * and retains window/events. Use a zeroed object at a stable address.
 * Attach only to a decorated, resizable, windowed SDL window with no other
 * hit-test callback. Detach before destroying the host or window. */
struct srvrui_sdl3_chrome {
    struct srvrui_sdl3 *host;
    struct desk_rect drag, exclude;
};
enum srvrui_window_command { SRVRUI_MINIMIZE, SRVRUI_TOGGLE_MAXIMIZE, SRVRUI_CLOSE };
/* Returns 1 if active, 0 to keep native decorations. */
int srvrui_sdl3_chrome_attach(struct srvrui_sdl3_chrome *,struct srvrui_sdl3 *);
/* Specify logical canvas rectangles after each layout. Exclude interactive
 * content from the drag region. A five-pixel resize edge takes precedence. */
void srvrui_sdl3_chrome_layout(struct srvrui_sdl3_chrome *,struct desk_rect drag,struct desk_rect exclude);
SDL_HitTestResult srvrui_sdl3_chrome_hit(const struct srvrui_sdl3_chrome *,int x,int y);
/* Returns host action flags. The caller handles SRVRUI_SDL3_QUIT. */
unsigned srvrui_sdl3_chrome_command(struct srvrui_sdl3_chrome *,enum srvrui_window_command);
void srvrui_sdl3_chrome_detach(struct srvrui_sdl3_chrome *);
#endif
