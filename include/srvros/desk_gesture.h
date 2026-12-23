#ifndef SRVROS_DESK_GESTURE_H
#define SRVROS_DESK_GESTURE_H
#include <stdint.h>

/* Caller owns state. IDs are opaque, including zero. All coordinates are logical. */
#define DESK_GESTURE_REVEAL_EXTENT 80
#define DESK_GESTURE_REFRESH_THRESHOLD 64

/* offset is nonpositive; scroll_delta is positive when content scrolls down.
 * CAPTURE in a move result means direction resolved and capture acquired.
 * Call refresh_complete after either completion or application cancellation. */
enum desk_gesture_flags {
    DESK_GESTURE_TAP = 1,
    DESK_GESTURE_SCROLL = 2,
    DESK_GESTURE_REVEAL = 4,
    DESK_GESTURE_REFRESH = 8,
    DESK_GESTURE_CAPTURE = 16,
    DESK_GESTURE_CHANGED = 32
};
struct desk_gesture_result {
    unsigned flags;
    uint64_t item_id;
    int32_t scroll_delta, offset;
};
struct desk_gesture {
    uint64_t item_id, revealed_id;
    int32_t start_x, start_y, last_y, offset, base_offset, pull;
    int active, mode, revealed, busy, at_top;
};
void desk_gesture_init(struct desk_gesture *g);
/* Begin only on a valid item; at_top indicates scroll position at the top. */
struct desk_gesture_result desk_gesture_begin(struct desk_gesture *g, uint64_t id,
                                              int32_t x, int32_t y, int at_top);
struct desk_gesture_result desk_gesture_move(struct desk_gesture *g, int32_t x, int32_t y);
struct desk_gesture_result desk_gesture_end(struct desk_gesture *g, int32_t x, int32_t y);
/* Cancel on focus loss, rebind or removed item. Closes any reveal. */
struct desk_gesture_result desk_gesture_cancel(struct desk_gesture *g);
/* Keyboard equivalents: reveal/close selected item, request refresh if idle.
 * Refresh interrupts any active gesture and closes a reveal, even when busy. */
struct desk_gesture_result desk_gesture_key_reveal(struct desk_gesture *g, uint64_t id);
struct desk_gesture_result desk_gesture_key_refresh(struct desk_gesture *g);
void desk_gesture_refresh_complete(struct desk_gesture *g);
#endif
