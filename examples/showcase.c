/* SrvrUI host showcase. The application owns all state and the SDL event loop. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <srvros/desk_ui.h>
#include <srvros/desk_layout.h>
#include <srvros/desk_choices.h>
#include <srvros/desk_adaptive.h>
#include "settings.h"
#include "workspace.h"
#include "collections.h"
#include "drawing.h"
#include "srvrui_sdl3.h"
#include "srvrui_sdl3_access.h"
#include "srvrui_sdl3_picker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SILVER=1, AERO, AQUA, CHECK, SLIDER, EDIT, LIST, BUTTON };
struct app {
    SDL_Window *window;
    SDL_IOStream *trace;
    struct srvrui_sdl3 host;
    struct srvrui_sdl3_access access, accessibility;
    const void *announced;
    int announcement_dirty;
    srvrui_sdl3_picker picker;
    srvrui_picker_backend chooser;
    void *chooser_data;
    struct desk_ui ui;
    struct desk_theme theme;
    union { struct settings settings; struct workspace workspace; struct collections catalog; struct drawing drawing; };
    int settings_mode,pages_mode,collections_mode,drawing_mode;
    uint64_t refresh_due;
    uint32_t phase;
    struct desk_check themes[3], check;
    struct desk_slider slider;
    struct desk_edit edit;
    struct desk_text_buffer text;
    struct desk_text_history journal;
    char text_data[2048], text_history[2048], journal_data[8192];
    struct desk_list list;
    struct desk_button button;
    struct desk_panel panels[2];
    struct desk_radio_group appearance;
    unsigned clicks;
    char status[160];
};
static const struct desk_list_item items[] = {
    {"Aurora", "A quiet beginning", 1, 0}, {"Birch", "A familiar place", 2, 0},
    {"Cedar", "A small discovery", 3, 0}, {"Driftwood", "Collected by the sea", 4, 0},
    {"Ember", "A warm glow", 5, 0}, {"Fern", "A little green", 6, 0},
    {"Grove", "Room to grow", 7, 0}, {"Harbor", "A sheltered shore", 8, 0},
    {"Indigo", "A deep blue", 9, 0}, {"Juniper", "Evergreen", 10, 0},
    {"Kestrel", "A bird in flight", 11, 0}, {"Linden", "A shady tree", 12, 0},
    {"Meadow", "Open ground", 13, 0}, {"Northstar", "A guiding light", 14, 0},
    {"Orchard", "Fruit in season", 15, 0}, {"Pebble", "A smooth stone", 16, 0},
    {"Quarry", "A place of stone", 17, 0}, {"River", "Always moving", 18, 0},
    {"Sparrow", "A familiar visitor", 19, 0}, {"Tide", "The sea returns", 20, 0},
    {"Umber", "An earthy color", 21, 0}, {"Vale", "Between the hills", 22, 0},
    {"Willow", "A graceful tree", 23, 0}, {"Zenith", "The highest point", 24, 0}
};
static const char *names[] = {"Silver", "Aero", "Aqua"};
static struct desk_rect rect(int x,int y,int w,int h) { return (struct desk_rect){x,y,w,h}; }
static int layout_size(struct app *a,int w,int h) {
    /* A display scale change can temporarily precede the new window minimum. */
    if(w<420) w=420;
    if(h<500) h=500;
    if(a->drawing_mode) return drawing_layout(&a->drawing,&a->ui,w,h);
    if(a->collections_mode) return collections_layout(&a->catalog,w,h);
    if(a->pages_mode) {
        if(workspace_layout(&a->workspace,&a->theme,w,h)) {
            SDL_SetError("Cannot arrange pages at %dx%d",w,h);
            return -1;
        }
        return srvrui_sdl3_sync_text_input(&a->host);
    }
    if(a->settings_mode) {
        if(settings_layout(&a->settings,&a->ui,&a->theme,w,h)<0) {
            SDL_SetError("Cannot arrange settings at %dx%d",w,h);
            return -1;
        }
        return srvrui_sdl3_sync_text_input(&a->host);
    }
    int compact=w<700, m=20, inner=w-2*m;
    const struct desk_layout_item options[]={{.minimum=145},{.weight=1}};
    struct desk_rect row[2], panes[2];
    struct desk_rect body=rect(m,163,inner,h-163-(compact?105:99));
    if(desk_stack_layout(rect(m,126,inner,28),(struct desk_stack){DESK_HORIZONTAL,0,20},
                         options,2,row,2) ||
       desk_two_pane_layout(body,700-2*m,12,10,panes) ||
       desk_panel_configure(&a->panels[0],panes[0],20,0,0) ||
       desk_panel_configure(&a->panels[1],panes[1],20,0,0)) {
        SDL_SetError("Cannot arrange showcase at %dx%d",w,h);
        return -1;
    }
    for (int i=0;i<3;i++)
        desk_check_configure(&a->themes[i],rect(m+i*105,80,100,28),1,a->appearance.selected==(size_t)i,1);
    desk_check_configure(&a->check,row[0],1,a->check.checked,0);
    desk_slider_configure(&a->slider,row[1],1);
    desk_edit_configure(&a->edit,a->panels[0].content,a->theme.body,1);
    desk_list_configure(&a->list,a->panels[1].content,1);
    desk_button_configure(&a->button,rect(m,h-75,145,30),1);
    desk_button_centered(&a->button,1);
    desk_ui_layout_changed(&a->ui);
    return srvrui_sdl3_sync_text_input(&a->host);
}
static void draw(struct app *a) {
    struct desk_canvas *c=&a->host.canvas;
    int w=c->width,h=c->height;
    desk_clip(c,rect(0,0,w,h));
    if(a->drawing_mode) {
        struct drawing *d=&a->drawing;
        for(unsigned i=0;i<d->damage.count;i++) {
            desk_clip(c,d->damage.rects[i]);
            drawing_draw(d,c,&a->ui,&a->theme);
        }
        desk_clip(c,rect(0,0,w,h));
        d->damage.count=0;
        return;
    }
    if(a->collections_mode) {
        collections_draw(&a->catalog,c);
        return;
    }
    if(a->pages_mode) {
        workspace_draw(&a->workspace,c,&a->theme);
        return;
    }
    if(a->settings_mode) {
        settings_draw(&a->settings,&a->ui,c,&a->theme,a->phase);
        return;
    }
    desk_fill(c,rect(0,0,w,h),a->theme.surface);
    desk_theme_gradient(c,rect(0,0,w,59),a->theme.chrome_top,a->theme.chrome_bottom);
    desk_text(c,a->theme.heading,20,10,"SrvrUI showcase",a->theme.text);
    desk_text(c,a->theme.body,20,37,"A small workspace for trying the controls",a->theme.muted);
    desk_text(c,a->theme.body,20,62,"Appearance",a->theme.text);
    desk_text(c,a->theme.body,20,109,"Options",a->theme.text);
    char value[48]; snprintf(value,sizeof(value),"Value: %d",a->slider.value);
    desk_text(c,a->theme.body,a->slider.frame.x,109,value,a->theme.text);
    desk_panel_draw(c,&a->panels[0],"Notes",&a->theme);
    desk_panel_draw(c,&a->panels[1],"Collection",&a->theme);
    desk_ui_draw(c,&a->ui,&a->theme);
    desk_label_ellipsis(c,rect(180,h-70,w-200,20),a->theme.body,a->status,a->theme.text);
    desk_label_ellipsis(c,rect(20,h-31,w-40,20),a->theme.body,
        "Tab to navigate  |  Type in Notes  |  Scroll the collection  |  Ctrl/Command-Z to undo",a->theme.muted);
}
static void announce_focus(struct app *a) {
    struct desk_ui *ui=a->host.ui;
    if(!srvrui_sdl3_access_available(&a->access) && !srvrui_sdl3_access_available(&a->accessibility)) return;
    if(!ui->active || ui->focus<0 || (unsigned)ui->focus>=ui->count || desk_ui_flyout_active(ui)) {
        if(a->announced) srvrui_sdl3_access_clear(&a->accessibility);
        a->announced=NULL;
        return;
    }
    const struct desk_control *c=&ui->controls[ui->focus];
    if(c->state==a->announced && (!a->announcement_dirty || c->kind==DESK_CONTROL_EDIT)) return;
    a->announcement_dirty=0;
    a->announced=c->state;
    struct desk_semantics s;
    if(!desk_semantics_query(c,&s)) {
        srvrui_sdl3_access_clear(&a->accessibility);
        return;
    }
    if(a->drawing_mode && c->id>=DRAWING_MIN && c->id<=DRAWING_CLOSE) {
        static const char *names[]={"Minimize","Maximize or restore","Close"};
        s.name=names[c->id-DRAWING_MIN];
    }
    srvrui_sdl3_access_focus(&a->access,&s);
    srvrui_sdl3_access_focus(&a->accessibility,&s);
}
static int paint(struct app *a) {
    draw(a);
    srvrui_sdl3_draw_preedit(&a->host,&a->theme);
    announce_focus(a);
    return srvrui_sdl3_present(&a->host);
}
static void action(struct app *a,struct desk_action r) {
    if(r.flags&DESK_EDIT_FULL) snprintf(a->status,sizeof(a->status),"Text rejected: invalid input or 2047-byte limit. Notes retained.");
    else if(r.id>=SILVER && r.id<=AQUA && (r.flags&DESK_WIDGET_CHANGED)) {
        unsigned style=r.id-SILVER;
        desk_radio_group_set(&a->appearance,style);
        desk_theme_configure_style(&a->theme,style,0,1,16);
        snprintf(a->status,sizeof(a->status),"%s appearance selected.",names[style]);
    } else if(r.id==CHECK && (r.flags&DESK_WIDGET_CHANGED))
        snprintf(a->status,sizeof(a->status),"Option %s.",a->check.checked?"enabled":"disabled");
    else if(r.id==SLIDER && (r.flags&DESK_WIDGET_CHANGED))
        snprintf(a->status,sizeof(a->status),"Value set to %d.",a->slider.value);
    else if(r.id==LIST && (r.flags&DESK_WIDGET_CHANGED) && a->list.selected>=0)
        snprintf(a->status,sizeof(a->status),"Selected %s.",items[a->list.selected].label);
    else if(r.id==BUTTON && (r.flags&DESK_WIDGET_ACTIVATED)) {
        ++a->clicks;
        snprintf(a->status,sizeof(a->status),"Action completed %u time%s.",a->clicks,a->clicks==1?"":"s");
    }
    else if(r.id==EDIT && (r.flags&DESK_WIDGET_CHANGED))
        snprintf(a->status,sizeof(a->status),"Notes: %zu / 2047 bytes.",a->text.length);
}
static int scaled_size(int logical,float scale) {
    return (int)SDL_ceil((double)logical*scale);
}
static bool set_minimum(SDL_Window *window,float scale) {
    return SDL_SetWindowMinimumSize(window,scaled_size(420,scale),scaled_size(500,scale));
}
/* Encode an original sample so installed builds can exercise the decoder
 * without locating a separate resource relative to the working directory. */
