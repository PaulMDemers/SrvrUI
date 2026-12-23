/* A trail diagram next to a separately decoded, zoomable illustration. */
#include "drawing.h"
#include <stdio.h>

enum { FIT=DRAWING_CLOSE+1, ACTUAL, OUT, IN };
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static const uint32_t pine=0x2b6057, ink=0x203e42, rust=0xc34f2c;
const struct desk_point drawing_start={116,146};
static struct desk_paint_style solid(uint32_t color) {
    return (struct desk_paint_style){.fill=color,.filled=1};
}
static struct desk_vector_style stroke(uint32_t color,int width) {
    return (struct desk_vector_style){.paint={.stroke=color,.width=width},.join=DESK_JOIN_ROUND};
}
/* Coordinates in the diagram are relative to a 400 by 400 reference map. */
static struct desk_point place(struct desk_rect f,int x,int y) {
    return (struct desk_point){f.x+x*f.w/400,f.y+y*f.h/400};
}
static void draw_map(struct desk_canvas *c,struct desk_rect f,void *context) {
    struct drawing *d=context;
    struct desk_vector_scratch scratch={d->slots,COUNT(d->slots)};
    int compact=f.h<270, error=0;
#define P(x,y) place(f,x,y)
    error|=desk_rectangle(c,f,solid(0xf6f2dd));
    /* Two wooded hills, with contours that extend beyond the map edges. */
    for(int i=0;i<9;i++) {
        int delta=i*19;
        struct desk_point a=P(-192+delta,-193+delta);
        struct desk_point b=P(261-delta,249-delta);
        error|=desk_ellipse(c,(struct desk_rect){a.x,a.y,b.x-a.x,b.y-a.y},
            (struct desk_paint_style){0xdce7c9,0xbdcfae,1,i==1});
        a=P(139+delta,192+delta);
        b=P(650-delta,628-delta);
        error|=desk_ellipse(c,(struct desk_rect){a.x,a.y,b.x-a.x,b.y-a.y},
            (struct desk_paint_style){0xdce7c9,0xbdcfae,1,i==1});
    }
    for(int i=1;i<8;i++) {
        error|=desk_line(c,P(i*50,0),P(i*50,400),0xd5d9c4,1);
        error|=desk_line(c,P(0,i*50),P(400,i*50),0xd5d9c4,1);
    }
    struct desk_vector_command river[]={
        {.op=DESK_MOVE_TO,.end=P(-5,380)},
        {DESK_CUBIC_TO,P(160,248),P(98,354),P(25,289)},
        {DESK_CUBIC_TO,P(290,140),P(200,216),P(275,246)},
        {.op=DESK_QUAD_TO,.end=P(398,-8),.control1=P(318,27)}
    };
    error|=desk_vector_path(c,river,COUNT(river),stroke(0x69b7c2,compact?4:8),scratch);
    struct desk_vector_command lake[]={
        {.op=DESK_MOVE_TO,.end=P(108,238)},
        {DESK_CUBIC_TO,P(161,173),P(64,184),P(128,199)},
        {DESK_CUBIC_TO,P(265,188),P(185,151),P(235,110)},
        {DESK_CUBIC_TO,P(208,244),P(302,245),P(243,216)},
        {DESK_CUBIC_TO,P(108,238),P(162,277),P(137,247)},
        {.op=DESK_CLOSE}
    };
    struct desk_vector_style water={.paint={0x91cfda,0x4793a1,2,1}};
    error|=desk_vector_path(c,lake,COUNT(lake),water,scratch);
    for(int i=0;i<3;i++) {
        struct desk_point a=P(82+i*24,59+(i%2)*15);
        int h=compact?11:24;
        struct desk_point peak[]={{a.x-h,a.y+h},a,{a.x+h,a.y+h}};
        struct desk_vector_style mountain={.paint=solid(i==1?0x618373:pine)};
        error|=desk_polygon(c,peak,3,mountain,scratch);
    }
    for(int i=0;i<13;i++) {
        struct desk_point a=P(253+(i*41)%119,265+(i*29)%102);
        int size=compact?4:8;
        struct desk_point tree[]={{a.x-size,a.y+size},{a.x,a.y-size},{a.x+size,a.y+size}};
        struct desk_vector_style wood={.paint=solid(i%3?0x588568:pine)};
        error|=desk_polygon(c,tree,3,wood,scratch);
        error|=desk_line(c,a,(struct desk_point){a.x,a.y+size+3},pine,2);
    }
    struct desk_point route[]={P(56,326),P(93,289),P(70,254),P(58,197),P(d->waypoint.x,d->waypoint.y),
        P(174,129),P(202,98),P(257,108),P(301,74),P(345,76)};
    if(d->route.checked) {
        error|=desk_polyline(c,route,COUNT(route),stroke(0xfffcf3,compact?6:9),scratch);
        error|=desk_polyline(c,route,COUNT(route),stroke(rust,compact?3:5),scratch);
        for(size_t i=0;i<COUNT(route);i++) {
            if(i==4) continue;
            int radius=(!i || i+1==COUNT(route))?8:4;
            struct desk_point p=route[i];
            error|=desk_ellipse(c,(struct desk_rect){p.x-radius,p.y-radius,2*radius,2*radius},
                (struct desk_paint_style){0xfffcf3,rust,2,1});
        }
    }
    struct desk_point p=P(184,207);
    desk_text(c,&desk_font_16,p.x-43,p.y-10,"Alder Lake",0x19566b);
    p=P(56,326);
    if(!compact) {
        struct desk_rect label={p.x-34,p.y+13,100,28};
        error|=desk_round_rectangle(c,label,(struct desk_radii){3,12,12,12},solid(ink));
        desk_text(c,&desk_font_16,label.x+12,label.y+4,"Trailhead",0xffffff);
    }
    p=P(345,76);
    struct desk_rect label={p.x-89,p.y+11,110,26};
    error|=desk_round_rectangle(c,label,(struct desk_radii){10,2,10,10},solid(ink));
    desk_text(c,&desk_font_16,label.x+12,label.y+3,"Overlook",0xffffff);
    if(d->route.checked)
        error|=desk_ellipse(c,(struct desk_rect){route[4].x-8,route[4].y-8,16,16},
            (struct desk_paint_style){rust,0xfffcf3,2,1});
    error|=desk_rectangle(c,f,(struct desk_paint_style){.stroke=0x91a39c,.width=1});
    if(error) d->failed=1;
#undef P
}

