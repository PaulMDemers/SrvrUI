#include "enable_assertions.h"
#include <assert.h>
#include <stdint.h>
#include <srvros/desk_choices.h>
#include <srvros/desk_ui.h>

static void routed(void) {
    struct desk_check c[3]={0};
    struct desk_radio_group g={0};
    struct desk_ui ui;
    struct desk_action a;
    struct desk_widget_event p={.type=DESK_WIDGET_POINTER,.x=35,.y=5,.down=1,.pressed=1};
    struct srv_key_event key={.usage=SRV_KEY_ENTER,.flags=SRV_KEY_DOWN_EVENT};
    for (int i=0;i<3;i++) desk_check_configure(&c[i],(struct desk_rect){i*30,0,25,25},i!=2,i==0,1);
    assert(!desk_radio_group_init(&g,c,3,0));
    desk_ui_init(&ui);
    for (int i=0;i<3;i++) assert(!desk_ui_add(&ui,(unsigned)i+1,DESK_CONTROL_CHECK,&c[i],NULL));
    desk_ui_layout_changed(&ui);
    desk_ui_pointer(&ui,p,0); p.down=p.pressed=0;
    a=desk_ui_pointer(&ui,p,1);
    assert(a.id==2 && (a.flags&DESK_WIDGET_CHANGED));
    assert(desk_radio_group_set(&g,1)&DESK_WIDGET_CHANGED);
    assert(g.selected==1 && !c[0].checked && c[1].checked);
    a=desk_ui_key(&ui,&key);
    assert(a.id==2 && (a.flags&DESK_WIDGET_ACTIVATED) && !(a.flags&DESK_WIDGET_CHANGED));
    p.x=65;p.down=p.pressed=1;desk_ui_pointer(&ui,p,2);
    p.down=p.pressed=0;a=desk_ui_pointer(&ui,p,3);
    assert(!(a.flags&DESK_WIDGET_ACTIVATED) && g.selected==1 && !c[2].checked);
    /* Tab skips the disabled peer and leaves the group's selection intact. */
    desk_ui_focus(&ui,2);
    key.usage=SRV_KEY_TAB;
    desk_ui_key(&ui,&key);
    assert(ui.controls[ui.focus].id==1 && g.selected==1 && !c[2].checked);
    key.usage=SRV_KEY_ENTER;
    desk_ui_focus(&ui,1);a=desk_ui_key(&ui,&key);
    assert(a.id==1 && (a.flags&DESK_WIDGET_CHANGED));
    assert(desk_radio_group_set(&g,0)&DESK_WIDGET_CHANGED);
    assert(c[0].checked && !c[1].checked && g.selected==0);
}

int main(void) {
    struct desk_check c[3]={0};
    struct desk_radio_group g={0};
    struct desk_widget_event e={0};
    unsigned flags;
    for (int i=0;i<3;i++) desk_check_configure(&c[i],(struct desk_rect){i*30,0,25,25},i!=1,i==1,1);
    assert(desk_radio_group_init(&g,c,3,1)==0);
    e.type=DESK_WIDGET_FOCUS_IN; desk_radio_group_event(&g,0,e);
    e.type=DESK_WIDGET_ACTIVATE; flags=desk_radio_group_event(&g,0,e);
    assert((flags&DESK_WIDGET_CHANGED) && g.selected==0 && c[0].checked && !c[1].checked);
    flags=desk_radio_group_event(&g,0,e); assert(!(flags&DESK_WIDGET_CHANGED));
    e.type=DESK_WIDGET_POINTER; e.x=65; e.y=5; e.down=1; e.pressed=1;
    desk_radio_group_event(&g,2,e);
    e.type=DESK_WIDGET_CANCEL; desk_radio_group_event(&g,2,e);
    e.type=DESK_WIDGET_POINTER; e.down=0; e.pressed=0;
    assert(!(desk_radio_group_event(&g,2,e)&DESK_WIDGET_ACTIVATED));
    assert(g.selected==0);
    e.down=1; e.pressed=1; desk_radio_group_event(&g,2,e);
    e.down=0; e.pressed=0; flags=desk_radio_group_event(&g,2,e);
    assert((flags&DESK_WIDGET_CHANGED) && g.selected==2 && !c[0].checked);
    assert(desk_radio_group_set(&g,SIZE_MAX)&DESK_WIDGET_CHANGED);
    assert(!c[0].checked && !c[1].checked && !c[2].checked);
    assert(desk_radio_group_init(&g,c,3,3)==-1 && g.selected==SIZE_MAX);
    routed();
    return 0;
}