static int sample_image(struct drawing *d) {
    SDL_Surface *surface=SDL_CreateSurface(640,512,SDL_PIXELFORMAT_XRGB8888);
    if(!surface) return -1;
    struct desk_canvas c;
    SDL_IOStream *io=SDL_IOFromDynamicMem();
    int result=-1;
    if(io && !desk_canvas_init(&c,surface->pixels,640,512,surface->pitch/4)) {
        landscape_draw(&c);
        if(SDL_SaveBMP_IO(surface,io,false)) {
            Sint64 size=SDL_GetIOSize(io);
            void *bytes=SDL_GetPointerProperty(SDL_GetIOProperties(io),SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER,NULL);
            if(size>0) result=srvrui_sdl3_image_load_memory(&d->source,&d->image,bytes,(size_t)size);
        }
    }
    if(io) SDL_CloseIO(io);
    SDL_DestroySurface(surface);
    return result;
}
static int init(struct app *a,int settings_mode,int pages_mode,int collections_mode,int drawing_mode,
                const char *image_path,int titlebar,int speak) {
    memset(a,0,sizeof(*a));
    a->settings_mode=settings_mode;
    a->pages_mode=pages_mode;
    a->collections_mode=collections_mode;
    a->drawing_mode=drawing_mode;
    SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI,"composition");
    if(!SDL_Init(SDL_INIT_VIDEO)) return -1;
    if(speak && !srvrui_sdl3_access_init(&a->access,NULL,NULL))
        fprintf(stderr,"Focus speech unavailable on this host. Continuing without speech.\n");
    float display_scale=SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if(display_scale<=0) display_scale=1;
    a->window=SDL_CreateWindow(drawing_mode?"SrvrUI drawing":collections_mode?"SrvrUI sound library":pages_mode?"SrvrUI workspaces":
        settings_mode?"SrvrUI settings":"SrvrUI showcase",scaled_size(900,display_scale),
        scaled_size(650,display_scale),SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if(!a->window) return -1;
    srvrui_sdl3_access_window(&a->accessibility,a->window);
    desk_ui_init(&a->ui);
    if(desk_theme_configure_style(&a->theme,0,0,1,16)) return -1;
    if(srvrui_sdl3_init(&a->host,a->window,&a->ui)<0) return -1;
    if(!set_minimum(a->window,a->host.coordinate_scale)) return -1;
    if(drawing_mode) {
        struct drawing *d=&a->drawing;
        srvrui_sdl3_picker_init(&a->picker);
        if(drawing_init(d,&a->ui,&a->host,titlebar)) return -1;
        if(titlebar && !d->chrome.host) fprintf(stderr,"Custom title bar unavailable. Using native decorations.\n");
        if(image_path ? srvrui_sdl3_image_load_file(&d->source,&d->image,image_path) : sample_image(d))
            return -1;
        return layout_size(a,a->host.canvas.width,a->host.canvas.height);
    }
    if(collections_mode) {
        if(collections_init(&a->catalog,&a->ui,&a->theme)) return -1;
        return layout_size(a,a->host.canvas.width,a->host.canvas.height);
    }
    if(pages_mode) {
        if(workspace_init(&a->workspace,&a->ui,items,sizeof(items)/sizeof(*items))) return -1;
        return layout_size(a,a->host.canvas.width,a->host.canvas.height);
    }
    if(settings_mode) {
        if(settings_init(&a->settings,&a->ui)<0) return -1;
        return layout_size(a,a->host.canvas.width,a->host.canvas.height);
    }
    if(desk_text_buffer_init(&a->text,a->text_data,a->text_history,sizeof(a->text_data)) ||
       desk_text_buffer_history(&a->text,&a->journal,a->journal_data,sizeof(a->journal_data))) return -1;
    const char *initial="Welcome to SrvrUI.\n\nEdit these notes, select text, and try undo.\nSwitch appearances to see your work stay put.";
    if(desk_text_buffer_set(&a->text,initial,strlen(initial))<0) return -1;
    desk_edit_init(&a->edit,&a->text,1); desk_edit_scrollbars(&a->edit,1);
    desk_list_init(&a->list); if(desk_list_set_items(&a->list,items,(int)(sizeof(items)/sizeof(items[0])))<0) return -1;
    desk_slider_init(&a->slider); if(desk_slider_range(&a->slider,0,100,1)<0) return -1; desk_slider_set(&a->slider,50);
    for(int i=0;i<3;i++) if(desk_ui_add(&a->ui,SILVER+i,DESK_CONTROL_CHECK,&a->themes[i],names[i])) return -1;
    if(desk_ui_add(&a->ui,CHECK,DESK_CONTROL_CHECK,&a->check,"Enable option") ||
       desk_ui_add(&a->ui,SLIDER,DESK_CONTROL_SLIDER,&a->slider,"Value") ||
       desk_ui_add(&a->ui,EDIT,DESK_CONTROL_EDIT,&a->edit,"Notes") ||
       desk_ui_add(&a->ui,LIST,DESK_CONTROL_LIST,&a->list,"Collection") ||
       desk_ui_add(&a->ui,BUTTON,DESK_CONTROL_BUTTON,&a->button,"Try action")) return -1;
    snprintf(a->status,sizeof(a->status),"Ready to explore.");
    if(desk_radio_group_init(&a->appearance,a->themes,3,0)<0) return -1;
    return layout_size(a,a->host.canvas.width,a->host.canvas.height);
}
static void close_app(struct app *a) {
    if(a->drawing_mode) {
        srvrui_sdl3_picker_destroy(&a->picker);
        srvrui_sdl3_chrome_detach(&a->drawing.chrome);
        srvrui_sdl3_image_destroy(&a->drawing.source,&a->drawing.image);
    }
    srvrui_sdl3_access_destroy(&a->accessibility);
    srvrui_sdl3_access_destroy(&a->access);
    srvrui_sdl3_destroy(&a->host);
    if(a->window) SDL_DestroyWindow(a->window);
    SDL_Quit();
}
static int save_ppm(struct app *a,const char *path) {
    SDL_IOStream *f=SDL_IOFromFile(path,"wb"); if(!f) return -1;
    struct desk_canvas *c=&a->host.canvas;
    int width=desk_canvas_pixel_width(c), height=desk_canvas_pixel_height(c);
    unsigned char *row=SDL_malloc((size_t)width*3);
    int failed=!row || SDL_IOprintf(f,"P6\n%d %d\n255\n",width,height)==0;
    for(int y=0;!failed && y<height;y++) {
        for(int x=0;x<width;x++) {
            uint32_t p=c->pixels[y*c->stride+x];
            row[x*3]=(unsigned char)(p>>16); row[x*3+1]=(unsigned char)(p>>8); row[x*3+2]=(unsigned char)p;
        }
        if(SDL_WriteIO(f,row,(size_t)width*3)!=(size_t)width*3) failed=1;
    }
    SDL_free(row);
    if(!SDL_CloseIO(f)) failed=1;
    return failed?-1:0;
}
static void trace_geometry(struct app *a,const char *reason) {
    int w=0,h=0,pw=0,ph=0;
    SDL_GetWindowSize(a->window,&w,&h); SDL_GetWindowSizeInPixels(a->window,&pw,&ph);
    SDL_IOprintf(a->trace,"%s window=%dx%d pixels=%dx%d canvas=%dx%d display_scale=%.3f density=%.3f coordinate_scale=%.3f\n",
        reason,w,h,pw,ph,a->host.canvas.width,a->host.canvas.height,
        SDL_GetWindowDisplayScale(a->window),SDL_GetWindowPixelDensity(a->window),a->host.coordinate_scale);
}
static int edit_waypoint(struct app *a,const SDL_Event *e) {
    struct drawing *d=&a->drawing;
    if(!d->route.checked || !a->ui.active) return 0;
    struct desk_point p=d->waypoint;
    if(e->type==SDL_EVENT_MOUSE_BUTTON_DOWN && e->button.button==SDL_BUTTON_LEFT &&
       e->button.windowID==SDL_GetWindowID(a->window)) {
        float x=e->button.x/a->host.coordinate_scale,y=e->button.y/a->host.coordinate_scale;
        if(!(x>=0 && y>=0 && x<a->host.canvas.width && y<a->host.canvas.height) ||
           !desk_graphics_map_point(&d->map,(int)x,(int)y,&p.x,&p.y)) return 0;
        p.x=p.x*400/d->map.frame.w;
        p.y=p.y*400/d->map.frame.h;
        desk_ui_focus(&a->ui,DRAWING_ROUTE);
    } else if(e->type==SDL_EVENT_KEY_DOWN && d->route.button.focused &&
              e->key.windowID==SDL_GetWindowID(a->window)) {
        switch(e->key.scancode) {
        case SDL_SCANCODE_LEFT: p.x-=5; break;
        case SDL_SCANCODE_RIGHT: p.x+=5; break;
        case SDL_SCANCODE_UP: p.y-=5; break;
        case SDL_SCANCODE_DOWN: p.y+=5; break;
        case SDL_SCANCODE_BACKSPACE: p=drawing_start; break;
        default: return 0;
        }
    } else return 0;
    drawing_move(d,p);
    return 1;
}
static void load_image(struct app *a,const char *path) {
    struct drawing *d=&a->drawing;
    d->picker_failed=0;
    d->load_failed=srvrui_sdl3_image_load_file(&d->source,&d->image,path)!=0;
    if(!d->load_failed) desk_ui_focus(&a->ui,DRAWING_IMAGE);
}
static int poll_picker(struct app *a,int closing) {
    struct drawing *d=&a->drawing;
    if(!a->drawing_mode || !d->choosing) return 0;
    char path[4096];
    srvrui_picker_status status=srvrui_sdl3_picker_poll(&a->picker,path,sizeof path);
    if(status==SRVRUI_PICKER_PENDING) return 0;
    d->choosing=0;
    if(closing) return 1;
    if(status==SRVRUI_PICKER_SUCCESS) load_image(a,path);
    else if(status!=SRVRUI_PICKER_CANCELLED) d->picker_failed=1;
    drawing_action(d,(struct desk_action){.flags=DESK_WIDGET_REDRAW});
    return 1;
}
static struct desk_action dispatch(struct app *a,SDL_Event *e) {
    int capture_before=a->ui.capture;
    int dragging=desk_ui_captured(a->host.ui) || a->host.ui->pending>=0;
    int menu=desk_ui_flyout_active(a->host.ui);
    struct desk_action r=srvrui_sdl3_event(&a->host,e);
    if(r.flags&SRVRUI_SDL3_ERROR) {
        char error[512]; SDL_strlcpy(error,SDL_GetError(),sizeof(error));
        fprintf(stderr,"SDL event %u video=%s: %s\n",e->type,SDL_GetCurrentVideoDriver(),error);
    }
    if(e->type==SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED && (r.flags&SRVRUI_SDL3_LAYOUT) &&
       !set_minimum(a->window,a->host.coordinate_scale)) {
        fprintf(stderr,"Window minimum size: %s\n",SDL_GetError());
        r.flags|=SRVRUI_SDL3_ERROR;
    }
    if((r.flags&SRVRUI_SDL3_LAYOUT) && layout_size(a,a->host.canvas.width,a->host.canvas.height)<0)
        r.flags|=SRVRUI_SDL3_ERROR;
    if(a->drawing_mode) {
        struct drawing *d=&a->drawing;
        int open_key=e->type==SDL_EVENT_KEY_DOWN && e->key.windowID==SDL_GetWindowID(a->window) &&
            e->key.scancode==SDL_SCANCODE_O && (e->key.mod&(SDL_KMOD_CTRL|SDL_KMOD_GUI)) &&
            !e->key.repeat && a->ui.active && !dragging;
        if((r.flags&DESK_WIDGET_ACTIVATED) && r.id>=DRAWING_MIN && r.id<=DRAWING_CLOSE) {
            r.flags|=srvrui_sdl3_chrome_command(&d->chrome,(enum srvrui_window_command)(r.id-DRAWING_MIN));
        } else if(!d->choosing && (open_key || (r.id==DRAWING_OPEN && (r.flags&DESK_WIDGET_ACTIVATED)))) {
            d->choosing=srvrui_sdl3_picker_start(&a->picker,a->window,a->chooser,a->chooser_data)==SRVRUI_PICKER_PENDING;
            d->picker_failed=!d->choosing;
            r.flags|=DESK_WIDGET_REDRAW;
        } else if(!d->choosing && e->type==SDL_EVENT_DROP_FILE && e->drop.windowID==SDL_GetWindowID(a->window)) {
            load_image(a,e->drop.data);
            r.flags|=DESK_WIDGET_REDRAW;
        } else if(!dragging && edit_waypoint(a,e)) r.flags|=DESK_WIDGET_REDRAW;
        drawing_action(d,r);
    } else if(a->collections_mode) {
        int escape=!dragging && e->type==SDL_EVENT_KEY_DOWN && e->key.windowID==SDL_GetWindowID(a->window) &&
            e->key.scancode==SDL_SCANCODE_ESCAPE && !e->key.repeat && a->host.ui->active;
        if(collections_action(&a->catalog,r,escape)) r.flags|=SRVRUI_SDL3_ERROR;
        if(r.flags&DESK_COLLECTION_REFRESH) a->refresh_due=SDL_GetTicks()+600;
        struct desk_ui *active=desk_pages_ui(&a->catalog.pages);
        if(active!=a->host.ui || escape) {
            a->host.ui=active;
            r.flags|=DESK_WIDGET_REDRAW;
            if(srvrui_sdl3_sync_text_input(&a->host)<0) r.flags|=SRVRUI_SDL3_ERROR;
        }
    } else if(a->pages_mode) {
        int keyboard=e->type==SDL_EVENT_KEY_DOWN && e->key.windowID==SDL_GetWindowID(a->window);
        unsigned shortcut=keyboard && !menu && !e->key.repeat && a->host.ui->active &&
            !(e->key.mod&(SDL_KMOD_CTRL|SDL_KMOD_GUI|SDL_KMOD_ALT)) ? (unsigned)e->key.scancode : 0;
        if(workspace_action(&a->workspace,&a->theme,r,shortcut,keyboard)) {
            SDL_SetError("Cannot open workspace command");
            r.flags|=SRVRUI_SDL3_ERROR;
        }
        struct desk_ui *active=desk_pages_ui(&a->workspace.pages);
        if(active!=a->host.ui || shortcut || menu!=desk_ui_flyout_active(active)) {
            a->host.ui=active;
            r.flags|=DESK_WIDGET_REDRAW;
            if(srvrui_sdl3_sync_text_input(&a->host)<0) r.flags|=SRVRUI_SDL3_ERROR;
        }
    } else if(a->settings_mode) {
        int escape=e->type==SDL_EVENT_KEY_DOWN && e->key.scancode==SDL_SCANCODE_ESCAPE &&
                   !e->key.repeat && a->host.ui->active;
        unsigned host_flags=r.flags&(SRVRUI_SDL3_LAYOUT|SRVRUI_SDL3_QUIT|SRVRUI_SDL3_ERROR);
        r=settings_action(&a->settings,&a->theme,r,escape);
        r.flags|=host_flags;
        struct desk_ui *active=desk_pages_ui(&a->settings.pages);
        int changed=active!=a->host.ui;
        a->host.ui=active;
        if((changed || (r.flags&DESK_UI_SCROLLED)) && srvrui_sdl3_sync_text_input(&a->host)<0)
            r.flags|=SRVRUI_SDL3_ERROR;
    } else action(a,r);
    if(r.flags&DESK_WIDGET_CHANGED) a->announcement_dirty=1;
    if(a->trace) {
        if(e->type==SDL_EVENT_MOUSE_BUTTON_DOWN || e->type==SDL_EVENT_MOUSE_BUTTON_UP)
            SDL_IOprintf(a->trace,"button type=%u x=%.2f y=%.2f button=%u capture=%d->%d action=%u flags=0x%x slider=%d text_length=%u\n",
                e->type,e->button.x,e->button.y,e->button.button,capture_before,a->ui.capture,r.id,r.flags,a->slider.value,(unsigned)a->text.length);
        else if(e->type==SDL_EVENT_MOUSE_MOTION)
            SDL_IOprintf(a->trace,"motion x=%.2f y=%.2f state=0x%x capture=%d->%d action=%u flags=0x%x slider=%d text_length=%u\n",
                e->motion.x,e->motion.y,e->motion.state,capture_before,a->ui.capture,r.id,r.flags,a->slider.value,(unsigned)a->text.length);
        if(r.flags&SRVRUI_SDL3_LAYOUT) trace_geometry(a,"resize");
        SDL_FlushIO(a->trace);
    }
    return r;
}
static int click(struct app *a,struct desk_rect r) {
    SDL_Event e; memset(&e,0,sizeof(e)); e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.windowID=SDL_GetWindowID(a->window); e.button.button=SDL_BUTTON_LEFT; e.button.x=(r.x+r.w/2)*a->host.coordinate_scale; e.button.y=(r.y+r.h/2)*a->host.coordinate_scale;
    if(dispatch(a,&e).flags&SRVRUI_SDL3_ERROR) return -1;
    e.type=SDL_EVENT_MOUSE_BUTTON_UP;
    return (dispatch(a,&e).flags&SRVRUI_SDL3_ERROR)?-1:0;
}
static int same_rect(struct desk_rect a,struct desk_rect b) {
    return a.x==b.x && a.y==b.y && a.w==b.w && a.h==b.h;
}
static int smoke_resize(struct app *a,int w,int h) {
    int native_w=scaled_size(w,a->host.coordinate_scale), native_h=scaled_size(h,a->host.coordinate_scale);
    if(!SDL_SetWindowSize(a->window,native_w,native_h)) return -1;
    (void)SDL_SyncWindow(a->window);
    SDL_Event e; memset(&e,0,sizeof(e)); e.type=SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
    e.window.windowID=SDL_GetWindowID(a->window);
    e.window.data1=native_w; e.window.data2=native_h;
    return (dispatch(a,&e).flags&SRVRUI_SDL3_ERROR)?-1:0;
}
static int smoke_shot(struct app *a,const char *dir,const char *name) {
    char path[1024];
    int length=snprintf(path,sizeof(path),"%s/%s-%s.ppm",dir,
        a->drawing_mode?"drawing":a->collections_mode?"collections":a->pages_mode?"pages":"settings",name);
    if(length<0 || length>=(int)sizeof(path) || paint(a)<0) return -1;
    return save_ppm(a,path);
}
static int smoke_key(struct app *a,SDL_Scancode code) {
    SDL_Event e; SDL_zero(e);
    e.type=SDL_EVENT_KEY_DOWN;
    e.key.windowID=SDL_GetWindowID(a->window);
    e.key.scancode=code;
    return (dispatch(a,&e).flags&SRVRUI_SDL3_ERROR)?-1:0;
}
static struct desk_action settings_wheel(struct app *a,int x,int y,float lines) {
    SDL_Event e; SDL_zero(e);
    e.type=SDL_EVENT_MOUSE_WHEEL;
    e.wheel.windowID=SDL_GetWindowID(a->window);
    e.wheel.mouse_x=x*a->host.coordinate_scale;
    e.wheel.mouse_y=y*a->host.coordinate_scale;
    e.wheel.y=lines;
    return dispatch(a,&e);
}
static int drag_event(struct app *a,SDL_EventType type,int x,int y) {
    SDL_Event e;
    SDL_zero(e);
    float scale=a->host.coordinate_scale;
    e.type=type;
    if(type==SDL_EVENT_MOUSE_MOTION) {
        e.motion.windowID=SDL_GetWindowID(a->window);
        e.motion.state=SDL_BUTTON_LMASK;
        e.motion.x=x*scale;
        e.motion.y=y*scale;
    } else {
        e.button.windowID=SDL_GetWindowID(a->window);
        e.button.button=SDL_BUTTON_LEFT;
        e.button.x=x*scale;
        e.button.y=y*scale;
    }
    return (dispatch(a,&e).flags&SRVRUI_SDL3_ERROR)?-1:0;
}
/* Compare the displayed incremental update to a fresh tiled repaint of the
 * entire diagram, zoomed image, and controls. Keep a guard after each row. */
