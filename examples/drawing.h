#ifndef SRVRUI_EXAMPLE_DRAWING_H
#define SRVRUI_EXAMPLE_DRAWING_H
#include <srvros/desk_graphics.h>
#include <srvros/desk_vector.h>
#include <srvros/desk_ui.h>
#include "srvrui_sdl3_image.h"
#include "srvrui_sdl3_chrome.h"

enum { DRAWING_IMAGE=1, DRAWING_ROUTE, DRAWING_OPEN, DRAWING_MIN, DRAWING_MAX, DRAWING_CLOSE };
extern const struct desk_point drawing_start;
struct drawing {
    struct desk_graphics map;
    struct desk_vector_slot slots[512];
    struct desk_damage damage;
    struct desk_image image;
    struct srvrui_sdl3_image source;
    struct desk_button tools[4];
    struct desk_button open, window[3];
    struct srvrui_sdl3_chrome chrome;
    int choosing, picker_failed;
    struct desk_check route;
    struct desk_point waypoint;
    struct desk_rect bounds;
    int load_failed, failed;
};
void landscape_draw(struct desk_canvas *);
int drawing_init(struct drawing *,struct desk_ui *,struct srvrui_sdl3 *,int titlebar);
int drawing_layout(struct drawing *,struct desk_ui *,int width,int height);
void drawing_action(struct drawing *,struct desk_action);
void drawing_move(struct drawing *,struct desk_point);
void drawing_draw(struct drawing *,struct desk_canvas *,const struct desk_ui *,const struct desk_theme *);
#endif
