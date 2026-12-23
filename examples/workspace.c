/* In-memory navigation demo. The application owns routes, drafts and commands. */
#include "workspace.h"
#include <string.h>
#include <stdio.h>

enum { COLLECTION=1, OPEN_WORKSPACE, TAB_STRIP, SCHEDULE_FIELD, ALERTS, APPLY_DRAFT,
       REVERT_DRAFT, EDIT_SETTINGS, GO_BACK, NAVIGATE, RENAME, FIND_COMMAND, ACTIONS,
       MORE_COMMANDS, PREFERENCES, RESET_DEFAULTS, EXPORT_DATA, SHOW_OVERVIEW,
       SHOW_SETTINGS, CLOSE_DRAWER, CONFIRM, CANCEL_ACTION };

static const struct desk_menu_item tools[]={
    {GO_BACK,0,"Back","Esc"}, {NAVIGATE,0,"Navigate",""}, {RENAME,0,"Rename","F2"},
    {FIND_COMMAND,0,"Find command",""}, {ACTIONS,0,"Actions","F10"}
};
static const struct desk_menu_item actions[]={
    {PREFERENCES,0,"Preferences",""}, {RENAME,0,"Rename","F2"},
    {0,DESK_MENU_SEPARATOR,"",""}, {EXPORT_DATA,DESK_MENU_DISABLED,"Export",""}
};
static const struct desk_menu_item preferences[]={
    {RESET_DEFAULTS,0,"Restore defaults...",""}, {SHOW_SETTINGS,0,"Edit settings",""}
};
static const struct desk_flyout_submenu branches[]={
    {ACTIONS,actions,4}, {PREFERENCES,preferences,2}
};
static const struct desk_palette_item commands[]={
    {RENAME,"Rename workspace",""}, {SHOW_SETTINGS,"Edit settings",""},
    {RESET_DEFAULTS,"Restore defaults",""}, {GO_BACK,"Return to library",""}
};
static const struct desk_palette_item intervals[]={
    {1,"Daily",""}, {2,"Weekly",""}, {3,"Monthly",""}
};
static const struct desk_tab tabs[]={{OVERVIEW_TAB,"Overview",0},{SETTINGS_TAB,"Settings",0}};
static const struct desk_menu_item routes[]={
    {SHOW_OVERVIEW,0,"Overview",""}, {SHOW_SETTINGS,0,"Settings",""},
    {GO_BACK,0,"All workspaces",""}, {CLOSE_DRAWER,0,"Close",""}
};

int workspace_init(struct workspace *w,struct desk_ui *library,
                   const struct desk_list_item *items,unsigned count) {
    if (!count || count>24) return -1;
    *w=(struct workspace){.message="Ready"};
    for (unsigned i=0;i<count;i++) {
        w->rows[i]=items[i];
        struct workspace_record *r=&w->records[i];
        snprintf(r->name,sizeof r->name,"%s",items[i].label);
        r->description=items[i].detail;
        w->rows[i].label=r->name;
        r->schedule=2;
        w->rows[i].detail=intervals[r->schedule-1].label;
        r->notifications=1;
    }
    desk_list_init(&w->list);
    desk_button_centered(&w->open,1);
    if (!desk_pages_init(&w->pages,LIBRARY_PAGE,library) ||
        desk_list_set_items(&w->list,w->rows,(int)count) ||
        desk_ui_add(library,COLLECTION,DESK_CONTROL_LIST,&w->list,"Workspaces") ||
        desk_ui_add(library,OPEN_WORKSPACE,DESK_CONTROL_BUTTON,&w->open,"Open workspace")) return -1;
    desk_list_select(&w->list,0);
    desk_ui_init(&w->detail);
    desk_tabs_init(&w->tabs);
    desk_flyout_init(&w->flyout);
    desk_ui_set_flyout(&w->detail,&w->flyout);
    w->schedule=(struct desk_picker_field){.kind=DESK_PICKER_ITEM,.items=intervals,.count=3};
    desk_button_centered(&w->edit,1);
    desk_button_centered(&w->apply,1);
    desk_button_centered(&w->revert,1);
    if (desk_tabs_items(&w->tabs,tabs,2) ||
        desk_toolbar_init(&w->toolbar,&w->detail,tools,5,MORE_COMMANDS) ||
        desk_ui_add(&w->detail,TAB_STRIP,DESK_CONTROL_TABS,&w->tabs,"Workspace sections") ||
        desk_ui_add(&w->detail,EDIT_SETTINGS,DESK_CONTROL_BUTTON,&w->edit,"Edit settings") ||
        desk_ui_add(&w->detail,SCHEDULE_FIELD,DESK_CONTROL_PICKER_FIELD,&w->schedule,"Backups") ||
        desk_ui_add(&w->detail,ALERTS,DESK_CONTROL_SWITCH,&w->notifications,"Notifications") ||
        desk_ui_add(&w->detail,REVERT_DRAFT,DESK_CONTROL_BUTTON,&w->revert,"Revert") ||
        desk_ui_add(&w->detail,APPLY_DRAFT,DESK_CONTROL_BUTTON,&w->apply,"Apply changes")) return -1;
    desk_ui_init(&w->drawer);
    for (int i=0;i<4;i++)
        if (desk_ui_add(&w->drawer,routes[i].id,DESK_CONTROL_BUTTON,
                        &w->destinations[i],routes[i].label)) return -1;
    desk_prompt_init(&w->prompt);
    desk_dialog_init(&w->dialog);
    desk_palette_init(&w->palette);
    return 0;
}