static int drawing_matches(struct app *a) {
    const struct desk_canvas *full=&a->host.canvas;
    int w=desk_canvas_pixel_width(full),h=desk_canvas_pixel_height(full),stride=w+3;
    size_t bytes=(size_t)stride*h*sizeof(uint32_t);
    uint32_t *pixels=malloc(bytes);
    if(!pixels) return 0;
    memset(pixels,0xa5,bytes);
    struct desk_canvas tiled;
    int match=!desk_canvas_init_scaled(&tiled,pixels,full->width,full->height,stride,desk_canvas_scale(full));
    if(match) {
        for(int y=0;y<full->height;y+=97) for(int x=0;x<full->width;x+=113) {
            desk_clip(&tiled,rect(x,y,113,97));
            drawing_draw(&a->drawing,&tiled,&a->ui,&a->theme);
        }
        for(int y=0;y<h && match;y++) {
            uint32_t *row=pixels+(size_t)y*stride;
            if(memcmp(row,full->pixels+(size_t)y*full->stride,(size_t)w*sizeof(*row))) match=0;
            for(int x=w;x<stride;x++) if(row[x]!=0xa5a5a5a5u) match=0;
        }
    }
    free(pixels);
    return match && !a->drawing.failed;
}
/* Exercise the real Open button and poll path without showing a modal
 * system dialog in unattended smoke runs. */
