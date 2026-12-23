/* Session-only preferences. The application owns the draft and applied values. */
#include "settings.h"
#include <srvros/desk_adaptive.h>
#include <srvros/desk_grid.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *labels[]={"Profile name","Activity animation","Backup copies","Line spacing",
                             "Open at startup","Backup schedule","First backup","Backup time"};
static const char *buttons[]={"Use defaults","Revert","Apply changes"};
static const struct desk_palette_item schedules[]={
    {1,"Daily",""},{2,"Weekly",""},{3,"Monthly",""}
};
static const struct desk_list_item destinations[]={
    {"Notes",NULL,1,0},{"Recent files",NULL,2,0},{"Calendar",NULL,3,0},
    {"Documents",NULL,4,0},{"Pictures",NULL,5,0},{"Terminal",NULL,6,0}
};
static const struct preferences defaults={"Personal",1,3,125,0,2,{2028,2,28},{9,0}};

static void format_fields(struct settings *s) {
    struct desk_date date=s->pickers[1].value.date;
    struct desk_time_of_day time=s->pickers[2].value.time;
    s->pickers[0].display=schedules[s->pickers[0].value.item-1].label;
    snprintf(s->date_text,sizeof(s->date_text),"%04d-%02u-%02u",date.year,date.month,date.day);
    snprintf(s->time_text,sizeof(s->time_text),"%02u:%02u",time.hour,time.minute);
    s->pickers[1].display=s->date_text;
    s->pickers[2].display=s->time_text;
}

static void description_runs(struct desk_text_run runs[2],const struct desk_theme *t) {
    runs[0]=(struct desk_text_run){"Session only. ",t->body,t->accent};
    runs[1]=(struct desk_text_run){"Revert undoes edits.",t->body,t->muted};
}

static void load(struct settings *s,const struct preferences *p) {
    desk_text_buffer_set(&s->text,p->name,strlen(p->name));
    desk_switch_configure(&s->motion,s->motion.check.button.frame,1,p->motion);
    desk_stepper_set(&s->copies,p->copies);
    desk_slider_set(&s->spacing,p->spacing);
    desk_list_select(&s->startup,p->startup);
    s->pickers[0].value.item=p->schedule;
    s->pickers[1].value.date=p->date;
    s->pickers[2].value.time=p->time;
    format_fields(s);
}

int settings_init(struct settings *s,struct desk_ui *ui) {
    *s=(struct settings){.saved=defaults,.message="Ready"};
    desk_ui_set_viewport(ui,&s->view);
    if (!desk_pages_init(&s->pages,1,ui)) return -1;
    s->pickers[0]=(struct desk_picker_field){.kind=DESK_PICKER_ITEM,.items=schedules,.count=3};
    s->pickers[1].kind=DESK_PICKER_DATE;
    s->pickers[2].kind=DESK_PICKER_TIME;
    for (int y=1;y<15;y++) for (int x=1;x<15;x++)
        if (abs(x-y)<=1 || abs(x+y-15)<=1) s->clear_icon[y*16+x]=0xff384958u;
    if (desk_image_button_set(&s->clear,s->clear_icon,16,16,16)) return -1;
    desk_stepper_init(&s->copies);
    desk_slider_init(&s->spacing);
    desk_list_init(&s->startup);
    if (desk_text_buffer_init(&s->text,s->data,s->undo,sizeof(s->data)) ||
        desk_stepper_range(&s->copies,1,20,1) || desk_slider_range(&s->spacing,100,250,5) ||
        desk_list_set_items(&s->startup,destinations,6)) return -1;
    desk_edit_init(&s->name,&s->text,0);
    load(s,&defaults);
    if (desk_ui_add(ui,PROFILE,DESK_CONTROL_EDIT,&s->name,labels[0]) ||
        desk_ui_add(ui,CLEAR_NAME,DESK_CONTROL_IMAGE_BUTTON,&s->clear,"Clear profile name") ||
        desk_ui_add(ui,MOTION,DESK_CONTROL_SWITCH,&s->motion,labels[1]) ||
        desk_ui_add(ui,COPIES,DESK_CONTROL_STEPPER,&s->copies,labels[2]) ||
        desk_ui_add(ui,SPACING,DESK_CONTROL_SLIDER,&s->spacing,labels[3]) ||
        desk_ui_add(ui,STARTUP,DESK_CONTROL_LIST,&s->startup,labels[4])) return -1;
    for (int i=0;i<3;i++) {
        if (desk_ui_add(ui,SCHEDULE+i,DESK_CONTROL_PICKER_FIELD,&s->pickers[i],labels[5+i])) return -1;
    }
    for (int i=0;i<3;i++) {
        desk_button_centered(&s->buttons[i],1);
        if (desk_ui_add(ui,DEFAULTS+i,DESK_CONTROL_BUTTON,&s->buttons[i],buttons[i])) return -1;
    }
    return 0;
}

