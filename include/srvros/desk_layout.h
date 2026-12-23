#ifndef SRVROS_DESK_LAYOUT_H
#define SRVROS_DESK_LAYOUT_H
#include <srvros/desk_widgets.h>

enum desk_layout_result {
    DESK_LAYOUT_OK = 0, DESK_LAYOUT_INVALID = -1, DESK_LAYOUT_NO_SPACE = -2
};
enum desk_axis { DESK_HORIZONTAL, DESK_VERTICAL };
enum desk_align { DESK_STRETCH, DESK_START, DESK_CENTER, DESK_END };

struct desk_stack {
    enum desk_axis axis;
    int32_t padding, gap; /* Uniform inner padding, gap between visible items. */
};
struct desk_layout_item {
    /* A minimum alone gives a fixed size. Extra space goes toward preferred
     * sizes first, then to positive weights. Zero preference uses the minimum. */
    int32_t minimum, preferred, weight;
    int32_t cross_minimum, cross_preferred;
    enum desk_align align;
    int collapsed;
};

/* Pure logical geometry. Pass a child frame as bounds to nest another stack.
 * Items and frames are separate arrays with one slot per item. A collapsed
 * slot receives a zero rectangle. For count zero both arrays may be NULL.
 * Sizes and weights are nonnegative. Total preferred increases and total
 * weights must each fit uint32_t. All failures leave frames untouched.
 * NO_SPACE means the padding, gaps or minima require a larger rectangle. */
int desk_stack_layout(struct desk_rect bounds, struct desk_stack stack,
                      const struct desk_layout_item *items, size_t count,
                      struct desk_rect *frames, size_t capacity);

/* A panel owns no controls. Keep interactive children inside content because
 * clipping affects painting only. Use the body font's line_height for a full
 * caption line, a custom height for a compact title, or zero for no caption.
 * A border reserves one pixel in addition to inset. Failure preserves panel. */
struct desk_panel {
    struct desk_rect frame, caption, content;
    int bordered;
};
int desk_panel_configure(struct desk_panel *panel, struct desk_rect frame,
                         int32_t caption_height, int32_t inset, int bordered);
void desk_panel_draw(struct desk_canvas *canvas, const struct desk_panel *panel,
                     const char *title, const struct desk_theme *theme);
/* For custom painting, restore the returned clip with desk_clip after drawing.
 * Widgets whose frames equal content already clip their own drawing. */
struct desk_rect desk_panel_clip(struct desk_canvas *canvas, const struct desk_panel *panel);
#endif
