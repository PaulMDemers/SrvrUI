#ifndef SRVRUI_EXAMPLE_COLLECTIONS_H
#define SRVRUI_EXAMPLE_COLLECTIONS_H
#include <srvros/desk_pages.h>
#include <srvros/desk_repeat.h>

enum { RECORDINGS=10000, VIEW_POOL=48, PICKS=64 };
struct collections {
    struct desk_pages pages;
    struct desk_ui detail;
    struct desk_collection_view view;
    struct desk_collection_slot pool[VIEW_POOL];
    uint64_t selection[PICKS], subset[PICKS];
    struct desk_carousel carousel;
    struct desk_button tools[4], back;
    struct desk_switch options[3];
    struct desk_rect bounds, content;
    const struct desk_theme *theme;
    int grid, reverse, filtered, peak;
    unsigned record, requests, updates;
    unsigned char settings[RECORDINGS];
};
int collections_init(struct collections *,struct desk_ui *,const struct desk_theme *);
int collections_layout(struct collections *,int width,int height);
int collections_action(struct collections *,struct desk_action,int escape);
void collections_finish_refresh(struct collections *,int cancel);
void collections_draw(struct collections *,struct desk_canvas *);
#endif
