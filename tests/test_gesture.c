#include <srvros/desk_gesture.h>
#include <assert.h>
int main(void) {
    struct desk_gesture g; struct desk_gesture_result r;
    desk_gesture_init(&g);
    desk_gesture_begin(&g,42,100,100,0);
    r=desk_gesture_move(&g,96,101); assert(!(r.flags & DESK_GESTURE_CAPTURE));
    r=desk_gesture_end(&g,96,101); assert((r.flags & DESK_GESTURE_TAP) && r.item_id==42);
    desk_gesture_begin(&g,42,100,100,0);
    r=desk_gesture_move(&g,40,102); assert((r.flags & DESK_GESTURE_CAPTURE) && r.offset==-60);
    r=desk_gesture_end(&g,40,102); assert((r.flags & DESK_GESTURE_REVEAL) && r.offset==-DESK_GESTURE_REVEAL_EXTENT);
    desk_gesture_begin(&g,43,100,100,0); r=desk_gesture_cancel(&g); assert(r.offset==0 && !g.active && !g.revealed);
    desk_gesture_begin(&g,7,0,100,0); r=desk_gesture_move(&g,1,80); assert((r.flags & DESK_GESTURE_SCROLL) && r.scroll_delta==20);
    r=desk_gesture_end(&g,1,70); assert(r.scroll_delta==10 && !(r.flags & DESK_GESTURE_TAP));
    desk_gesture_begin(&g,7,0,0,1); r=desk_gesture_end(&g,0,70); assert(r.flags & DESK_GESTURE_REFRESH);
    assert(!(desk_gesture_key_refresh(&g).flags & DESK_GESTURE_REFRESH));
    desk_gesture_refresh_complete(&g); assert(desk_gesture_key_refresh(&g).flags & DESK_GESTURE_REFRESH);
    desk_gesture_refresh_complete(&g); desk_gesture_begin(&g,7,0,0,1); desk_gesture_move(&g,0,70); desk_gesture_cancel(&g); assert(!g.busy);
    r=desk_gesture_key_reveal(&g,9); assert(r.item_id==9 && r.offset<0); r=desk_gesture_key_reveal(&g,9); assert(r.offset==0);
    desk_gesture_begin(&g,1,100,100,0); desk_gesture_move(&g,50,100);
    r=desk_gesture_begin(&g,2,100,100,0); assert(r.offset==0 && !g.pull);
    desk_gesture_move(&g,50,100); r=desk_gesture_key_reveal(&g,2);
    assert(!g.active && !g.pull && r.offset==-DESK_GESTURE_REVEAL_EXTENT);
    desk_gesture_begin(&g,2,100,100,0); r=desk_gesture_move(&g,100,80);
    assert(!g.revealed && r.offset==0 && (r.flags & DESK_GESTURE_CHANGED));
    desk_gesture_cancel(&g);
    desk_gesture_begin(&g,1,0,100,1); desk_gesture_move(&g,0,170);
    r=desk_gesture_move(&g,0,100); assert(!r.scroll_delta && !g.pull);
    r=desk_gesture_move(&g,0,90); assert(r.scroll_delta==10);
    r=desk_gesture_move(&g,0,120); assert(r.scroll_delta==-10 && g.pull==20);
    r=desk_gesture_end(&g,0,100); assert(!(r.flags & DESK_GESTURE_REFRESH) && !r.scroll_delta);
    desk_gesture_begin(&g,1,0,0,1); desk_gesture_move(&g,0,70);
    desk_gesture_key_reveal(&g,1); assert(!g.pull && !g.active);
    desk_gesture_begin(&g,1,0,0,1); desk_gesture_move(&g,0,70);
    r=desk_gesture_key_refresh(&g);
    assert((r.flags & DESK_GESTURE_REFRESH) && !g.active && !g.pull && !g.revealed && !g.offset);
    r=desk_gesture_end(&g,0,70); assert(!(r.flags & DESK_GESTURE_REFRESH));
    desk_gesture_key_reveal(&g,1); r=desk_gesture_key_refresh(&g);
    assert(!(r.flags & DESK_GESTURE_REFRESH) && (r.flags & DESK_GESTURE_CHANGED) && !g.offset);
    return 0;
}
