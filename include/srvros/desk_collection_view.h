#ifndef SRVROS_DESK_COLLECTION_VIEW_H
#define SRVROS_DESK_COLLECTION_VIEW_H
#include <srvros/desk_collection.h>
#include <srvros/desk_gesture.h>

/* Register the view as DESK_CONTROL_COLLECTION. Initialize its collection first.
 * draw uses the collection context. action_label is borrowed, NULL disables
 * reveal. Refresh is opt-in. Complete or cancel a request with
 * desk_gesture_refresh_complete(&view.gesture) after processing it. */
#define DESK_COLLECTION_ACTION  (1u << 19)
#define DESK_COLLECTION_REFRESH (1u << 20)
struct desk_collection_view {
    struct desk_collection collection;
    struct desk_gesture gesture;
    struct desk_rect frame;
    struct desk_scrollbar bar;
    desk_collection_draw_fn draw;
    const char *action_label;
    int refresh_enabled, multiple, focused;
    uint64_t action_id; /* Model ID for DESK_COLLECTION_ACTION or ACTIVATED. */
    uint64_t generation;
    int captured, on_item, on_action;
};
/* Start with a zeroed view. Call after changing model or geometry.
 * The outer frame reserves a border and a vertical scrollbar. */
int desk_collection_view_configure(struct desk_collection_view *,struct desk_rect,
                                   int32_t rows,int32_t columns,int32_t height,int enabled);
unsigned desk_collection_view_event(struct desk_collection_view *,struct desk_widget_event);
unsigned desk_collection_view_scroll(struct desk_collection_view *,int32_t delta);
unsigned desk_collection_view_key(struct desk_collection_view *,const struct srv_key_event *);
void desk_collection_view_draw(struct desk_canvas *,const struct desk_collection_view *,const struct desk_theme *);
#endif