static bool smoke_chooser(SDL_DialogFileCallback callback,void *request,SDL_Window *window,void *data) {
    const char *path=data;
    (void)window;
    if(!path) return false;
    const char *files[]={*path?path:NULL,NULL};
    callback(request,files,0);
    return true;
}
static int smoke_announcement(void *data,const char *text) {
    if(!strcmp(text,"Open..., button")) *(int *)data=1;
    return 1;
}
static int drawing_smoke(struct app *a,const char *dir) {
    struct drawing *d=&a->drawing;
#define VERIFY(expr) do { if(!(expr)) { fprintf(stderr,"Drawing check failed at %d: %s\n",__LINE__,#expr); return -1; } } while(0)
    VERIFY(SDL_CreateDirectory(dir) && d->image.pixels && d->image.fit && d->image.focused);
    VERIFY(!smoke_shot(a,dir,"guide") && drawing_matches(a));
    VERIFY(!smoke_key(a,SDL_SCANCODE_1) && d->image.scale==65536 && !d->image.fit);
    VERIFY(!smoke_key(a,SDL_SCANCODE_EQUALS) && d->image.scale==131072);
    int x=d->image.frame.x+120,y=d->image.frame.y+80;
    int old=d->image.offset_x;
    VERIFY(!drag_event(a,SDL_EVENT_MOUSE_BUTTON_DOWN,x,y) && d->image.dragging);
    VERIFY(!drag_event(a,SDL_EVENT_MOUSE_MOTION,x-44,y-25));
    VERIFY(!drag_event(a,SDL_EVENT_MOUSE_BUTTON_UP,x-44,y-25) && !d->image.dragging);
    if(d->image.width*2u>(unsigned)d->image.frame.w) VERIFY(d->image.offset_x>old);
    VERIFY(!smoke_shot(a,dir,"zoom") && drawing_matches(a));
    struct desk_rect map=d->map.frame;
    VERIFY(!click(a,rect(map.x+map.w/4,map.y+map.h/4,2,2)) && d->route.button.focused);
    struct desk_point moved=d->waypoint;
    VERIFY(moved.x<drawing_start.x && moved.y<drawing_start.y);
    VERIFY(!smoke_key(a,SDL_SCANCODE_RIGHT) && d->waypoint.x==moved.x+5);
    VERIFY(!paint(a) && drawing_matches(a));
    struct desk_image before;
    memcpy(&before,&d->image,sizeof before);
    SDL_Event e;
    SDL_zero(e);
    e.type=SDL_EVENT_DROP_FILE;
    e.drop.windowID=SDL_GetWindowID(a->window);
    e.drop.data="srvrui-missing-fixture/absent.bmp";
    VERIFY(!(dispatch(a,&e).flags&SRVRUI_SDL3_ERROR) && d->load_failed);
    VERIFY(!memcmp(&before,&d->image,sizeof before) && d->image.pixels==d->source.pixels);
    VERIFY(!smoke_shot(a,dir,"retained") && drawing_matches(a));
    VERIFY(!click(a,d->route.button.frame) && !d->route.checked && d->damage.count);
    VERIFY(!paint(a) && drawing_matches(a));
    VERIFY(!click(a,d->tools[0].frame) && d->image.fit);
    VERIFY(!sample_image(d));
    d->load_failed=0;
    VERIFY(!smoke_resize(a,420,500));
    VERIFY(!click(a,d->route.button.frame) && d->route.checked);
    VERIFY(d->waypoint.x==moved.x+5 && d->waypoint.y==moved.y);
    VERIFY(!smoke_key(a,SDL_SCANCODE_BACKSPACE) && d->waypoint.x==drawing_start.x &&
           d->waypoint.y==drawing_start.y);
    VERIFY(!smoke_shot(a,dir,"compact") && drawing_matches(a));
    for(unsigned style=1;style<=2;style++) {
        VERIFY(!desk_theme_configure_style(&a->theme,style,0,1,16));
        desk_damage_add(&d->damage,d->bounds);
        VERIFY(!paint(a) && drawing_matches(a));
    }
    a->chooser=smoke_chooser;
    int announced=0, inject=!srvrui_sdl3_access_available(&a->access);
    if(inject) VERIFY(srvrui_sdl3_access_init(&a->access,smoke_announcement,&announced));
    const uint32_t *original=d->image.pixels;
    VERIFY(!click(a,d->open.frame) && d->picker_failed && !d->choosing && d->image.pixels==original);
    a->chooser_data="";
    VERIFY(!click(a,d->open.frame) && d->choosing && !paint(a) && drawing_matches(a));
    if(inject) {
        VERIFY(announced);
        srvrui_sdl3_access_destroy(&a->access);
    }
    VERIFY(poll_picker(a,0) && !d->choosing && !d->picker_failed && d->image.pixels==original);
    a->chooser_data="srvrui-missing-fixture/absent.bmp";
    VERIFY(!click(a,d->open.frame) && poll_picker(a,0) && d->load_failed && d->image.pixels==original);
    char path[1024];
    int n=snprintf(path,sizeof path,"%s/drawing-sample.bmp",dir);
    VERIFY(n>0 && (size_t)n<sizeof path);
    SDL_Surface *sample=SDL_CreateSurface(16,12,SDL_PIXELFORMAT_XRGB8888);
    VERIFY(sample);
    int saved=SDL_SaveBMP(sample,path);
    SDL_DestroySurface(sample);
    VERIFY(saved);
    a->chooser_data=path;
    VERIFY(!click(a,d->open.frame) && poll_picker(a,0) && !d->load_failed && d->image.focused);
    VERIFY(d->image.width==16 && d->image.height==12 && !paint(a) && drawing_matches(a));
    VERIFY(!click(a,d->open.frame) && d->choosing);
    VERIFY(poll_picker(a,1) && !d->choosing && d->open.focused);
    SDL_zero(e);
    e.type=SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED;
    e.window.windowID=SDL_GetWindowID(a->window);
    unsigned flags=dispatch(a,&e).flags;
    VERIFY((flags&SRVRUI_SDL3_LAYOUT) && !(flags&SRVRUI_SDL3_ERROR));
    VERIFY(!paint(a) && drawing_matches(a) && d->image.width==16);
    if(d->chrome.host) {
        VERIFY(srvrui_sdl3_chrome_hit(&d->chrome,30,20)==SDL_HITTEST_DRAGGABLE);
        VERIFY(srvrui_sdl3_chrome_hit(&d->chrome,d->open.frame.x+2,20)==SDL_HITTEST_NORMAL);
        desk_ui_focus(&a->ui,DRAWING_CLOSE);
        SDL_zero(e);
        e.type=SDL_EVENT_KEY_DOWN;
        e.key.windowID=SDL_GetWindowID(a->window);
        e.key.scancode=SDL_SCANCODE_RETURN;
        VERIFY(dispatch(a,&e).flags&SRVRUI_SDL3_QUIT);
    }
    printf("Drawing smoke passed (video=%s, scale=%u, chrome=%s)\n",SDL_GetCurrentVideoDriver(),
        desk_canvas_scale(&a->host.canvas),d->chrome.host?"custom":"native");
#undef VERIFY
    return 0;
}
static int collections_smoke(struct app *a,const char *dir) {
    struct collections *s=&a->catalog;
    struct desk_collection *c=&s->view.collection;
#define VERIFY(expr) do { if(!(expr)) { fprintf(stderr,"Collection check failed at %d: %s\n",__LINE__,#expr); return -1; } } while(0)
#define KEY(code) VERIFY(!smoke_key(a,SDL_SCANCODE_##code))
#define POINTER(type,x,y) VERIFY(!drag_event(a,SDL_EVENT_MOUSE_##type,x,y))
    VERIFY(SDL_CreateDirectory(dir) && c->focus_id==1 && s->view.focused);
    KEY(SPACE);
    KEY(END);
    KEY(SPACE);
    VERIFY(c->focus_id==RECORDINGS && c->selection_count==2 && c->offset>0);
    VERIFY(!click(a,s->tools[1].frame) && s->reverse && c->focus_id==RECORDINGS);
    VERIFY(desk_collection_selected(c,1) && desk_collection_selected(c,RECORDINGS));
    VERIFY(!click(a,s->tools[3].frame) && c->columns==2);
    VERIFY(!smoke_shot(a,dir,"grid"));
    VERIFY(!click(a,s->tools[2].frame) && c->used==2);
    VERIFY(!click(a,c->slots[0].frame) && c->used==1 && c->focus_id==1);
    VERIFY(!click(a,c->slots[0].frame) && !c->used && !c->has_focus);
    VERIFY(!smoke_shot(a,dir,"empty"));
    for(int i=1;i<=3;i++) VERIFY(!click(a,s->tools[i].frame));
    VERIFY(!s->grid && !s->reverse && !s->filtered);
    struct desk_rect row=c->slots[1].frame;
    int x=row.x+230,y=row.y+26;
    VERIFY(!click(a,row) && c->selection_count==1 && c->focus_id==1);
    VERIFY(!smoke_shot(a,dir,"library"));
    POINTER(BUTTON_DOWN,x,y);
    VERIFY(!desk_ui_captured(&a->ui));
    POINTER(MOTION,x-100,y);
    VERIFY(desk_ui_captured(&a->ui));
    KEY(ESCAPE);
    POINTER(BUTTON_UP,x-100,y);
    VERIFY(!s->view.gesture.revealed && !desk_ui_captured(&a->ui) && s->pages.count==1);
    POINTER(BUTTON_DOWN,x,y);
    POINTER(MOTION,x-100,y);
    POINTER(BUTTON_UP,x-100,y);
    VERIFY(s->view.gesture.revealed && !smoke_shot(a,dir,"swipe"));
    VERIFY(!click(a,rect(row.x+row.w-70,y-10,60,20)) && s->pages.count==2 && s->record==1);
    VERIFY(!smoke_shot(a,dir,"detail"));
    struct desk_rect card=s->carousel.frame;
    POINTER(BUTTON_DOWN,card.x+card.w-30,card.y+40);
    POINTER(MOTION,card.x+60,card.y+40);
    POINTER(BUTTON_UP,card.x+60,card.y+40);
    VERIFY(s->carousel.position==1);
    KEY(RIGHT);
    VERIFY(s->carousel.position==2);
    VERIFY(!click(a,s->options[0].check.button.frame) && s->settings[0]==1);
    KEY(ESCAPE);
    VERIFY(s->pages.count==1 && s->view.focused && c->focus_id==1);
    POINTER(BUTTON_DOWN,x,y);
    POINTER(MOTION,x,y+86);
    POINTER(BUTTON_UP,x,y+86);
    KEY(F5);
    VERIFY(s->requests==1 && s->view.gesture.busy && !smoke_shot(a,dir,"refresh"));
    KEY(ESCAPE);
    VERIFY(!s->view.gesture.busy && !s->updates);
    KEY(F5);
    collections_finish_refresh(s,0);
    VERIFY(!s->view.gesture.busy && s->requests==2 && s->updates==1);
    VERIFY(settings_wheel(a,x,y,-5).flags&DESK_WIDGET_REDRAW);
    VERIFY(c->offset>0 && !smoke_resize(a,420,500));
    KEY(END);
    int offset=c->offset;
    KEY(RETURN);
    VERIFY(s->record==RECORDINGS && !s->options[0].check.checked);
    KEY(ESCAPE);
    VERIFY(c->offset==offset && c->focus_id==RECORDINGS && s->view.focused && s->peak<=VIEW_POOL);
    VERIFY(!smoke_shot(a,dir,"compact"));
    printf("Collections smoke passed (video=%s, records=%d, peak=%d, pool=%d)\n",
           SDL_GetCurrentVideoDriver(),RECORDINGS,s->peak,VIEW_POOL);
#undef POINTER
#undef KEY
#undef VERIFY
    return 0;
}
static int pages_smoke(struct app *a,const char *dir) {
    struct workspace *w=&a->workspace;
#define CHECK_PAGE(expr) do { if(!(expr)) { fprintf(stderr,"Page check failed at %d: %s\n",__LINE__,#expr); return -1; } } while(0)
#define PRESS(code) CHECK_PAGE(!smoke_key(a,SDL_SCANCODE_##code))
    CHECK_PAGE(SDL_CreateDirectory(dir));
    PRESS(END);
    int offset=w->list.scroll.offset,selected=w->list.selected;
    CHECK_PAGE(offset>0 && selected==w->list.count-1 && w->list.focused);
    CHECK_PAGE(!smoke_shot(a,dir,"library"));
    PRESS(RETURN);
    CHECK_PAGE(desk_pages_active(&w->pages)==DETAIL_PAGE && w->tabs.focused);
    CHECK_PAGE(!smoke_shot(a,dir,"overview"));
    PRESS(RIGHT);
    CHECK_PAGE(w->pages.tab==SETTINGS_TAB);
    PRESS(TAB);
    PRESS(RETURN);
    CHECK_PAGE(desk_pages_active(&w->pages)==SCHEDULE_PANEL && !w->detail.active);
    PRESS(DOWN);
    PRESS(RETURN);
    CHECK_PAGE(w->schedule.value.item==3 && w->schedule.button.focused);
    PRESS(F10);
    PRESS(RIGHT);
    CHECK_PAGE(w->flyout.depth==2);
    CHECK_PAGE(!smoke_shot(a,dir,"submenu"));
    PRESS(RETURN);
    CHECK_PAGE(desk_pages_active(&w->pages)==RESET_PANEL && !w->detail.active);
    CHECK_PAGE(!smoke_shot(a,dir,"dialog"));
    CHECK_PAGE(!click(a,w->toolbar.buttons[0].frame) && !w->toolbar.buttons[0].armed);
    PRESS(ESCAPE);
    CHECK_PAGE(w->schedule.value.item==3 && w->schedule.button.focused && w->detail.active);
    CHECK_PAGE(!click(a,w->apply.frame) && w->records[selected].schedule==3);
    CHECK_PAGE(!click(a,w->toolbar.buttons[1].frame));
    CHECK_PAGE(desk_pages_active(&w->pages)==DRAWER_PANEL && w->destinations[1].focused);
    CHECK_PAGE(!smoke_shot(a,dir,"drawer"));
    CHECK_PAGE(!click(a,w->destinations[0].frame) && w->pages.tab==OVERVIEW_TAB);
    CHECK_PAGE(!click(a,w->edit.frame) && w->pages.tab==SETTINGS_TAB);
    PRESS(F2);
    CHECK_PAGE(w->prompt.edit.focused && a->host.text_active);
    SDL_Event e; SDL_zero(e);
    e.type=SDL_EVENT_TEXT_INPUT;
    e.text.windowID=SDL_GetWindowID(a->window);
    e.text.text="New workspace";
    CHECK_PAGE(!(dispatch(a,&e).flags&SRVRUI_SDL3_ERROR));
    CHECK_PAGE(!strcmp(w->prompt.text.data,"New workspace"));
    PRESS(ESCAPE);
    CHECK_PAGE(!strcmp(w->rows[selected].label,items[selected].label));
    CHECK_PAGE(!click(a,w->toolbar.buttons[3].frame) && w->palette.query.focused);
    e.text.text="rename";
    CHECK_PAGE(!(dispatch(a,&e).flags&SRVRUI_SDL3_ERROR));
    CHECK_PAGE(w->palette.list.count==1 && !smoke_shot(a,dir,"find"));
    PRESS(RETURN);
    CHECK_PAGE(w->prompt.edit.focused);
    PRESS(ESCAPE);
    CHECK_PAGE(!smoke_resize(a,420,500) && w->toolbar.overflow_count);
    CHECK_PAGE(!click(a,w->toolbar.more.frame) && w->flyout.depth==1);
    CHECK_PAGE(!smoke_shot(a,dir,"overflow"));
    struct desk_popup *root=&w->flyout.levels[0];
    CHECK_PAGE(!click(a,desk_popup_row(root,root->count-1)) && w->flyout.depth==2);
    CHECK_PAGE(!click(a,desk_popup_row(&w->flyout.levels[1],0)) && w->flyout.depth==3);
    CHECK_PAGE(!click(a,desk_popup_row(&w->flyout.levels[2],0)));
    CHECK_PAGE(desk_pages_active(&w->pages)==RESET_PANEL && !click(a,w->dialog.buttons[0].frame));
    CHECK_PAGE(!smoke_shot(a,dir,"compact"));
    CHECK_PAGE(!smoke_resize(a,900,650) && w->toolbar.overflow_count==0);
    CHECK_PAGE(!click(a,w->notifications.check.button.frame));
    PRESS(ESCAPE);
    CHECK_PAGE(desk_pages_active(&w->pages)==DISCARD_PANEL);
    PRESS(ESCAPE);
    CHECK_PAGE(w->notifications.check.button.focused && !w->notifications.check.checked);
    CHECK_PAGE(!click(a,w->revert.frame) && w->notifications.check.checked);
    PRESS(ESCAPE);
    CHECK_PAGE(desk_pages_active(&w->pages)==LIBRARY_PAGE && w->list.focused);
    CHECK_PAGE(w->list.selected==selected && w->list.scroll.offset==offset);
    PRESS(RETURN);
    CHECK_PAGE(w->schedule.value.item==3 && w->pages.tab==OVERVIEW_TAB);
    CHECK_PAGE(!click(a,w->toolbar.buttons[0].frame) && w->list.focused);
    PRESS(RETURN);
    PRESS(F2);
    e.text.text="Archive";
    CHECK_PAGE(!(dispatch(a,&e).flags&SRVRUI_SDL3_ERROR));
    PRESS(RETURN);
    CHECK_PAGE(!strcmp(w->rows[selected].label,"Archive") && !a->host.text_active);
    PRESS(F10);
    PRESS(RIGHT);
    PRESS(RETURN);
    CHECK_PAGE(desk_pages_active(&w->pages)==RESET_PANEL && !click(a,w->dialog.buttons[1].frame));
    CHECK_PAGE(w->pages.tab==SETTINGS_TAB && w->schedule.value.item==1);
    PRESS(ESCAPE);
    CHECK_PAGE(desk_pages_active(&w->pages)==DISCARD_PANEL && !click(a,w->dialog.buttons[1].frame));
    CHECK_PAGE(w->list.focused && w->records[selected].schedule==3 && w->records[selected].notifications);
    printf("Pages smoke passed (video=%s)\n",SDL_GetCurrentVideoDriver());
#undef PRESS
#undef CHECK_PAGE
    return 0;
}
static int settings_smoke(struct app *a,const char *dir) {
    struct settings *s=&a->settings;
    struct desk_viewport *v=&s->view;
    a->phase=480;
#define CHECK_SETTINGS(expr) do { if(!(expr)) { fprintf(stderr,"Settings check failed at %d: %s\n",__LINE__,#expr); return -1; } } while(0)
    CHECK_SETTINGS(SDL_CreateDirectory(dir));
    CHECK_SETTINGS(!s->compact && s->fields[0].x>s->labels[0].x);
    CHECK_SETTINGS(!smoke_shot(a,dir,"wide"));
    CHECK_SETTINGS(!smoke_resize(a,420,500));
    CHECK_SETTINGS(s->compact && v->vertical.offset==0 && desk_scrollbar_limit(&v->vertical)>0);
    CHECK_SETTINGS(s->actions[2].y>s->actions[0].y && s->fields[0].y>s->labels[0].y);
    CHECK_SETTINGS(!smoke_shot(a,dir,"compact"));
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && s->clear.button.focused);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_RETURN) && s->text.length==0);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && !smoke_key(a,SDL_SCANCODE_SPACE));
    CHECK_SETTINGS(!s->motion.check.checked);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && !smoke_key(a,SDL_SCANCODE_UP));
    CHECK_SETTINGS(s->copies.value==4);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && !smoke_key(a,SDL_SCANCODE_RIGHT));
    CHECK_SETTINGS(s->spacing.value==130);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB));
    struct desk_rect list=s->startup.frame;
    CHECK_SETTINGS(list.y>=v->clip.y && list.y+list.h<=v->clip.y+v->clip.h);
    desk_scrollbar_set(&s->startup.scroll,desk_scrollbar_limit(&s->startup.scroll)-5);
    int before=v->vertical.offset;
    struct desk_action wheel=settings_wheel(a,list.x+16,list.y+18,-1);
    CHECK_SETTINGS(wheel.id==STARTUP && (wheel.flags&DESK_UI_SCROLLED));
    CHECK_SETTINGS(v->vertical.offset==before+27);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && s->pickers[0].button.focused);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_RETURN) && s->popup.field==&s->pickers[0]);
    CHECK_SETTINGS(!a->ui.active && a->host.ui==&s->popup.ui);
    CHECK_SETTINGS(s->popup.draft.choices.list.scroll.viewport==s->popup.draft.choices.list.scroll.content);
    CHECK_SETTINGS(!smoke_shot(a,dir,"schedule"));
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_DOWN) && !smoke_key(a,SDL_SCANCODE_ESCAPE));
    CHECK_SETTINGS(!s->popup.field && s->pickers[0].value.item==2 && s->pickers[0].button.focused);
    CHECK_SETTINGS(!click(a,s->pickers[0].button.frame) && s->popup.field);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_DOWN) && !click(a,s->popup.accept.frame));
    CHECK_SETTINGS(s->pickers[0].value.item==3 && a->ui.active);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && !smoke_key(a,SDL_SCANCODE_RETURN));
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_RIGHT) && s->popup.draft.calendar.selected.day==29);
    CHECK_SETTINGS(!smoke_resize(a,900,650) && s->popup.field && !a->ui.active);
    CHECK_SETTINGS(!click(a,s->clear.button.frame) && s->popup.field && !s->clear.button.focused);
    CHECK_SETTINGS(!smoke_resize(a,420,500) && s->popup.draft.calendar.selected.day==29);
    CHECK_SETTINGS(s->popup.draft.calendar.focused);
    CHECK_SETTINGS(!smoke_shot(a,dir,"date"));
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_RETURN) && s->pickers[1].value.date.day==29);
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB) && !smoke_key(a,SDL_SCANCODE_SPACE));
    CHECK_SETTINGS(s->popup.field==&s->pickers[2]);
    for(int i=0;i<9;i++) CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_DOWN));
    CHECK_SETTINGS(!smoke_shot(a,dir,"time"));
    for(int i=0;i<3;i++) CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB));
    CHECK_SETTINGS(s->popup.accept.focused && !smoke_key(a,SDL_SCANCODE_RETURN));
    CHECK_SETTINGS(!s->popup.field && s->pickers[2].value.time.hour==0);
    for(int i=0;i<3;i++) CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_TAB));
    struct desk_rect last=s->buttons[2].frame;
    CHECK_SETTINGS(s->buttons[2].focused && last.y+last.h<=v->clip.y+v->clip.h);
    CHECK_SETTINGS(!smoke_shot(a,dir,"actions"));
    CHECK_SETTINGS(!smoke_key(a,SDL_SCANCODE_RETURN) && s->saved.copies==4);
    CHECK_SETTINGS(!click(a,s->buttons[0].frame) && s->copies.value==3);
    CHECK_SETTINGS(s->pickers[2].value.time.hour==9 && s->pickers[0].value.item==2);
    CHECK_SETTINGS(!click(a,s->buttons[1].frame) && s->copies.value==4);
    CHECK_SETTINGS(s->pickers[2].value.time.hour==0 && s->pickers[1].value.date.day==29 &&
                   s->pickers[0].value.item==3 && !s->text.length);
    /* Scroll the last button halfway past the clip, then click its hidden edge. */
    last=s->buttons[2].frame;
    int delta=v->clip.y+v->clip.h-last.y-last.h/2;
    CHECK_SETTINGS(settings_wheel(a,v->clip.x+2,v->clip.y+2,delta/32.0f).flags&DESK_UI_SCROLLED);
    last=s->buttons[2].frame;
    CHECK_SETTINGS(last.y<v->clip.y+v->clip.h && last.y+last.h>v->clip.y+v->clip.h);
    const char *status=s->message;
    CHECK_SETTINGS(!click(a,rect(last.x,last.y+last.h-6,last.w,4)) && s->message==status);
    CHECK_SETTINGS(!smoke_resize(a,900,650) && s->copies.value==4 && !v->vertical.offset);
    printf("Settings smoke passed (video=%s)\n",SDL_GetCurrentVideoDriver());
