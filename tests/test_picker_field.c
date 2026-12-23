#include <srvros/desk_picker_field.h>
#include <assert.h>
#include <string.h>

enum { W=340, H=350, STRIDE=W*2+7, ROWS=H*2 };
static uint32_t full[STRIDE*ROWS+2], tiled[STRIDE*ROWS+2];
static const struct desk_rect bounds={0,0,W,H};

static void drawing(struct desk_picker_popup *p,struct desk_picker_field *f) {
    for (unsigned scale=1;scale<=2;scale++) for (unsigned style=0;style<3;style++) {
        int stride=W*(int)scale+7, rows=H*(int)scale;
        size_t count=(size_t)stride*rows+2;
        struct desk_canvas a,b;
        struct desk_theme theme;
        for(size_t i=0;i<count;i++) full[i]=tiled[i]=0x91abcdef;
        assert(!desk_theme_configure_style(&theme,style,1,2,16));
        assert(!desk_canvas_init_scaled(&a,full+1,W,H,stride,scale));
        assert(!desk_canvas_init_scaled(&b,tiled+1,W,H,stride,scale));
        desk_picker_field_draw(&a,f,&theme);
        desk_picker_popup_draw(&a,p,&theme);
        for(int y=0;y<H;y+=17) for(int x=0;x<W;x+=19) {
            desk_clip(&b,(struct desk_rect){x,y,19,17});
            desk_picker_field_draw(&b,f,&theme);
            desk_picker_popup_draw(&b,p,&theme);
        }
        assert(!memcmp(full,tiled,count*sizeof(*full)));
        assert(full[0]==0x91abcdef && full[count-1]==0x91abcdef);
        for(int y=0;y<rows;y++) for(int x=W*(int)scale;x<stride;x++)
            assert(full[1+y*stride+x]==0x91abcdef);
    }
}

int main(void) {
    struct desk_picker_popup p={0};
    struct desk_picker_field f={0};
    struct desk_palette_item items[2]={{42,"First",""},{99,"Second",""}};
    struct desk_action a;
    unsigned flags;
    desk_button_configure(&f.button,(struct desk_rect){5,5,150,30},1);
    f.kind=DESK_PICKER_ITEM; f.display="First"; f.items=items; f.count=2; f.value.item=42;
    desk_picker_field_event(&f,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=10,.y=10,.pressed=1,.down=1});
    flags=desk_picker_field_event(&f,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=10,.y=10});
    assert((flags&DESK_PICKER_OPEN) && !(flags&DESK_WIDGET_ACTIVATED));
    assert(!desk_picker_popup_open(&p,&f,"Choose",bounds));
    assert(p.draft.choices.list.selected==0);
    drawing(&p,&f);
    desk_list_select(&p.draft.choices.list,1);
    assert(!(desk_picker_popup_update(&p,(struct desk_action){0,0},1)&DESK_WIDGET_ACTIVATED));
    assert(!p.field && f.value.item==42);
    assert(!desk_picker_popup_open(&p,&f,"Choose",bounds));
    desk_list_select(&p.draft.choices.list,1);
    { struct srv_key_event enter={.usage=SRV_KEY_ENTER,.flags=SRV_KEY_DOWN_EVENT};
      desk_ui_focus(&p.ui,p.ui.controls[0].id);
      a=desk_ui_key(&p.ui,&enter);
    }
    flags=desk_picker_popup_update(&p,a,0);
    assert((flags&DESK_WIDGET_ACTIVATED) && (flags&DESK_WIDGET_CHANGED) && f.value.item==99);
    assert(!desk_picker_popup_update(&p,a,0));
    f.value.item=100;
    assert(desk_picker_popup_open(&p,&f,"Choose",bounds)<0 && !p.field);
    f.value.item=42;
    items[1].id=42;
    assert(desk_picker_popup_open(&p,&f,"Choose",bounds)<0 && !p.field);
    items[1].id=99;
    assert(desk_picker_popup_open(&p,&f,"Choose",(struct desk_rect){0,0,315,336})<0);
    f.kind=DESK_PICKER_DATE; f.value.date=(struct desk_date){2024,2,29};
    assert(!desk_picker_popup_open(&p,&f,"Date",bounds));
    assert(p.draft.calendar.selected.day==29);
    drawing(&p,&f);
    assert(desk_calendar_select(&p.draft.calendar,(struct desk_date){2023,2,29})<0);
    desk_picker_popup_update(&p,(struct desk_action){0,0},1);
    f.value.date=(struct desk_date){2023,2,29};
    assert(desk_picker_popup_open(&p,&f,"Date",bounds)<0 && !p.field);
    f.kind=DESK_PICKER_TIME; f.value.time=(struct desk_time_of_day){0,0};
    assert(desk_time_of_day_valid(f.value.time));
    assert(!desk_time_of_day_valid((struct desk_time_of_day){24,0}));
    assert(!desk_time_of_day_valid((struct desk_time_of_day){0,60}));
    assert(!desk_picker_popup_open(&p,&f,"Time",bounds));
    assert(p.draft.clock[0].minimum==0 && p.draft.clock[0].maximum==23);
    assert(p.draft.clock[1].minimum==0 && p.draft.clock[1].maximum==59);
    { struct desk_rect r=p.draft.clock[0].frame;
      int x=r.x+r.w-4, y=r.y+r.h/2;
      desk_ui_pointer(&p.ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=x,.y=y,.pressed=1,.down=1},0);
      a=desk_ui_pointer(&p.ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=x,.y=y},1);
    }
    assert(a.flags&DESK_WIDGET_ACTIVATED);
    flags=desk_picker_popup_update(&p,a,0);
    assert(!(flags&DESK_WIDGET_ACTIVATED) && p.field==&f && f.value.time.hour==0);
    assert(p.draft.clock[0].value==1);
    desk_stepper_set(&p.draft.clock[0],23); desk_stepper_set(&p.draft.clock[1],59);
    drawing(&p,&f);
    /* Use the public router to activate the confirm button with a pointer. */
    { struct desk_rect r=p.accept.frame;
      desk_ui_pointer(&p.ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=r.x+2,.y=r.y+2,.pressed=1,.down=1},0);
      a=desk_ui_pointer(&p.ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,.x=r.x+2,.y=r.y+2},1);
    }
    flags=desk_picker_popup_update(&p,a,0);
    assert((flags&DESK_WIDGET_CHANGED) && (flags&DESK_WIDGET_ACTIVATED));
    assert(!p.field && f.value.time.hour==23 && f.value.time.minute==59);
    assert(!desk_picker_popup_update(&p,a,0));
    f.value.time.hour=24;
    assert(desk_picker_popup_open(&p,&f,"Time",bounds)<0 && !p.field);
    return 0;
}
