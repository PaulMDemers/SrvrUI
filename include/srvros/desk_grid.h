#ifndef SRVROS_DESK_GRID_H
#define SRVROS_DESK_GRID_H
#include <srvros/desk_layout.h>
#include <srvros/desk_flow.h>

#define DESK_GRID_MAX_TRACKS 32

enum desk_grid_track_kind { DESK_GRID_FIXED, DESK_GRID_AUTO, DESK_GRID_WEIGHT };
/* FIXED value is pixels, WEIGHT value is a positive share; AUTO value is ignored. */
struct desk_grid_track { enum desk_grid_track_kind kind; int32_t value; };
struct desk_grid_item {
    size_t column, row, column_span, row_span;
    int32_t preferred_width, preferred_height;
    /* Optional borrowed wrapped text, measured once after columns are solved; preferred_height is a minimum. */
    const char *text;
    const struct desk_font *font;
    int max_lines;
};
/* Auto tracks accommodate intrinsic sizes. Spanning deficits go to auto
 * tracks, then weighted tracks. Weighted tracks divide remaining space.
 * Rows may exceed bounds.h so used_height can size a scrollable document.
 * Failures leave frames and used_height untouched. */
int desk_grid_layout(struct desk_rect bounds,
    const struct desk_grid_track *columns, size_t column_count,
    const struct desk_grid_track *rows, size_t row_count,
    int32_t column_gap, int32_t row_gap,
    const struct desk_grid_item *items, size_t count,
    struct desk_rect *frames, size_t capacity, int32_t *used_height);
#endif
