#include <srvros/desk_pages.h>
#include <assert.h>
#include <string.h>
int main(void) {
    struct desk_pages p,snapshot; struct desk_ui ui[DESK_PAGES_LIMIT+1]; unsigned i;
    for(i=0;i<DESK_PAGES_LIMIT+1;i++) desk_ui_init(&ui[i]);
    assert(desk_pages_init(&p,1,&ui[0]));
    assert(desk_pages_select_tab(&p,42)); assert(desk_pages_select_drawer(&p,99));
    snapshot=p; assert(!desk_pages_back(&p)); assert(!memcmp(&p,&snapshot,sizeof p));
    assert(desk_pages_push(&p,2,&ui[1]));
    assert(desk_pages_select_tab(&p, 77)); assert(desk_pages_select_drawer(&p, 88));
    assert(desk_pages_open_modal(&p,3,&ui[2])); assert(desk_pages_ui(&p)==&ui[2]);
    snapshot=p; assert(!desk_pages_push(&p,4,&ui[3])); assert(!desk_pages_select_tab(&p,3)); assert(!memcmp(&p,&snapshot,sizeof p));
    assert(desk_pages_back(&p)); assert(desk_pages_active(&p)==2); assert(desk_pages_back(&p));
    assert(p.tab==42 && p.drawer==99 && desk_pages_active(&p)==1);
    for(i=1;i<DESK_PAGES_LIMIT;i++) assert(desk_pages_push(&p,i+1,&ui[i]));
    snapshot=p; assert(!desk_pages_push(&p,100,&ui[DESK_PAGES_LIMIT])); assert(!memcmp(&p,&snapshot,sizeof p));
    {
        struct desk_pages nav;
        struct desk_ui base, modal;
        struct desk_button a={0}, b={0}, m={0};
        struct desk_viewport view={0};
        struct desk_widget_event press={.type=DESK_WIDGET_POINTER,.x=5,.y=5,.down=1,.pressed=1};
        struct desk_widget_event release={.type=DESK_WIDGET_POINTER,.x=5,.y=5};
        desk_ui_init(&base); desk_ui_init(&modal);
        desk_button_configure(&a,(struct desk_rect){0,0,20,20},1);
        desk_button_configure(&b,(struct desk_rect){25,0,20,20},1);
        desk_button_configure(&m,(struct desk_rect){0,0,20,20},1);
        assert(!desk_ui_add(&base,10,DESK_CONTROL_BUTTON,&a,"a"));
        assert(!desk_ui_add(&base,11,DESK_CONTROL_BUTTON,&b,"b"));
        assert(!desk_ui_add(&modal,20,DESK_CONTROL_BUTTON,&m,"modal"));
        assert(!desk_viewport_configure(&view,(struct desk_rect){0,0,50,50},50,150,0));
        desk_ui_set_viewport(&base,&view);
        assert(desk_pages_init(&nav,1,&base));
        desk_pages_pointer(&nav,press,0); assert(a.armed && desk_ui_captured(&base));
        assert(desk_pages_open_modal(&nav,2,&modal));
        assert(!a.armed && !desk_ui_captured(&base) && !a.focused);
        assert(!(desk_pages_pointer(&nav,release,0).flags & DESK_WIDGET_ACTIVATED));
        desk_pages_pointer(&nav,press,0);
        assert(desk_pages_pointer(&nav,release,0).id==20);
        assert(!a.armed);
        desk_scrollbar_set(&view.vertical,40);
        assert(desk_pages_close_modal(&nav));
        assert(a.focused && view.vertical.offset==40);
        assert(desk_pages_open_modal(&nav,2,&modal));
        desk_button_configure(&a,a.frame,0);
        assert(desk_pages_close_modal(&nav));
        assert(!a.focused && b.focused && base.controls[base.focus].id==11);
    }
    return 0;
}
