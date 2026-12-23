#ifndef SRVROS_DESK_CHOICES_H
#define SRVROS_DESK_CHOICES_H

#include <stddef.h>
#include <stdint.h>
#include <srvros/desk_widgets.h>

/* Borrowed contiguous radio checks. Configure each as a radio before use.
 * SIZE_MAX denotes no selection. The caller owns both group and checks and
 * must keep their addresses and count stable while dispatching events. */
struct desk_radio_group { struct desk_check *items; size_t count, selected; };

/* Normalize all checks to the supplied selection, including disabled peers.
 * Returns -1 without changes for an invalid selection or storage. */
int desk_radio_group_init(struct desk_radio_group *group, struct desk_check *items,
                          size_t count, size_t selected);
/* Programmatic selection may select a disabled item or clear the group.
 * Returns widget change/redraw flags, or zero for an invalid index. When using
 * desk_ui, register the individual checks and call this with the corresponding
 * index when its routed action reports CHANGED. Do not dispatch that event a
 * second time through desk_radio_group_event. */
unsigned desk_radio_group_set(struct desk_radio_group *group, size_t selected);
/* Dispatch to the indexed check. ACTIVATE requires focus, as with desk_check.
 * A committed change clears all peers and reports CHANGED once. */
unsigned desk_radio_group_event(struct desk_radio_group *group, size_t index,
                                struct desk_widget_event event);
#endif