/* Pure translation on scroll. Do not reset focus, capture or measured sizes. */
static void place(struct settings *s,const struct desk_theme *t) {
    struct desk_rect f[FIELD_COUNT];
    for (int i=0;i<FIELD_COUNT;i++) f[i]=desk_viewport_place(&s->view,s->fields[i]);
    f[0].w-=44;
    desk_image_button_configure(&s->clear,(struct desk_rect){f[0].x+f[0].w+8,f[0].y,36,f[0].h},1);
    desk_edit_configure(&s->name,f[0],t->body,1);
    f[1].w=44;
    desk_switch_configure(&s->motion,f[1],1,s->motion.check.checked);
    f[2].w=108;
    desk_stepper_configure(&s->copies,f[2],1);
    f[3].w-=74;
    desk_slider_configure(&s->spacing,f[3],1);
    desk_list_configure(&s->startup,f[4],1);
    for (int i=0;i<3;i++) desk_button_configure(&s->pickers[i].button,f[i+5],1);
    for (int i=0;i<3;i++)
        desk_button_configure(&s->buttons[i],desk_viewport_place(&s->view,s->actions[i]),1);
}

int settings_layout(struct settings *s,struct desk_ui *ui,const struct desk_theme *t,int w,int h) {
    const int outer=16, bar=14, pad=16;
    s->bounds=(struct desk_rect){0,0,w,h};
    int width=w>880?848:w-2*outer;
    struct desk_rect frame={(w-width)/2,76,width,h-76-outer};
    if (desk_panel_configure(&s->panel,frame,0,0,1)) return -1;
    struct desk_rect bounds=s->panel.content;
    /* Budget for the scrollbar before measuring to avoid a wrap/scroll cycle. */
    int inner=bounds.w-bar-2*pad;
    s->compact=inner<530;
    int ncols=s->compact?1:2, nrows=1+FIELD_COUNT*(s->compact?2:1);
    struct desk_grid_track cols[]={{DESK_GRID_FIXED,196},{DESK_GRID_WEIGHT,1}};
    enum { CELL_COUNT=1+2*FIELD_COUNT };
    struct desk_grid_track rows[CELL_COUNT];
    for (int i=0;i<nrows;i++) rows[i]=(struct desk_grid_track){DESK_GRID_AUTO,0};
    struct desk_text_run runs[2];
    description_runs(runs,t);
    struct desk_grid_item items[CELL_COUNT]={
        {.column_span=ncols,.row_span=1,.preferred_height=desk_runs_height(runs,2,inner)}
    };
    for (int i=0;i<FIELD_COUNT;i++) {
        int row=1+i*(s->compact?2:1);
        items[1+2*i]=(struct desk_grid_item){.row=row,.column_span=1,.row_span=1,
            .text=labels[i],.font=t->body,.max_lines=3};
        items[2+2*i]=(struct desk_grid_item){.column=ncols-1,.row=row+s->compact,
            .column_span=1,.row_span=1,.preferred_height=i==4?114:34};
    }
    struct desk_rect cells[CELL_COUNT];
    int32_t used;
    if (desk_grid_layout((struct desk_rect){pad,pad,inner,0},cols+s->compact,ncols,rows,nrows,
                         18,s->compact?9:10,items,CELL_COUNT,cells,CELL_COUNT,&used)) return -1;
    s->description=cells[0];
    for (int i=0;i<FIELD_COUNT;i++) {
        s->labels[i]=cells[1+2*i]; s->fields[i]=cells[2+2*i];
        if (!s->compact) s->labels[i].y+=6;
    }
    const struct desk_action_item actions[]={{128,144,0},{92,104,0},{148,162,0}};
    if (desk_action_rows((struct desk_rect){pad,pad+used+26,inner,128},10,10,36,
                         DESK_END,actions,3,s->actions,3)) return -1;
    int height=s->actions[2].y+s->actions[2].h+pad;
    if (desk_viewport_configure(&s->view,bounds,bounds.w-bar,height,bar)) return -1;
    /* Use the trailing half of the header for the right-aligned status. */
    if (desk_overlay_layout((struct desk_rect){frame.x,0,width,76},
        (struct desk_overlay_value){1,2},(struct desk_overlay_value){22,0},
        (struct desk_overlay_value){1,2},(struct desk_overlay_value){24,0},&s->status)) return -1;
    place(s,t);
    if (desk_ui_layout_changed(ui)&DESK_UI_SCROLLED) place(s,t);
    if (s->popup.field && desk_picker_popup_layout(&s->popup,s->bounds)) return -1;
    return 0;
}

