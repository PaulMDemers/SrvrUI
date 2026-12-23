#include <srvros/desk_toolbar.h>
#include <assert.h>
#include <limits.h>
#include <string.h>
int main(void) {
    struct desk_ui ui; struct desk_toolbar t;
    struct desk_menu_item items[3]={{.id=1,.label="Open"},{.id=2,.flags=DESK_MENU_DISABLED,.label="Save"},{.id=3,.label="Close"}};
    int m=desk_text_width(&desk_font_16,"More")+24;
    desk_ui_init(&ui);
    assert(desk_toolbar_init(&t,&ui,items,3,9)==0);
    assert(desk_toolbar_layout(&t,(struct desk_rect){0,0,500,30},&desk_font_16,4)==0);
    assert(t.visible==3 && !t.overflow && !t.buttons[1].enabled);
    desk_ui_focus(&ui,3);
    assert(desk_toolbar_layout(&t,(struct desk_rect){0,0,m,30},&desk_font_16,4)==0);
    desk_ui_layout_changed(&ui);
    assert(t.visible==0 && t.overflow==items && t.overflow_count==3 && t.more.enabled);
    assert(ui.focus>=0 && ui.controls[ui.focus].id==9);
    assert(desk_toolbar_layout(&t,(struct desk_rect){0,0,m-1,30},&desk_font_16,4)==-1);
    assert(t.overflow_count==3);
    assert(desk_toolbar_layout(&t,(struct desk_rect){0,0,500,30},&desk_font_16,4)==0);
    desk_ui_layout_changed(&ui);
    assert(t.visible==3 && !t.more.enabled);
    assert(desk_toolbar_layout(&t,(struct desk_rect){0,0,500,30},&desk_font_16,INT_MAX)==0);
    assert(t.visible==0 && t.overflow_count==3);
    assert(desk_toolbar_layout(&t,(struct desk_rect){0,0,500,0},&desk_font_16,0)==-1);
    {
        struct desk_ui other;
        struct desk_toolbar invalid;
        struct desk_menu_item bad={.id=5,.label="Valid"};
        desk_ui_init(&other);
        bad.label[0]=0;
        assert(desk_toolbar_init(&invalid,&other,&bad,1,9)==-1 && other.count==0);
        strcpy(bad.label,"Valid"); bad.shortcut[0]=1;
        assert(desk_toolbar_init(&invalid,&other,&bad,1,9)==-1 && other.count==0);
        bad.shortcut[0]=0; bad.label[0]=(char)0xff;
        assert(desk_toolbar_init(&invalid,&other,&bad,1,9)==-1 && other.count==0);
        memset(bad.label,'x',sizeof bad.label);
        assert(desk_toolbar_init(&invalid,&other,&bad,1,9)==-1 && other.count==0);
        strcpy(bad.label,"Valid"); bad.flags=DESK_MENU_HEADING;
        assert(desk_toolbar_init(&invalid,&other,&bad,1,9)==-1 && other.count==0);
        assert(desk_toolbar_init(&invalid,&other,items,DESK_TOOLBAR_ITEMS+1,9)==-1);
    }
    return 0;
}
