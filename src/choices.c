#include <srvros/desk_choices.h>
#include <stdint.h>

static void set_checks(struct desk_radio_group *g, size_t selected) {
    size_t i;
    for (i=0;i<g->count;i++) {
        struct desk_check *c=&g->items[i];
        desk_check_configure(c,c->button.frame,c->button.enabled,i==selected,1);
    }
    g->selected=selected;
}
int desk_radio_group_init(struct desk_radio_group *g, struct desk_check *items,
                          size_t count, size_t selected) {
    if (!g || (count && !items) || (selected!=SIZE_MAX && selected>=count)) return -1;
    g->items=items; g->count=count; g->selected=SIZE_MAX;
    set_checks(g,selected);
    return 0;
}
unsigned desk_radio_group_set(struct desk_radio_group *g, size_t selected) {
    if (!g || (selected!=SIZE_MAX && selected>=g->count) || selected==g->selected) return 0;
    set_checks(g,selected);
    return DESK_WIDGET_CHANGED|DESK_WIDGET_REDRAW;
}
unsigned desk_radio_group_event(struct desk_radio_group *g, size_t index,
                                struct desk_widget_event event) {
    unsigned flags;
    if (!g || index>=g->count) return 0;
    flags=desk_check_event(&g->items[index],event);
    if (flags&DESK_WIDGET_ACTIVATED) {
        if (index!=g->selected) {
            set_checks(g,index);
            flags|=DESK_WIDGET_CHANGED|DESK_WIDGET_REDRAW;
        } else flags &= ~DESK_WIDGET_CHANGED;
    }
    return flags;
}
