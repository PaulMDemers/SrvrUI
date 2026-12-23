#include <srvros/desk_repeat.h>
int desk_repeat_stack(struct desk_rect bounds, struct desk_stack stack,
                      struct desk_layout_item item, size_t count,
                      struct desk_layout_item *scratch, struct desk_rect *frames,
                      size_t capacity, desk_repeat_frame_builder builder, void *context) {
    if (count > capacity || (count && (!scratch || !frames || !builder)))
        return DESK_LAYOUT_INVALID;
    for (size_t i = 0; i < count; ++i) scratch[i] = item;
    int result = desk_stack_layout(bounds, stack, scratch, count, frames, capacity);
    if (result != DESK_LAYOUT_OK) return result;
    for (size_t i = 0; i < count; ++i) builder(i, frames[i], context);
    return result;
}
