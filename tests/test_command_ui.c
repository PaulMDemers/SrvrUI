#include <srvros/desk_ui.h>
#include <srvros/desk_flyout.h>
#include <assert.h>
#include <string.h>

static const struct desk_menu_item choices[]={
    {.id=101,.label="First"}, {.id=102,.label="Second"},
    {.id=103,.label="Third"}, {.id=104,.label="Fourth"}
};
static uint32_t routed[240*150], expected[240*150];
static void open_flyout(struct desk_flyout *f,int keyboard) {
    assert(!desk_flyout_open(f,choices,4,0,0,40,30,
        (struct desk_rect){0,0,240,100},&desk_font_16,keyboard));
}
static struct desk_action key(struct desk_ui *ui,unsigned usage) {
    struct srv_key_event k={.usage=usage,.flags=SRV_KEY_DOWN_EVENT};
    return desk_ui_key(ui,&k);
}
int main(void) {
    struct desk_ui ui,plain; struct desk_flyout f; struct desk_button button={0};
    struct desk_viewport view={0}; struct desk_theme theme;
    desk_ui_init(&ui); desk_flyout_init(&f);
    desk_button_configure(&button,(struct desk_rect){2,2,30,20},1);
    assert(!desk_ui_add(&ui,1,DESK_CONTROL_BUTTON,&button,"Button"));
    assert(!desk_viewport_configure(&view,(struct desk_rect){0,0,35,25},35,100,0));
    desk_ui_set_viewport(&ui,&view); desk_ui_window_focus(&ui,1); desk_ui_focus(&ui,1);
    desk_ui_set_flyout(&ui,&f);
    int focus=ui.focus;
    open_flyout(&f,1);
    key(&ui,SRV_KEY_DOWN);
    struct desk_action a=key(&ui,SRV_KEY_ENTER);
    assert(a.id==102 && (a.flags&DESK_WIDGET_ACTIVATED));
    assert(ui.focus==focus && !desk_flyout_active(&f));

    open_flyout(&f,0);
    int offset=view.vertical.offset;
    desk_ui_scroll(&ui,5,5,0,40);
    assert(view.vertical.offset==offset && f.levels[0].scroll.offset>0);
    struct desk_widget_event press={.type=DESK_WIDGET_POINTER,.x=5,.y=5,.down=1,.pressed=1};
    struct desk_widget_event release={.type=DESK_WIDGET_POINTER,.x=5,.y=5};
    a=desk_ui_pointer(&ui,press,0); assert(!(a.flags&DESK_WIDGET_ACTIVATED));
    a=desk_ui_pointer(&ui,release,0); assert(!(a.flags&DESK_WIDGET_ACTIVATED));
    assert(!button.armed && ui.focus==focus && !desk_flyout_active(&f));

    open_flyout(&f,0);
    struct desk_rect row=desk_popup_row(&f.levels[0],0);
    press.x=release.x=row.x+2; press.y=release.y=row.y+2;
    desk_ui_pointer(&ui,press,0); a=desk_ui_pointer(&ui,release,0);
    assert(a.id==101 && (a.flags&DESK_WIDGET_ACTIVATED) && ui.focus==focus);

    open_flyout(&f,0); desk_ui_pointer(&ui,press,0);
    desk_ui_layout_changed(&ui); assert(!desk_flyout_active(&f));
    a=desk_ui_pointer(&ui,release,0); assert(!(a.flags&DESK_WIDGET_ACTIVATED));
    open_flyout(&f,0); desk_ui_pointer(&ui,press,0);
    desk_ui_window_focus(&ui,0); assert(!desk_flyout_active(&f));
    a=desk_ui_pointer(&ui,release,0); assert(!(a.flags&DESK_WIDGET_ACTIVATED));
    desk_ui_window_focus(&ui,1); assert(ui.focus==focus);
    open_flyout(&f,0); desk_ui_pointer(&ui,press,0);
    desk_ui_pointer(&ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    assert(!desk_flyout_active(&f));

    plain=ui; desk_ui_set_flyout(&plain,0);
    open_flyout(&f,1);
    struct desk_canvas c1,c2;
    assert(!desk_theme_configure_style(&theme,0,1,2,16));
    memset(routed,0,sizeof routed); memset(expected,0,sizeof expected);
    assert(!desk_canvas_init(&c1,routed,240,150,240));
    assert(!desk_canvas_init(&c2,expected,240,150,240));
    desk_ui_draw(&c1,&ui,&theme); desk_ui_draw(&c2,&plain,&theme);
    desk_flyout_draw(&c2,&f,&theme);
    assert(!memcmp(routed,expected,sizeof routed));
    assert(routed[40*240+80]!=0); /* Flyout extends beyond viewport clip. */
    return 0;
}