static int dirty(const struct workspace *w) {
    const struct workspace_record *r=&w->records[w->list.selected];
    return w->schedule.value.item!=r->schedule || w->notifications.check.checked!=r->notifications;
}

static void draft(struct workspace *w,int defaults) {
    const struct workspace_record *r=&w->records[w->list.selected];
    w->schedule.value.item=defaults?1:r->schedule;
    w->schedule.display=intervals[w->schedule.value.item-1].label;
    w->notifications.check.checked=defaults?0:r->notifications;
}

static void detail_layout(struct workspace *w) {
    struct desk_rect b=w->body, empty={0};
    int editing=w->pages.tab==SETTINGS_TAB;
    int x=b.x+20, right=b.x+b.w-20;
    int field=b.w<500?x+150:x+210;
    desk_button_configure(&w->edit,editing?empty:(struct desk_rect){x,b.y+190,152,36},!editing);
    desk_button_configure(&w->schedule.button,
        editing?(struct desk_rect){field,b.y+62,right-field,36}:empty,editing);
    desk_switch_configure(&w->notifications,editing?(struct desk_rect){field,b.y+116,44,32}:empty,
                          editing,w->notifications.check.checked);
    desk_button_configure(&w->revert,editing?(struct desk_rect){right-258,b.y+190,94,36}:empty,editing);
    desk_button_configure(&w->apply,editing?(struct desk_rect){right-154,b.y+190,154,36}:empty,editing);
    desk_ui_layout_changed(&w->detail);
}

static void modal_layout(struct workspace *w) {
    switch (desk_pages_active(&w->pages)) {
    case SCHEDULE_PANEL: desk_picker_popup_layout(&w->picker,w->bounds); break;
    case RENAME_PANEL: desk_prompt_configure(&w->prompt,w->bounds); break;
    case RESET_PANEL:
    case DISCARD_PANEL: desk_dialog_configure(&w->dialog,w->bounds); break;
    case FIND_PANEL: {
        struct desk_rect area=w->bounds;
        if (area.h>290) {
            area.y=(area.h-290)/2;
            area.h=290;
        }
        desk_palette_configure(&w->palette,area);
        break;
    }
    case DRAWER_PANEL:
        for (int i=0;i<4;i++)
            desk_button_configure(&w->destinations[i],(struct desk_rect){16,
                i==3?w->bounds.h-56:78+i*48,228,38},1);
        desk_ui_layout_changed(&w->drawer);
        break;
    }
}

int workspace_layout(struct workspace *w,const struct desk_theme *t,int width,int height) {
    w->bounds=(struct desk_rect){0,0,width,height};
    int pad=width>840?(width-800)/2:16,inner=width-2*pad;
    int row=w->list.scroll.content/w->list.count;
    int list_height=(height-182)/row*row+2;
    desk_list_configure(&w->list,(struct desk_rect){pad,104,inner,list_height},1);
    desk_button_configure(&w->open,(struct desk_rect){width-pad-182,height-56,182,36},1);
    desk_ui_layout_changed(w->pages.pages[0].ui);
    if (desk_toolbar_layout(&w->toolbar,(struct desk_rect){pad,14,inner,34},t->body,8)) return -1;
    desk_tabs_configure(&w->tabs,(struct desk_rect){pad,120,inner,36},1);
    w->body=(struct desk_rect){pad,155,inner,250};
    detail_layout(w);
    modal_layout(w);
    return 0;
}