#undef CHECK_SETTINGS
    return 0;
}
static int smoke(struct app *a,const char *dir) {
    if(!SDL_CreateDirectory(dir)) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    if(layout_size(a,900,650)<0 || !same_rect(a->edit.frame,rect(20,183,424,368)) ||
       !same_rect(a->list.frame,rect(456,183,424,368)) ||
       !same_rect(a->panels[0].caption,rect(20,163,424,20)) ||
       !same_rect(a->panels[1].caption,rect(456,163,424,20)) ||
       !same_rect(a->check.button.frame,rect(20,126,145,28)) ||
       !same_rect(a->slider.frame,rect(185,126,695,28))) {
        fprintf(stderr,"Smoke default geometry mismatch\n"); return -1;
    }
    if(layout_size(a,a->host.canvas.width,a->host.canvas.height)<0) return -1;
    desk_text_buffer_select(&a->text,0,7);
    size_t anchor=a->text.anchor, caret=a->text.caret; int scroll=a->list.scroll.offset;
    for(int i=0;i<3;i++) {
        if(click(a,a->themes[i].button.frame)<0 || a->appearance.selected!=(size_t)i ||
           a->theme.style!=(enum desk_theme_style)i || a->text.anchor!=anchor ||
           a->text.caret!=caret || a->list.scroll.offset!=scroll) {
            fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1;
        }
        char path[1024]; if(snprintf(path,sizeof(path),"%s/showcase-%s.ppm",dir,names[i]) >= (int)sizeof(path)) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; } if(paint(a)<0 || save_ppm(a,path)<0) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    }
    if(click(a,a->check.button.frame)<0 || !a->check.checked || click(a,a->button.frame)<0 || a->clicks!=1) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    if(click(a,a->list.frame)<0 || a->list.selected<0) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    struct desk_rect thumb=desk_slider_thumb(&a->slider); SDL_Event drag; memset(&drag,0,sizeof(drag));
    drag.type=SDL_EVENT_MOUSE_BUTTON_DOWN; drag.button.windowID=SDL_GetWindowID(a->window); drag.button.button=SDL_BUTTON_LEFT;
    drag.button.x=(thumb.x+thumb.w/2)*a->host.coordinate_scale; drag.button.y=(thumb.y+thumb.h/2)*a->host.coordinate_scale;
    int old=a->slider.value; dispatch(a,&drag);
    memset(&drag,0,sizeof(drag)); drag.type=SDL_EVENT_MOUSE_MOTION; drag.motion.windowID=SDL_GetWindowID(a->window); drag.motion.state=SDL_BUTTON_LMASK;
    drag.motion.x=(a->slider.frame.x+a->slider.frame.w-5)*a->host.coordinate_scale; drag.motion.y=(thumb.y+thumb.h/2)*a->host.coordinate_scale; dispatch(a,&drag);
    if(a->slider.value==old) { fprintf(stderr,"Smoke drag did not change slider\n"); return -1; }
    float release_x=drag.motion.x, release_y=drag.motion.y;
    memset(&drag,0,sizeof(drag)); drag.type=SDL_EVENT_MOUSE_BUTTON_UP; drag.button.windowID=SDL_GetWindowID(a->window); drag.button.button=SDL_BUTTON_LEFT; drag.button.x=release_x; drag.button.y=release_y; dispatch(a,&drag);
    memset(&drag,0,sizeof(drag)); drag.type=SDL_EVENT_MOUSE_BUTTON_DOWN; drag.button.windowID=SDL_GetWindowID(a->window); drag.button.button=SDL_BUTTON_LEFT;
    drag.button.x=(a->button.frame.x+10)*a->host.coordinate_scale; drag.button.y=(a->button.frame.y+10)*a->host.coordinate_scale; dispatch(a,&drag);
    drag.type=SDL_EVENT_MOUSE_BUTTON_UP; drag.button.x=0; drag.button.y=0; dispatch(a,&drag);
    if(a->clicks!=1 || a->ui.capture!=-1) { fprintf(stderr,"Smoke outside release did not cancel button\n"); return -1; }
    if(click(a,a->edit.frame)<0) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    size_t length=a->text.length;
    SDL_Event e;
    SDL_zero(e);
    e.type=SDL_EVENT_TEXT_EDITING;
    e.edit.windowID=SDL_GetWindowID(a->window);
    e.edit.text=" Caf\xc3\xa9";
    e.edit.start=4; e.edit.length=1;
    char preedit_path[1024];
    int n=snprintf(preedit_path,sizeof preedit_path,"%s/showcase-preedit.ppm",dir);
    if(n<=0 || (size_t)n>=sizeof preedit_path || !(dispatch(a,&e).flags&DESK_WIDGET_REDRAW) ||
       !a->host.composing || a->text.length!=length || paint(a)<0 || save_ppm(a,preedit_path)<0) return -1;
    SDL_zero(e); e.type=SDL_EVENT_TEXT_INPUT; e.text.windowID=SDL_GetWindowID(a->window); e.text.text="X"; dispatch(a,&e);
    if(a->host.composing || a->host.preedit) return -1;
    if(a->text.length!=length+1) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    memset(&e,0,sizeof(e)); e.type=SDL_EVENT_KEY_DOWN; e.key.windowID=SDL_GetWindowID(a->window); e.key.scancode=SDL_SCANCODE_Z; e.key.mod=SDL_KMOD_CTRL; dispatch(a,&e);
    if(a->text.length!=length) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    int previous_width=a->host.canvas.width;
    if(smoke_resize(a,420,500)<0) return -1;
    char path[1024]; if(snprintf(path,sizeof(path),"%s/showcase-compact.ppm",dir) >= (int)sizeof(path)) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    if(a->host.canvas.width>=previous_width || a->host.canvas.width<420 || a->host.canvas.height<500) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    if(layout_size(a,420,500)<0 || !same_rect(a->edit.frame,rect(20,183,380,91)) ||
       !same_rect(a->list.frame,rect(20,304,380,91)) ||
       !same_rect(a->panels[0].caption,rect(20,163,380,20)) ||
       !same_rect(a->panels[1].caption,rect(20,284,380,20)) ||
       !same_rect(a->check.button.frame,rect(20,126,145,28)) ||
       !same_rect(a->slider.frame,rect(185,126,215,28))) {
        fprintf(stderr,"Smoke compact geometry mismatch\n"); return -1;
    }
    if(layout_size(a,a->host.canvas.width,a->host.canvas.height)<0) return -1;
    memset(&e,0,sizeof(e)); e.type=SDL_EVENT_MOUSE_WHEEL; e.wheel.windowID=SDL_GetWindowID(a->window); e.wheel.mouse_x=(a->list.frame.x+30)*a->host.coordinate_scale; e.wheel.mouse_y=(a->list.frame.y+30)*a->host.coordinate_scale; e.wheel.y=-2; dispatch(a,&e);
    scroll=a->list.scroll.offset; if(scroll<=0) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    anchor=a->text.anchor; caret=a->text.caret;
    if(click(a,a->themes[0].button.frame)<0 || a->appearance.selected!=0 || a->list.scroll.offset!=scroll || a->text.anchor!=anchor || a->text.caret!=caret) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    if(paint(a)<0 || save_ppm(a,path)<0) { fprintf(stderr,"Smoke check failed at line %d\n",__LINE__); return -1; }
    /* Exercise logical layout separately from window-manager size rounding. */
    int saved_w=a->host.canvas.width, saved_h=a->host.canvas.height;
    for(int w=699;w<=701;w++) {
        if(layout_size(a,w,650)<0) return -1;
        int col=(w-40-12)/2;
        struct desk_rect edit=w<700?rect(20,183,w-40,166):rect(20,183,col,368);
        struct desk_rect list=w<700?rect(20,379,w-40,166):rect(20+col+12,183,w-40-col-12,368);
        if(!same_rect(a->edit.frame,edit) || !same_rect(a->list.frame,list) ||
           !same_rect(a->panels[0].caption,rect(edit.x,edit.y-20,edit.w,20)) ||
           !same_rect(a->panels[1].caption,rect(list.x,list.y-20,list.w,20))) {
            fprintf(stderr,"Smoke breakpoint geometry mismatch at %d\n",w); return -1;
        }
    }
    if(layout_size(a,saved_w,saved_h)<0) return -1;

    /* The panel captions do not participate in keyboard traversal. */
    desk_ui_focus(&a->ui,SILVER);
    for(unsigned id=AERO;id<=BUTTON;id++) {
        memset(&e,0,sizeof(e)); e.type=SDL_EVENT_KEY_DOWN; e.key.windowID=SDL_GetWindowID(a->window); e.key.scancode=SDL_SCANCODE_TAB;
        if((dispatch(a,&e).flags&SRVRUI_SDL3_ERROR) || a->ui.focus<0 || a->ui.controls[a->ui.focus].id!=id) {
            fprintf(stderr,"Smoke tab order mismatch at %u\n",id); return -1;
        }
    }
    desk_ui_focus(&a->ui,EDIT);
    desk_text_buffer_select(&a->text,a->text.length,a->text.length);
    size_t before=a->text.length;
    memset(&e,0,sizeof(e)); e.type=SDL_EVENT_TEXT_INPUT; e.text.windowID=SDL_GetWindowID(a->window); e.text.text="Q"; dispatch(a,&e);
    desk_text_buffer_select(&a->text,before,before+1);
    anchor=a->text.anchor; caret=a->text.caret;
    int selected=a->list.selected;
    desk_scrollbar_set(&a->list.scroll,desk_scrollbar_limit(&a->list.scroll));
    int old_scroll=a->list.scroll.offset, old_view=a->list.frame.h;
    if(old_scroll<=0 || smoke_resize(a,900,650)<0) return -1;
    if(!strcmp(SDL_GetCurrentVideoDriver(),"dummy") &&
       (a->host.canvas.width<=saved_w || a->host.canvas.height<=saved_h || a->list.frame.h<=old_view)) {
        fprintf(stderr,"Smoke resize did not enlarge dummy viewport\n"); return -1;
    }
    if(a->list.frame.h>old_view) {
        int limit=desk_scrollbar_limit(&a->list.scroll);
        int expected=old_scroll<limit?old_scroll:limit;
        if(a->list.scroll.offset!=expected || (!strcmp(SDL_GetCurrentVideoDriver(),"dummy") && expected>=old_scroll)) {
            fprintf(stderr,"Smoke resize did not clamp scroll\n"); return -1;
        }
    }
    if(a->text.length!=before+1 || a->text.data[before]!='Q' || a->text.anchor!=anchor || a->text.caret!=caret ||
       a->list.selected!=selected || a->ui.focus<0 || a->ui.controls[a->ui.focus].id!=EDIT ||
       !desk_text_buffer_can_undo(&a->text,0) || a->list.scroll.offset<0 ||
       a->list.scroll.offset>desk_scrollbar_limit(&a->list.scroll) ||
       a->edit.vertical.offset<0 || a->edit.vertical.offset>desk_scrollbar_limit(&a->edit.vertical) ||
       a->edit.horizontal.offset<0 || a->edit.horizontal.offset>desk_scrollbar_limit(&a->edit.horizontal)) {
        fprintf(stderr,"Smoke editing state lost on resize\n"); return -1;
    }
    memset(&e,0,sizeof(e)); e.type=SDL_EVENT_KEY_DOWN; e.key.windowID=SDL_GetWindowID(a->window); e.key.scancode=SDL_SCANCODE_Z; e.key.mod=SDL_KMOD_CTRL; dispatch(a,&e);
    if(a->text.length!=before) { fprintf(stderr,"Smoke undo after resize failed\n"); return -1; }

    if(smoke_resize(a,saved_w,saved_h)<0) return -1;
    memset(&e,0,sizeof(e)); e.type=SDL_EVENT_MOUSE_BUTTON_DOWN; e.button.windowID=SDL_GetWindowID(a->window); e.button.button=SDL_BUTTON_LEFT;
    e.button.x=(a->button.frame.x+10)*a->host.coordinate_scale; e.button.y=(a->button.frame.y+10)*a->host.coordinate_scale; dispatch(a,&e);
    if(a->ui.capture<0) { fprintf(stderr,"Smoke drag capture failed\n"); return -1; }
    if(smoke_resize(a,900,650)<0) return -1;
    if(a->ui.capture!=-1) { fprintf(stderr,"Smoke resize did not cancel capture\n"); return -1; }
    if(smoke_resize(a,saved_w,saved_h)<0) return -1;
    e.type=SDL_EVENT_MOUSE_BUTTON_UP; e.button.x=0; e.button.y=0; dispatch(a,&e);
    if(a->clicks!=1) { fprintf(stderr,"Smoke cancelled release activated button\n"); return -1; }
    printf("Smoke passed; wrote showcase-{Silver,Aero,Aqua,compact}.ppm (video=%s)\n",SDL_GetCurrentVideoDriver()); return 0;
}
int main(int argc,char **argv) {
    const char *smoke_path=NULL,*trace_path=NULL;unsigned density=1;
    int settings_mode=0,pages_mode=0,collections_mode=0,drawing_mode=0,titlebar=0,speak=0;
    const char *image_path=NULL;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--smoke") && i+1<argc)smoke_path=argv[++i];
        else if(!strcmp(argv[i],"--trace") && i+1<argc)trace_path=argv[++i];
        else if(!strcmp(argv[i],"--density") && i+1<argc && (!strcmp(argv[i+1],"1") || !strcmp(argv[i+1],"2")))density=(unsigned)(argv[++i][0]-'0');
        else if(!strcmp(argv[i],"--settings")) settings_mode=1;
        else if(!strcmp(argv[i],"--pages")) pages_mode=1;
        else if(!strcmp(argv[i],"--collections")) collections_mode=1;
        else if(!strcmp(argv[i],"--drawing")) drawing_mode=1;
        else if(!strcmp(argv[i],"--titlebar")) titlebar=drawing_mode=1;
        else if(!strcmp(argv[i],"--speak")) speak=1;
        else if(!strcmp(argv[i],"--image") && i+1<argc) { drawing_mode=1; image_path=argv[++i]; }
        else { fprintf(stderr,"Usage: %s [--settings | --pages | --collections | --drawing [--titlebar] [--image FILE.bmp]] [--speak] [--density 1|2] [--smoke OUTPUT_DIRECTORY | --trace LOG_PATH]\n",argv[0]);return 2; }
    }
    if((smoke_path && trace_path) || settings_mode+pages_mode+collections_mode+drawing_mode>1)return 2;
    struct app a; if(init(&a,settings_mode,pages_mode,collections_mode,drawing_mode,image_path,titlebar,speak)<0) { fprintf(stderr,"SDL showcase init: %s\n",SDL_GetError()); close_app(&a); return 1; }
    if(srvrui_sdl3_set_density(&a.host,density)<0) { fprintf(stderr,"SDL showcase density: %s\n",SDL_GetError());close_app(&a);return 1; }
    if(trace_path) {
        a.trace=SDL_IOFromFile(trace_path,"wb");
        if(!a.trace) { fprintf(stderr,"trace: %s\n",SDL_GetError()); close_app(&a); return 1; }
        trace_geometry(&a,"init");
        SDL_IOprintf(a.trace,"video=%s\n",SDL_GetCurrentVideoDriver());
        SDL_FlushIO(a.trace);
    }
    if(smoke_path) {
        int result=drawing_mode?drawing_smoke(&a,smoke_path):collections_mode?collections_smoke(&a,smoke_path):pages_mode?pages_smoke(&a,smoke_path):
                   settings_mode?settings_smoke(&a,smoke_path):smoke(&a,smoke_path);
        close_app(&a);
        return result<0;
    }
    int running=1, dirty=1, failed=0;
    while(running || (drawing_mode && a.drawing.choosing)) {
        if(poll_picker(&a,!running)) dirty=1;
        /* A native dialog owns its lifetime. Keep pumping its events and
         * ignore the result when the parent has already requested close. */
        if(!running) {
            if(a.drawing.choosing) { SDL_Event ignored; SDL_WaitEventTimeout(&ignored,33); }
            continue;
        }
        int animate=settings_mode && a.settings.motion.check.checked;
        if(collections_mode && a.catalog.view.gesture.busy && SDL_GetTicks()>=a.refresh_due) {
            collections_finish_refresh(&a.catalog,0);
            dirty=1;
        }
        if(animate) a.phase=(uint32_t)(SDL_GetTicks()%1000);
        if(dirty || animate) { if(paint(&a)<0) { failed=1; running=0; continue; } dirty=0; }
        SDL_Event e;
        if(animate || (collections_mode && a.catalog.view.gesture.busy) || (drawing_mode && a.drawing.choosing)) {
            if(!SDL_WaitEventTimeout(&e,33)) continue;
        }
        else if(!SDL_WaitEvent(&e)) { failed=1; break; }
        do { struct desk_action r=dispatch(&a,&e); if(r.flags&SRVRUI_SDL3_QUIT) running=0; if(r.flags&SRVRUI_SDL3_ERROR) { running=0; failed=1; break; } if(r.flags || e.type==SDL_EVENT_WINDOW_EXPOSED) dirty=1; } while(running && SDL_PollEvent(&e));
    }
    if(failed) fprintf(stderr,"SDL showcase error: %s\n",SDL_GetError());
    if(a.trace && !SDL_CloseIO(a.trace)) { fprintf(stderr,"trace close: %s\n",SDL_GetError()); failed=1; }
    close_app(&a); return failed;
}
