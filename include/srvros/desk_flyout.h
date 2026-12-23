#ifndef SRVROS_DESK_FLYOUT_H
#define SRVROS_DESK_FLYOUT_H
#include <srvros/desk_popup.h>
#define DESK_FLYOUT_DEPTH 4
#define DESK_FLYOUT_SUBMENUS 128
/* Definitions and their items remain caller-owned and must outlive an open flyout.
 * Parent IDs identify commands globally and must be unique among definitions.
 * Cycles and paths deeper than DESK_FLYOUT_DEPTH are rejected. Route all input
 * exclusively while active, including release after an outside press. */
struct desk_flyout_submenu { uint32_t parent_id; const struct desk_menu_item *items; unsigned count; };
struct desk_flyout {
    struct desk_popup levels[DESK_FLYOUT_DEPTH];
    const struct desk_flyout_submenu *submenus;
    unsigned submenu_count, depth;
    int swallow_release;
};
void desk_flyout_init(struct desk_flyout *flyout);
int desk_flyout_open(struct desk_flyout *flyout,const struct desk_menu_item *items,unsigned count,
    const struct desk_flyout_submenu *submenus,unsigned submenu_count,int x,int y,
    struct desk_rect bounds,const struct desk_font *font,int keyboard);
int desk_flyout_active(const struct desk_flyout *flyout);
void desk_flyout_cancel(struct desk_flyout *flyout);
struct desk_menu_result desk_flyout_pointer(struct desk_flyout *flyout,struct desk_widget_event event);
struct desk_menu_result desk_flyout_key(struct desk_flyout *flyout,const struct srv_key_event *key);
struct desk_menu_result desk_flyout_scroll(struct desk_flyout *flyout,int64_t delta);
void desk_flyout_draw(struct desk_canvas *canvas,const struct desk_flyout *flyout,const struct desk_theme *theme);
#endif
