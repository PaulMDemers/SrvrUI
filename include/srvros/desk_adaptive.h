#ifndef SRVROS_DESK_ADAPTIVE_H
#define SRVROS_DESK_ADAPTIVE_H
#include <srvros/desk_layout.h>

/* Equal panes, horizontal at and above breakpoint. */
int desk_two_pane_layout(struct desk_rect bounds, int32_t breakpoint,
                         int32_t horizontal_gap, int32_t vertical_gap,
                         struct desk_rect frames[2]);

/* A row wraps before an item whose minimum and gap do not fit. Preferred
 * widths shrink toward minima or grow by weight. Each row has fixed height.
 * Main-axis alignment positions each row within bounds. STRETCH distributes
 * unused width equally when no item has a grow weight. Failure preserves frames. */
struct desk_action_item { int32_t minimum, preferred, grow; };
int desk_action_rows(struct desk_rect bounds, int32_t gap, int32_t row_gap,
                     int32_t row_height, enum desk_align alignment,
                     const struct desk_action_item *items, size_t count,
                     struct desk_rect *frames, size_t capacity);

/* Each component is either absolute pixels or a fraction of the corresponding
 * bounds dimension, represented by numerator / denominator; denominator zero means absolute pixels.
 * Size numerators must be nonnegative. Coordinates are
 * offsets from bounds origin. Overlay may extend outside bounds. */
struct desk_overlay_value { int32_t numerator, denominator; };
int desk_overlay_layout(struct desk_rect bounds, struct desk_overlay_value x,
                        struct desk_overlay_value y, struct desk_overlay_value w,
                        struct desk_overlay_value h, struct desk_rect *frame);
#endif