static void switch_tab(struct workspace *w,uint64_t tab) {
    desk_tabs_select(&w->tabs,tab);
    desk_pages_select_tab(&w->pages,tab);
    desk_pages_select_drawer(&w->pages,tab==SETTINGS_TAB?SHOW_SETTINGS:SHOW_OVERVIEW);
    detail_layout(w);
    desk_ui_focus(&w->detail,TAB_STRIP);
}

static int open_modal(struct workspace *w,unsigned route) {
    struct desk_ui *ui;
    switch (route) {
    case DRAWER_PANEL:
        ui=&w->drawer;
        break;
    case RENAME_PANEL:
        if (desk_prompt_open(&w->prompt,"Rename workspace","Enter a new workspace name.",
                            w->records[w->list.selected].name,"Rename")) return -1;
        ui=&w->prompt.dialog.ui;
        break;
    case FIND_PANEL:
        if (desk_palette_open(&w->palette,"Find a command",commands,4)) return -1;
        ui=&w->palette.ui;
        break;
    case SCHEDULE_PANEL:
        if (desk_picker_popup_open(&w->picker,&w->schedule,"Backup schedule",w->bounds)) return -1;
        ui=&w->picker.ui;
        break;
    case RESET_PANEL:
    case DISCARD_PANEL: {
        struct desk_dialog_choice choices[]={{CANCEL_ACTION,"Cancel",1},{CONFIRM,"Discard",1}};
        int reset=route==RESET_PANEL;
        if (reset) strcpy(choices[1].label,"Restore");
        if (desk_dialog_open(&w->dialog,reset?"Restore defaults?":"Discard changes?",
             reset?"Replace the draft with daily backups and notifications off. Apply to save.":
                   "Return to the library without applying your changes?",
             choices,2,CANCEL_ACTION,CANCEL_ACTION)) return -1;
        ui=&w->dialog.ui;
        break;
    }
    default: return -1;
    }
    if (!desk_pages_open_modal(&w->pages,route,ui)) return -1;
    if (route==RESET_PANEL || route==DISCARD_PANEL || route==RENAME_PANEL) {
        struct desk_dialog *d=route==RENAME_PANEL?&w->prompt.dialog:&w->dialog;
        for (unsigned i=0;i<d->count;i++) desk_button_centered(&d->buttons[i],1);
    }
    modal_layout(w);
    if (route==DRAWER_PANEL) desk_ui_focus(ui,(unsigned)w->pages.drawer);
    return 0;
}

static int command(struct workspace *w,const struct desk_theme *t,unsigned id,int keyboard) {
    switch (id) {
    case GO_BACK:
        if (dirty(w)) return open_modal(w,DISCARD_PANEL);
        desk_pages_back(&w->pages);
        break;
    case NAVIGATE: return open_modal(w,DRAWER_PANEL);
    case RENAME: return open_modal(w,RENAME_PANEL);
    case FIND_COMMAND: return open_modal(w,FIND_PANEL);
    case RESET_DEFAULTS: return open_modal(w,RESET_PANEL);
    case ACTIONS:
    case MORE_COMMANDS: {
        int more=id==MORE_COMMANDS;
        struct desk_rect anchor=more || w->toolbar.overflow_count ?
            w->toolbar.more.frame:w->toolbar.buttons[4].frame;
        return desk_flyout_open(&w->flyout,more?w->toolbar.overflow:actions,
            more?w->toolbar.overflow_count:4,branches,2,anchor.x,anchor.y+anchor.h+4,
            w->bounds,t->body,keyboard);
    }
    case SHOW_OVERVIEW: switch_tab(w,OVERVIEW_TAB); break;
    case SHOW_SETTINGS:
    case EDIT_SETTINGS: switch_tab(w,SETTINGS_TAB); break;
    case REVERT_DRAFT:
        draft(w,0);
        w->message="Reverted";
        break;
    case APPLY_DRAFT: {
        struct workspace_record *r=&w->records[w->list.selected];
        r->schedule=w->schedule.value.item;
        w->rows[w->list.selected].detail=w->schedule.display;
        r->notifications=w->notifications.check.checked;
        w->message="Changes applied";
        break;
    }
    }
    return 0;
}