struct desk_action settings_action(struct settings *s,const struct desk_theme *t,
                                   struct desk_action a,int escape) {
    if (s->popup.field) {
        unsigned id=SCHEDULE+(unsigned)(s->popup.field-s->pickers);
        a.flags=desk_picker_popup_update(&s->popup,a,escape);
        a.id=id;
        if (s->popup.field) return a;
        desk_pages_close_modal(&s->pages);
        format_fields(s);
    } else if (a.flags&DESK_PICKER_OPEN) {
        int index=(int)a.id-SCHEDULE;
        if (desk_picker_popup_open(&s->popup,&s->pickers[index],labels[index+5],s->bounds) ||
            !desk_pages_open_modal(&s->pages,2,&s->popup.ui)) {
            s->popup.field=NULL;
            s->message="Cannot open";
        }
        return a;
    }
    if (a.flags&DESK_UI_SCROLLED) place(s,t);
    if (a.flags&DESK_EDIT_FULL) s->message="Name too long";
    else if (a.flags&DESK_WIDGET_CHANGED) s->message="Modified";
    if (!(a.flags&DESK_WIDGET_ACTIVATED)) return a;
    if (a.id==CLEAR_NAME) {
        desk_text_buffer_set(&s->text,"",0);
        s->message="Modified";
    } else if (a.id==APPLY) {
        memcpy(s->saved.name,s->text.data,s->text.length+1);
        s->saved.motion=s->motion.check.checked;
        s->saved.copies=s->copies.value;
        s->saved.spacing=s->spacing.value;
        s->saved.startup=s->startup.selected;
        s->saved.schedule=s->pickers[0].value.item;
        s->saved.date=s->pickers[1].value.date;
        s->saved.time=s->pickers[2].value.time;
        s->message="Applied";
    } else if (a.id==DEFAULTS || a.id==REVERT) {
        load(s,a.id==DEFAULTS?&defaults:&s->saved);
        place(s,t);
        s->message=a.id==DEFAULTS?"Defaults loaded":"Reverted";
    }
    return a;
}

void settings_draw(const struct settings *s,const struct desk_ui *ui,struct desk_canvas *c,
                   const struct desk_theme *t,uint32_t phase) {
    desk_fill(c,(struct desk_rect){0,0,c->width,c->height},t->surface);
    desk_theme_gradient(c,(struct desk_rect){0,0,c->width,64},t->chrome_top,t->chrome_bottom);
    desk_text(c,t->heading,s->panel.frame.x,19,"Workspace settings",t->text);
    desk_text(c,t->body,s->status.x+s->status.w-desk_text_width(t->body,s->message),
              s->status.y,s->message,t->text);
    desk_panel_draw(c,&s->panel,NULL,t);
    desk_fill(c,s->panel.content,desk_theme_field(t));
    struct desk_rect old=c->clip;
    desk_clip(c,desk_intersect(old,s->view.clip));
    struct desk_text_run runs[2];
    description_runs(runs,t);
    desk_runs_draw(c,desk_viewport_place(&s->view,s->description),runs,2);
    for (int i=0;i<FIELD_COUNT;i++)
        desk_text_block_draw(c,desk_viewport_place(&s->view,s->labels[i]),t->body,labels[i],t->text);
    struct desk_rect r=desk_viewport_place(&s->view,s->fields[1]);
    int motion=s->motion.check.checked;
    desk_text(c,t->body,r.x+54,r.y+6,motion?"On":"Off",t->text);
    if (motion) desk_indeterminate_draw(c,(struct desk_rect){r.x+106,r.y+14,r.w-106,6},t,phase);
    char value[40];
    r=desk_viewport_place(&s->view,s->fields[2]);
    snprintf(value,sizeof(value),"%d",s->copies.value);
    desk_text(c,t->body,r.x+124,r.y+6,value,t->text);
    r=desk_viewport_place(&s->view,s->fields[3]);
    int32_t whole=0,fraction=0;
    desk_slider_to_parts(&s->spacing,s->spacing.value,100,&whole,&fraction);
    snprintf(value,sizeof(value),"%d.%02d",whole,fraction);
    desk_text(c,t->body,r.x+r.w-60,r.y+6,value,t->text);
    r=desk_viewport_place(&s->view,s->actions[0]);
    desk_fill(c,(struct desk_rect){s->description.x+s->view.clip.x,r.y-13,s->description.w,1},t->track);
    c->clip=old;
    desk_ui_draw(c,ui,t);
    if (s->popup.field) {
        desk_theme_glass(c,s->bounds,t->text,t->text,64,0);
        desk_picker_popup_draw(c,&s->popup,t);
    }
}
