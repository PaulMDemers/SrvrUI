#ifndef SRVROS_DESK_REPEAT_H
#define SRVROS_DESK_REPEAT_H
#include <srvros/desk_layout.h>
typedef void (*desk_repeat_frame_builder)(size_t index, struct desk_rect frame, void *context);
/* Scratch and frames each provide capacity slots. Builder runs only after a
 * successful layout, once per item. No storage is retained. */
int desk_repeat_stack(struct desk_rect bounds, struct desk_stack stack,
                      struct desk_layout_item item, size_t count,
                      struct desk_layout_item *scratch, struct desk_rect *frames,
                      size_t capacity, desk_repeat_frame_builder builder, void *context);
#endif