static int modal_action(struct workspace *w,const struct desk_theme *t,unsigned route,
                        struct desk_action a,unsigned shortcut,int keyboard) {
    int escape=shortcut==SRV_KEY_ESCAPE;
    int activated=(a.flags&DESK_WIDGET_ACTIVATED)!=0;
    unsigned next=0;
    switch (route) {
    case SCHEDULE_PANEL: {
        unsigned flags=desk_picker_popup_update(&w->picker,a,escape);
        if (w->picker.field) return 0;
        if (flags&DESK_WIDGET_CHANGED) {
            w->schedule.display=intervals[w->schedule.value.item-1].label;
            w->message="Ready";
        }
        break;
    }
    case FIND_PANEL: {
        struct desk_palette *p=&w->palette;
        if (p->query.focused && (a.flags&DESK_WIDGET_CHANGED)) desk_palette_filter(p);
        if (p->query.focused && (shortcut==SRV_KEY_DOWN || shortcut==SRV_KEY_UP)) {
            int i=p->list.selected+(shortcut==SRV_KEY_DOWN?1:-1);
            if (i>=0 && i<p->list.count) desk_list_select(&p->list,i);
        }
        if (!escape) {
            if (!(activated || (a.flags&DESK_EDIT_SUBMIT)) || p->list.selected<0) return 0;
            next=(unsigned)p->visible[p->list.selected].id;
        }
        break;
    }
    case RENAME_PANEL:
        if (!escape) {
            if (!activated && !(a.flags&DESK_EDIT_SUBMIT)) return 0;
            if (a.id!=DESK_PROMPT_CANCEL) {
                if (!w->prompt.text.length) {
                    strcpy(w->prompt.dialog.message,"Enter a name before continuing.");
                    desk_ui_focus(&w->prompt.dialog.ui,DESK_PROMPT_FIELD);
                    return 0;
                }
                memcpy(w->records[w->list.selected].name,w->prompt.text.data,w->prompt.text.length+1);
                w->message="Workspace renamed";
            }
        }
        break;
    case DRAWER_PANEL:
        if (!escape && !activated) return 0;
        if (!escape) next=a.id;
        break;
    case RESET_PANEL:
    case DISCARD_PANEL:
        if (!escape && !activated) return 0;
        if (!escape && a.id==CONFIRM) {
            draft(w,route==RESET_PANEL);
            w->message="Defaults restored";
            next=route==RESET_PANEL?SHOW_SETTINGS:GO_BACK;
        }
        break;
    }
    desk_pages_close_modal(&w->pages);
    return next?command(w,t,next,keyboard):0;
}

int workspace_action(struct workspace *w,const struct desk_theme *t,struct desk_action a,
                     unsigned shortcut,int keyboard) {
    unsigned route=desk_pages_active(&w->pages);
    if (w->pages.modal_count) return modal_action(w,t,route,a,shortcut,keyboard);
    if (route==LIBRARY_PAGE) {
        if (a.flags&DESK_WIDGET_CHANGED)
            desk_button_configure(&w->open,w->open.frame,w->list.selected>=0);
        if ((a.flags&DESK_WIDGET_ACTIVATED) && w->list.selected>=0) {
            if (!desk_pages_push(&w->pages,DETAIL_PAGE,&w->detail)) return -1;
            w->message="Ready";
            draft(w,0);
            switch_tab(w,OVERVIEW_TAB);
        }
        return 0;
    }
    if (!desk_ui_captured(&w->detail)) {
        if (shortcut==SRV_KEY_ESCAPE) return command(w,t,GO_BACK,1);
        if (shortcut==SRV_KEY_F2) return command(w,t,RENAME,1);
        if (shortcut==SRV_KEY_F10) return command(w,t,ACTIONS,1);
    }
    if (a.id==TAB_STRIP && (a.flags&DESK_WIDGET_CHANGED))
        switch_tab(w,desk_tabs_selected(&w->tabs));
    if (a.flags&DESK_PICKER_OPEN) return open_modal(w,SCHEDULE_PANEL);
    if (a.id==ALERTS && (a.flags&DESK_WIDGET_CHANGED)) w->message="Ready";
    if (a.flags&DESK_WIDGET_ACTIVATED) return command(w,t,a.id,keyboard);
    return 0;
}

