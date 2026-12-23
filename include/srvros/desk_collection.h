#ifndef SRVROS_DESK_COLLECTION_H
#define SRVROS_DESK_COLLECTION_H
#include <srvros/desk_widgets.h>
#include <srvros/key_event.h>

/* The model is a sequence of fixed-height visual rows. A row is either a
 * full-width header (column zero) or up to columns tiles. get returns zero
 * for a missing tile. Item IDs must be unique; headers are not selectable.
 * Model and callbacks are borrowed. The owner calls refresh after any change. */
struct desk_collection_item { uint64_t id; int header; };
typedef int (*desk_collection_get_fn)(void *, int32_t, int32_t, struct desk_collection_item *);
struct desk_collection_slot {
    struct desk_collection_item item;
    struct desk_rect frame;
    int32_t row, column;
    uint64_t generation;
    int valid;
};
typedef void (*desk_collection_bind_fn)(void *, int32_t, const struct desk_collection_slot *);
typedef void (*desk_collection_draw_fn)(void *, struct desk_canvas *, const struct desk_collection_slot *, int selected, int focused);
struct desk_collection {
    struct desk_rect frame;
    struct desk_collection_slot *slots;
    int32_t capacity, used, rows, columns, row_height, offset;
    uint64_t *selection; int32_t selection_capacity, selection_count;
    uint64_t focus_id, generation; int has_focus, enabled;
    desk_collection_get_fn get; desk_collection_bind_fn bind; void *context;
};
/* Slots and selection are caller-owned. bind is called for every newly bound
 * slot, and for invalidation with valid=0; it must reset all recycled state.
 * Capacity must cover every visible tile, including partial rows. */
void desk_collection_init(struct desk_collection *, struct desk_collection_slot *, int32_t, uint64_t *, int32_t, desk_collection_get_fn, desk_collection_bind_fn, void *);
int desk_collection_configure(struct desk_collection *, struct desk_rect, int32_t rows, int32_t columns, int32_t row_height, int enabled);
/* Rebind after model mutation, including reorder. Selection IDs survive filtering;
 * removed focus falls back to the first selectable item. */
int desk_collection_refresh(struct desk_collection *);
unsigned desk_collection_scroll(struct desk_collection *, int64_t pixels);
int desk_collection_hit(const struct desk_collection *, int32_t x, int32_t y);
int desk_collection_selected(const struct desk_collection *, uint64_t id);
unsigned desk_collection_select(struct desk_collection *, uint64_t id, int toggle);
unsigned desk_collection_focus(struct desk_collection *, uint64_t id);
int desk_collection_forget(struct desk_collection *, uint64_t id);
unsigned desk_collection_key(struct desk_collection *, const struct srv_key_event *);
void desk_collection_draw(struct desk_canvas *, const struct desk_collection *, desk_collection_draw_fn, void *);
#endif