int drawing_init(struct drawing *d,struct desk_ui *ui,struct srvrui_sdl3 *host,int titlebar) {
    *d=(struct drawing){0};
    desk_image_init(&d->image);
    if(desk_ui_add(ui,DRAWING_IMAGE,DESK_CONTROL_IMAGE,&d->image,"Lake overlook") ||
       desk_ui_add(ui,DRAWING_ROUTE,DESK_CONTROL_CHECK,&d->route,"Show route")) return -1;
    d->route.checked=1;
    d->waypoint=drawing_start;
    const char *labels[]={"Fit","1:1","-","+"};
    for(int i=0;i<4;i++) {
        desk_button_centered(&d->tools[i],1);
        if(desk_ui_add(ui,FIT+i,DESK_CONTROL_BUTTON,&d->tools[i],labels[i])) return -1;
    }
    desk_button_centered(&d->open,1);
    if(desk_ui_add(ui,DRAWING_OPEN,DESK_CONTROL_BUTTON,&d->open,"Open...")) return -1;
    if(titlebar && srvrui_sdl3_chrome_attach(&d->chrome,host)) {
        for(int i=0;i<3;i++)
            if(desk_ui_add(ui,DRAWING_MIN+i,DESK_CONTROL_BUTTON,&d->window[i],"")) return -1;
    }
    return 0;
}
int drawing_layout(struct drawing *d,struct desk_ui *ui,int w,int h) {
    d->bounds=(struct desk_rect){0,0,w,h};
    desk_damage_init(&d->damage,w,h);
    desk_damage_add(&d->damage,d->bounds);
    int stacked=w<720,margin=stacked?16:24;
    int header=stacked?50:64;
    desk_button_configure(&d->open,(struct desk_rect){margin+122,(header-32)/2,80,32},1);
    if(d->chrome.host) {
        for(int i=0;i<3;i++)
            desk_button_configure(&d->window[i],(struct desk_rect){w-120+i*37,(header-32)/2,35,32},1);
        srvrui_sdl3_chrome_layout(&d->chrome,(struct desk_rect){0,0,w-120,header},d->open.frame);
    }
    int width=w-2*margin,top=stacked?109:135;
    int height=h-top-56;
    struct desk_rect map={margin,top,stacked?width:(width-20)/2,stacked?(height-16)/2:height};
    struct desk_rect image=map;
    if(stacked) image.y+=image.h+16;
    else image.x+=image.w+20;
    if(!desk_graphics_configure(&d->map,map,draw_map,d)) return -1;
    desk_image_configure(&d->image,image,1);
    int y=stacked?62:84;
    desk_check_configure(&d->route,(struct desk_rect){stacked?margin:map.x+map.w-125,y,125,32},
                         1,d->route.checked,0);
    int widths[]={50,50,36,36};
    int x=image.x+image.w-190;
    for(int i=0;i<4;i++) {
        desk_button_configure(&d->tools[i],(struct desk_rect){x,y,widths[i],32},1);
        x+=widths[i]+6;
    }
    desk_ui_layout_changed(ui);
    return 0;
}
static void invalidate_map(struct drawing *d) {
    struct desk_rect f=d->map.frame;
    desk_damage_add(&d->damage,desk_graphics_invalidate(&d->map,(struct desk_rect){0,0,f.w,f.h}));
}
void drawing_move(struct drawing *d,struct desk_point p) {
    /* Keep the handle inside even the smallest stacked map. */
    p.x=p.x<10?10:p.x>390?390:p.x;
    p.y=p.y<24?24:p.y>376?376:p.y;
    d->waypoint=p;
    invalidate_map(d);
}
void drawing_action(struct drawing *d,struct desk_action a) {
    if(a.flags&DESK_WIDGET_ACTIVATED) {
        if(a.id==FIT) desk_image_fit(&d->image);
        if(a.id==ACTUAL) desk_image_actual(&d->image);
        if(a.id==OUT || a.id==IN) desk_image_zoom(&d->image,a.id==IN?1:-1);
    }
    if(a.id==DRAWING_ROUTE && (a.flags&DESK_WIDGET_CHANGED)) invalidate_map(d);
    /* Focus changes can affect both panes' controls. The map has no focus. */
    if(a.flags&DESK_WIDGET_REDRAW) {
        desk_damage_add(&d->damage,(struct desk_rect){0,0,d->bounds.w,d->map.frame.y-2});
        desk_damage_add(&d->damage,d->image.frame);
        desk_damage_add(&d->damage,(struct desk_rect){0,d->bounds.h-54,d->bounds.w,54});
    }
}
void drawing_draw(struct drawing *d,struct desk_canvas *c,const struct desk_ui *ui,const struct desk_theme *t) {
    int stacked=d->bounds.w<720;
    struct desk_rect map=d->map.frame,image=d->image.frame;
    char text[112];
    desk_fill(c,d->bounds,t->surface);
    desk_theme_gradient(c,(struct desk_rect){0,0,d->bounds.w,stacked?50:64},t->chrome_top,t->chrome_bottom);
    desk_text(c,t->heading,map.x,stacked?12:19,"Alder Lake",t->text);
    snprintf(text,sizeof text,"%u%%",(unsigned)(((uint64_t)d->image.scale*100+32768)/65536));
    desk_text(c,t->body,d->chrome.host?d->bounds.w-185:image.x+image.w-56,stacked?15:22,text,t->text);
    if(!stacked) {
        desk_text(c,t->heading,map.x,87,"Trail map",t->text);
        desk_text(c,t->heading,image.x,87,"Overlook",t->text);
    }
    desk_graphics_draw(c,&d->map);
    desk_ui_draw(c,ui,t);
    if(d->chrome.host) {
        int x=d->window[0].frame.x+17,y=d->window[0].frame.y+16;
        desk_fill(c,(struct desk_rect){x-6,y+4,12,2},t->text);
        struct desk_paint_style border={.stroke=t->text,.width=1};
        if(SDL_GetWindowFlags(d->chrome.host->window)&SDL_WINDOW_MAXIMIZED) {
            desk_rectangle(c,(struct desk_rect){x+34,y-6,10,10},border);
            desk_rectangle(c,(struct desk_rect){x+31,y-3,10,10},(struct desk_paint_style){t->surface,t->text,1,1});
        } else desk_rectangle(c,(struct desk_rect){x+31,y-6,12,12},border);
        desk_line(c,(struct desk_point){x+69,y-5},(struct desk_point){x+79,y+5},t->text,2);
        desk_line(c,(struct desk_point){x+69,y+5},(struct desk_point){x+79,y-5},t->text,2);
    }
    if(d->choosing) snprintf(text,sizeof text,"Choose a BMP or cancel the dialog.");
    else if(d->picker_failed) snprintf(text,sizeof text,"Picker unavailable. Drop a BMP here.");
    else if(d->load_failed) snprintf(text,sizeof text,"Could not load BMP. Previous image kept.");
    else if(d->route.button.focused && d->route.checked)
        snprintf(text,sizeof text,"Arrows move the point. Backspace resets.");
    else if(stacked) snprintf(text,sizeof text,"Click map to move point. Drag to pan.");
    else snprintf(text,sizeof text,"Click map to move point    /    %u x %u BMP    /    Drag to pan    /    Drop a BMP to replace",
                  d->image.width,d->image.height);
    desk_label_ellipsis(c,(struct desk_rect){map.x,d->bounds.h-39,d->bounds.w-2*map.x,26},t->body,text,t->muted);
}