static void draw_detail(const struct workspace *w,struct desk_canvas *c,const struct desk_theme *t) {
    struct desk_rect b=w->body;
    const struct workspace_record *r=&w->records[w->list.selected];
    int x=b.x+20;
    desk_label_ellipsis(c,(struct desk_rect){b.x,76,b.w,32},t->heading,r->name,t->text);
    desk_fill(c,b,t->border);
    desk_fill(c,desk_widget_inset(b,1),desk_theme_field(t));
    if (w->pages.tab==SETTINGS_TAB) {
        desk_text(c,t->heading,x,b.y+16,"Workspace settings",t->text);
        desk_text(c,t->body,x,b.y+70,"Backups",t->text);
        desk_text(c,t->body,x,b.y+122,"Notifications",t->text);
        struct desk_rect s=w->notifications.check.button.frame;
        desk_text(c,t->body,s.x+52,s.y+6,w->notifications.check.checked?"On":"Off",t->text);
    } else {
        desk_label_ellipsis(c,(struct desk_rect){x,b.y+18,b.w-40,32},t->heading,
                            r->description,t->text);
        desk_text(c,t->body,x,b.y+76,"Backup schedule",t->muted);
        desk_text(c,t->body,x+174,b.y+76,intervals[r->schedule-1].label,t->text);
        desk_text(c,t->body,x,b.y+118,"Notifications",t->muted);
        desk_text(c,t->body,x+174,b.y+118,r->notifications?"On":"Off",t->text);
    }
    desk_fill(c,(struct desk_rect){x,b.y+170,b.w-40,1},t->track);
    desk_text(c,t->body,b.x,b.y+b.h+14,dirty(w)?"Unapplied changes":w->message,t->muted);
    desk_label_ellipsis(c,(struct desk_rect){b.x,w->bounds.h-38,b.w,24},t->body,
                        "F10  Actions     F2  Rename     Esc  Back",t->muted);
    desk_ui_draw(c,&w->detail,t);
}

void workspace_draw(const struct workspace *w,struct desk_canvas *c,const struct desk_theme *t) {
    desk_fill(c,w->bounds,t->surface);
    desk_theme_gradient(c,(struct desk_rect){0,0,w->bounds.w,62},t->chrome_top,t->chrome_bottom);
    if (w->pages.count==1) {
        struct desk_rect r=w->list.frame;
        desk_text(c,t->heading,r.x,18,"Workspace library",t->text);
        desk_text(c,t->body,r.x+32,74,"Name",t->muted);
        if (r.w>400) desk_text(c,t->body,r.x+r.w-150,74,"Backups",t->muted);
        desk_label_ellipsis(c,(struct desk_rect){r.x,w->bounds.h-48,r.w-194,24},t->body,
            r.w<480?"Enter to open":"Choose a workspace and press Enter or double-click.",t->muted);
        desk_ui_draw(c,w->pages.pages[0].ui,t);
        return;
    }
    draw_detail(w,c,t);
    if (!w->pages.modal_count) return;
    desk_theme_glass(c,w->bounds,t->text,t->text,64,0);
    switch (desk_pages_active(&w->pages)) {
    case SCHEDULE_PANEL: desk_picker_popup_draw(c,&w->picker,t); break;
    case RENAME_PANEL: desk_prompt_draw(c,&w->prompt,t); break;
    case RESET_PANEL:
    case DISCARD_PANEL: desk_dialog_draw(c,&w->dialog,t); break;
    case FIND_PANEL: desk_palette_draw(c,&w->palette,t); break;
    case DRAWER_PANEL: {
        desk_fill(c,(struct desk_rect){0,0,264,w->bounds.h},desk_theme_shadow(t));
        desk_fill(c,(struct desk_rect){0,0,260,w->bounds.h},t->surface);
        desk_text(c,t->heading,16,23,"Navigate",t->text);
        desk_ui_draw(c,&w->drawer,t);
        int y=w->pages.drawer==SHOW_SETTINGS?126:78;
        desk_fill(c,(struct desk_rect){8,y,4,38},t->accent);
        break;
    }
    }
}
