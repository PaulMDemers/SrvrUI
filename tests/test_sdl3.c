/* End-to-end adapter checks: real SDL window/clipboard, synthetic SDL events. */
#include "../adapters/sdl3/srvrui_sdl3.h"
#include <SDL3/SDL_main.h>
#include <srvros/desk_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static struct desk_action key(struct srvrui_sdl3 *h, SDL_Scancode code, SDL_Keymod mod) {
    SDL_Event e; SDL_zero(e); e.type=SDL_EVENT_KEY_DOWN; e.key.windowID=SDL_GetWindowID(h->window);
    e.key.scancode=code; e.key.mod=mod; return srvrui_sdl3_event(h,&e);
}
static struct desk_action text(struct srvrui_sdl3 *h, Uint32 type, const char *s) {
    SDL_Event e; SDL_zero(e); e.type=type;
    if (type==SDL_EVENT_TEXT_INPUT) { e.text.windowID=SDL_GetWindowID(h->window); e.text.text=s; }
    else { e.edit.windowID=SDL_GetWindowID(h->window); e.edit.text=s; }
    return srvrui_sdl3_event(h,&e);
}
static struct desk_action button(struct srvrui_sdl3 *h, Uint32 type, float x, float y) {
    SDL_Event e; SDL_zero(e); e.type=type; e.button.windowID=SDL_GetWindowID(h->window);
    e.button.button=SDL_BUTTON_LEFT; e.button.x=x*h->coordinate_scale; e.button.y=y*h->coordinate_scale;
    return srvrui_sdl3_event(h,&e);
}
static struct desk_action window_event(struct srvrui_sdl3 *h, Uint32 type) {
    SDL_Event e; SDL_zero(e); e.type=type; e.window.windowID=SDL_GetWindowID(h->window);
    return srvrui_sdl3_event(h,&e);
}
static struct desk_action wheel(struct srvrui_sdl3 *h, float y, SDL_MouseWheelDirection direction) {
    SDL_Event e; SDL_zero(e); e.type=SDL_EVENT_MOUSE_WHEEL; e.wheel.windowID=SDL_GetWindowID(h->window);
    e.wheel.mouse_x=30*h->coordinate_scale; e.wheel.mouse_y=90*h->coordinate_scale;
    e.wheel.y=y; e.wheel.direction=direction; return srvrui_sdl3_event(h,&e);
}
int main(int argc,char **argv) {
    (void)argc; (void)argv;
    assert(SDL_Init(SDL_INIT_VIDEO));
    SDL_Window *w=SDL_CreateWindow("SrvrUI test",240,200,SDL_WINDOW_HIDDEN); assert(w);
    char *saved=SDL_GetClipboardText(); assert(saved);
    struct desk_text_buffer model; char storage[32], history[32];
    assert(!desk_text_buffer_init(&model,storage,history,sizeof(storage)));
    struct desk_edit edit; desk_edit_init(&edit,&model,0);
    desk_edit_configure(&edit,(struct desk_rect){10,10,200,30},&desk_font_16,1);
    struct desk_button b={0}; desk_button_configure(&b,(struct desk_rect){10,45,100,28},1);
    struct desk_list list; desk_list_init(&list);
    struct desk_list_item items[30]; for (int i=0;i<30;i++) items[i]=(struct desk_list_item){.label=i==1?"Beta":"Alpha",.id=(uint64_t)i};
    assert(!desk_list_set_items(&list,items,30)); desk_list_configure(&list,(struct desk_rect){10,80,180,90},1);
    struct desk_table table; desk_table_init(&table);
    const struct desk_table_column columns[]={{.label="Name",.width=0}};
    const struct desk_table_row rows[]={ {.id=1,.cells={"Alpha"}}, {.id=2,.cells={"Gamma"}} };
    assert(!desk_table_columns(&table,columns,1)); assert(!desk_table_rows(&table,rows,2));
    desk_table_configure(&table,(struct desk_rect){10,175,180,20},1);
    struct desk_ui ui; desk_ui_init(&ui);
    assert(!desk_ui_add(&ui,1,DESK_CONTROL_EDIT,&edit,""));
    assert(!desk_ui_add(&ui,2,DESK_CONTROL_BUTTON,&b,"button"));
    assert(!desk_ui_add(&ui,3,DESK_CONTROL_LIST,&list,""));
    assert(!desk_ui_add(&ui,4,DESK_CONTROL_TABLE,&table,""));
    desk_ui_focus(&ui,1);
    struct srvrui_sdl3 h; assert(!srvrui_sdl3_init(&h,w,&ui));
    assert(h.text_active);

    /* Preedit is transient, clipped and painted at either backing density. */
    for (unsigned density=1; density<=2; density++) {
        assert(!srvrui_sdl3_set_density(&h,density));
        SDL_Event composition; SDL_zero(composition); composition.type=SDL_EVENT_TEXT_EDITING;
        composition.edit.windowID=SDL_GetWindowID(w); composition.edit.text="A\xc3\xa9Z";
        composition.edit.start=1; composition.edit.length=1;
        assert(srvrui_sdl3_event(&h,&composition).flags & DESK_WIDGET_REDRAW);
        assert(h.composing && h.preedit && !strcmp(h.preedit,composition.edit.text));
        assert(h.preedit_start==1 && h.preedit_length==1 && !model.length);
        desk_fill(&h.canvas,(struct desk_rect){0,0,h.canvas.width,h.canvas.height},0x123456);
        struct desk_rect clip={18,16,12,12}; desk_clip(&h.canvas,clip);
        srvrui_sdl3_draw_preedit(&h,&desk_theme_silver);
        assert(!memcmp(&h.canvas.clip,&clip,sizeof clip));
        int changed=0;
        for(int y=0;y<desk_canvas_pixel_height(&h.canvas);y++)
            for(int x=0;x<desk_canvas_pixel_width(&h.canvas);x++) {
                int inside=x>=clip.x*(int)density && x<(clip.x+clip.w)*(int)density &&
                    y>=clip.y*(int)density && y<(clip.y+clip.h)*(int)density;
                if(h.pixels[y*h.canvas.stride+x]!=0x123456) { assert(inside); changed++; }
            }
        assert(changed && !model.length);
        desk_clip(&h.canvas,(struct desk_rect){0,0,h.canvas.width,h.canvas.height});
        assert(text(&h,SDL_EVENT_TEXT_EDITING,"").flags & DESK_WIDGET_REDRAW);
        assert(!h.preedit && !h.composing);
        text(&h,SDL_EVENT_TEXT_EDITING,"pending");
        assert(window_event(&h,SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED).flags & SRVRUI_SDL3_LAYOUT);
        assert(!h.preedit && !h.composing && !model.length);
        text(&h,SDL_EVENT_TEXT_EDITING,"pending");
        assert(window_event(&h,SDL_EVENT_WINDOW_FOCUS_LOST).flags & DESK_WIDGET_REDRAW);
        assert(!h.preedit && !h.composing && !model.length);
        window_event(&h,SDL_EVENT_WINDOW_FOCUS_GAINED);
    }
    assert(!srvrui_sdl3_set_density(&h,1));

    key(&h,SDL_SCANCODE_A,SDL_KMOD_NONE); assert(!strcmp(model.data,""));
    text(&h,SDL_EVENT_TEXT_INPUT,"a"); assert(!strcmp(model.data,"a"));
    text(&h,SDL_EVENT_TEXT_EDITING,"\xc2\xb4"); assert(h.composing);
    key(&h,SDL_SCANCODE_BACKSPACE,SDL_KMOD_NONE); assert(!strcmp(model.data,"a"));
    text(&h,SDL_EVENT_TEXT_EDITING,"");
    text(&h,SDL_EVENT_TEXT_INPUT,"\xc3\xa9"); assert(!strcmp(model.data,"a\xc3\xa9"));
    assert(!h.composing);

    {
        struct desk_flyout flyout;
        const struct desk_menu_item commands[]={{.id=42,.label="Command"}};
        struct desk_rect bounds={0,0,240,200};
        desk_flyout_init(&flyout); desk_ui_set_flyout(&ui,&flyout);
        assert(!desk_flyout_open(&flyout,commands,1,0,0,20,40,bounds,&desk_font_16,1));
        assert(!srvrui_sdl3_sync_text_input(&h) && !h.text_active);
        text(&h,SDL_EVENT_TEXT_INPUT,"ignored");
        assert(!strcmp(model.data,"a\xc3\xa9"));
        key(&h,SDL_SCANCODE_ESCAPE,SDL_KMOD_NONE);
        assert(!desk_flyout_active(&flyout) && h.text_active && ui.focus==0);
        assert(!desk_flyout_open(&flyout,commands,1,0,0,20,40,bounds,&desk_font_16,1));
        assert(!srvrui_sdl3_sync_text_input(&h) && !h.text_active);
        window_event(&h,SDL_EVENT_WINDOW_FOCUS_LOST);
        assert(!desk_flyout_active(&flyout) && !h.text_active);
        window_event(&h,SDL_EVENT_WINDOW_FOCUS_GAINED);
        assert(h.text_active && ui.focus==0);
        assert(!desk_flyout_open(&flyout,commands,1,0,0,20,40,bounds,&desk_font_16,1));
        assert(!srvrui_sdl3_sync_text_input(&h) && !h.text_active);
        assert(window_event(&h,SDL_EVENT_WINDOW_RESIZED).flags & SRVRUI_SDL3_LAYOUT);
        assert(!desk_flyout_active(&flyout) && h.text_active && ui.focus==0);
        desk_ui_set_flyout(&ui,0);
    }

    key(&h,SDL_SCANCODE_A,SDL_KMOD_GUI); assert(model.anchor!=model.caret);
    key(&h,SDL_SCANCODE_C,SDL_KMOD_GUI); char *copied=SDL_GetClipboardText();
    assert(copied && !strcmp(copied,"a\xc3\xa9")); SDL_free(copied);
    key(&h,SDL_SCANCODE_X,SDL_KMOD_GUI); assert(!strcmp(model.data,""));
    key(&h,SDL_SCANCODE_Z,SDL_KMOD_GUI); assert(!strcmp(model.data,"a\xc3\xa9"));
    key(&h,SDL_SCANCODE_Z,SDL_KMOD_GUI|SDL_KMOD_SHIFT); assert(!strcmp(model.data,""));
    key(&h,SDL_SCANCODE_V,SDL_KMOD_GUI); assert(!strcmp(model.data,"a\xc3\xa9"));
    key(&h,SDL_SCANCODE_A,SDL_KMOD_GUI);
    size_t old_anchor=model.anchor,old_caret=model.caret; uint64_t revision=model.revision;
    assert(SDL_SetClipboardText("abcdefghijklmnopqrstuvwxyz0123456789"));
    assert(key(&h,SDL_SCANCODE_V,SDL_KMOD_GUI).flags & DESK_EDIT_FULL);
    assert(!strcmp(model.data,"a\xc3\xa9") && model.anchor==old_anchor && model.caret==old_caret && model.revision==revision);
    assert(SDL_SetClipboardText("\xc0\xaf"));
    assert(key(&h,SDL_SCANCODE_V,SDL_KMOD_GUI).flags & DESK_EDIT_FULL);
    assert(!strcmp(model.data,"a\xc3\xa9") && model.anchor==old_anchor && model.caret==old_caret && model.revision==revision);

    key(&h,SDL_SCANCODE_TAB,SDL_KMOD_NONE); assert(ui.focus==1 && !h.text_active);
    key(&h,SDL_SCANCODE_TAB,SDL_KMOD_SHIFT); assert(ui.focus==0 && h.text_active);
    button(&h,SDL_EVENT_MOUSE_BUTTON_DOWN,20,55); assert(ui.capture==1 && b.armed);
    assert(!(button(&h,SDL_EVENT_MOUSE_BUTTON_UP,220,180).flags & DESK_WIDGET_ACTIVATED));
    assert(ui.capture==-1 && !b.armed);
    button(&h,SDL_EVENT_MOUSE_BUTTON_DOWN,20,55); assert(b.armed);
    window_event(&h,SDL_EVENT_WINDOW_FOCUS_LOST); assert(!b.armed && ui.capture==-1 && !h.down);
    window_event(&h,SDL_EVENT_WINDOW_FOCUS_GAINED);
    button(&h,SDL_EVENT_MOUSE_BUTTON_DOWN,20,55); assert(b.armed);
    SDL_Event motion; SDL_zero(motion); motion.type=SDL_EVENT_MOUSE_MOTION; motion.motion.windowID=SDL_GetWindowID(w);
    motion.motion.x=20; motion.motion.y=55; motion.motion.state=0;
    assert(!(srvrui_sdl3_event(&h,&motion).flags & DESK_WIDGET_ACTIVATED)); assert(!b.armed && ui.capture==-1 && !h.down);

    assert(list.scroll.offset==0);
    wheel(&h,-0.01f,SDL_MOUSEWHEEL_NORMAL); assert(list.scroll.offset==0);
    wheel(&h,-0.03f,SDL_MOUSEWHEEL_NORMAL); assert(list.scroll.offset==1);
    wheel(&h,-1.0f,SDL_MOUSEWHEEL_NORMAL); assert(list.scroll.offset==33);
    wheel(&h,-1.0f,SDL_MOUSEWHEEL_FLIPPED); assert(list.scroll.offset==2);
    /* The positive fractional remainder offsets part of the reverse step;
     * truncation leaves a negative remainder until the next wheel event. */
    assert(h.wheel_y < -0.7 && h.wheel_y > -0.8);
    wheel(&h,-0.01f,SDL_MOUSEWHEEL_FLIPPED); assert(list.scroll.offset==1);
    desk_ui_focus(&ui,1); assert(!srvrui_sdl3_sync_text_input(&h));
    text(&h,SDL_EVENT_TEXT_EDITING,"pending"); assert(h.composing && h.text_focus==0);
    desk_ui_focus(&ui,3); assert(!srvrui_sdl3_sync_text_input(&h) && h.text_active);
    assert(!h.composing && h.text_focus==2);
    key(&h,SDL_SCANCODE_B,SDL_KMOD_NONE); assert(list.selected==-1);
    text(&h,SDL_EVENT_TEXT_EDITING,"b"); assert(h.composing);
    key(&h,SDL_SCANCODE_DOWN,SDL_KMOD_NONE); assert(list.selected==-1);
    text(&h,SDL_EVENT_TEXT_INPUT,"b"); assert(!h.composing && list.selected==1);
    text(&h,SDL_EVENT_TEXT_INPUT,"\xc0\xaf"); assert(list.selected==1);
    text(&h,SDL_EVENT_TEXT_EDITING,"pending"); assert(h.composing);
    desk_ui_focus(&ui,4); assert(!srvrui_sdl3_sync_text_input(&h) && h.text_active);
    assert(!h.composing && h.text_focus==3);
    key(&h,SDL_SCANCODE_G,SDL_KMOD_NONE); assert(table.body.selected==-1);
    text(&h,SDL_EVENT_TEXT_INPUT,"g"); assert(table.body.selected==1);
    text(&h,SDL_EVENT_TEXT_EDITING,"pending"); assert(h.composing);
    window_event(&h,SDL_EVENT_WINDOW_FOCUS_LOST);
    assert(!h.composing && !h.text_active && h.text_focus==-1);
    window_event(&h,SDL_EVENT_WINDOW_FOCUS_GAINED);
    assert(h.text_active && h.text_focus==3);
    desk_ui_focus(&ui,1); assert(!srvrui_sdl3_sync_text_input(&h));
    SDL_Event foreign; SDL_zero(foreign); foreign.type=SDL_EVENT_TEXT_INPUT; foreign.text.windowID=SDL_GetWindowID(w)+1; foreign.text.text="bad";
    assert(!srvrui_sdl3_event(&h,&foreign).flags); assert(!strcmp(model.data,"a\xc3\xa9"));
    foreign=(SDL_Event){0}; foreign.type=SDL_EVENT_WINDOW_FOCUS_LOST; foreign.window.windowID=SDL_GetWindowID(w)+1;
    assert(!srvrui_sdl3_event(&h,&foreign).flags && ui.active);

    {
        struct desk_image image; uint32_t pixels[4]={0};
        struct desk_flyout flyout;
        const struct desk_menu_item commands[]={{.id=42,.label="Command"}};
        desk_image_init(&image); assert(!desk_image_set(&image,pixels,2,2));
        desk_image_configure(&image,(struct desk_rect){0,0,20,20},1);
        assert(!desk_ui_add(&ui,5,DESK_CONTROL_IMAGE,&image,"image"));
        desk_ui_focus(&ui,5); assert(!srvrui_sdl3_sync_text_input(&h));
        key(&h,SDL_SCANCODE_EQUALS,SDL_KMOD_SHIFT); assert(image.scale==131072);
        key(&h,SDL_SCANCODE_KP_MINUS,SDL_KMOD_NONE); assert(image.scale==65536);
        key(&h,SDL_SCANCODE_KP_PLUS,SDL_KMOD_NONE); assert(image.scale==131072);
        key(&h,SDL_SCANCODE_1,SDL_KMOD_NONE); assert(image.scale==65536 && !image.fit);
        key(&h,SDL_SCANCODE_KP_0,SDL_KMOD_NONE); assert(image.fit);
        key(&h,SDL_SCANCODE_KP_1,SDL_KMOD_NONE); assert(!image.fit);
        key(&h,SDL_SCANCODE_0,SDL_KMOD_NONE); assert(image.fit);
        key(&h,SDL_SCANCODE_EQUALS,SDL_KMOD_CTRL); assert(image.scale==65536);
        SDL_Event other; SDL_zero(other); other.type=SDL_EVENT_KEY_DOWN;
        other.key.windowID=SDL_GetWindowID(w)+1; other.key.scancode=SDL_SCANCODE_EQUALS;
        srvrui_sdl3_event(&h,&other); assert(image.scale==65536);
        desk_flyout_init(&flyout); desk_ui_set_flyout(&ui,&flyout);
        assert(!desk_flyout_open(&flyout,commands,1,0,0,20,40,(struct desk_rect){0,0,240,200},&desk_font_16,1));
        key(&h,SDL_SCANCODE_EQUALS,SDL_KMOD_NONE); assert(image.scale==65536);
        key(&h,SDL_SCANCODE_ESCAPE,SDL_KMOD_NONE); desk_ui_set_flyout(&ui,0);
        desk_ui_focus(&ui,1); assert(!srvrui_sdl3_sync_text_input(&h));
        key(&h,SDL_SCANCODE_EQUALS,SDL_KMOD_NONE); assert(!strcmp(model.data,"a\xc3\xa9"));
        /* Remove the temporary control before its stack state goes away. */
        ui.count--;
    }

    int logical_width=h.canvas.width,logical_height=h.canvas.height;
    size_t kept_length=model.length,kept_caret=model.caret;
    button(&h,SDL_EVENT_MOUSE_BUTTON_DOWN,20,55);assert(b.armed);
    assert(!srvrui_sdl3_set_density(&h,2));
    assert(!b.armed && ui.capture==-1 && !h.down);
    assert(h.canvas.width==logical_width && h.canvas.height==logical_height);
    assert(desk_canvas_pixel_width(&h.canvas)==logical_width*2 && h.canvas.stride==logical_width*2);
    assert(model.length==kept_length && model.caret==kept_caret);
    button(&h,SDL_EVENT_MOUSE_BUTTON_DOWN,20,55);assert(b.armed);
    assert(button(&h,SDL_EVENT_MOUSE_BUTTON_UP,20,55).flags & DESK_WIDGET_ACTIVATED);
    uint32_t *before=h.pixels; int before_width=h.canvas.width;
    assert(srvrui_sdl3_set_density(&h,3)<0 && h.pixels==before && desk_canvas_scale(&h.canvas)==2);
    assert(SDL_SetWindowSize(w,5000,160));
    assert(window_event(&h,SDL_EVENT_WINDOW_RESIZED).flags & SRVRUI_SDL3_ERROR);
    assert(h.pixels==before && h.canvas.width==before_width);
    assert(SDL_SetWindowSize(w,9000,160));
    assert(window_event(&h,SDL_EVENT_WINDOW_RESIZED).flags & SRVRUI_SDL3_ERROR);
    assert(h.pixels==before && h.canvas.width==before_width);
    assert(SDL_SetWindowSize(w,180,160));
    assert(window_event(&h,SDL_EVENT_WINDOW_RESIZED).flags & SRVRUI_SDL3_LAYOUT);
    assert(h.canvas.width>0 && h.canvas.height>0 && h.canvas.pixels==h.pixels);
    desk_fill(&h.canvas,(struct desk_rect){0,0,h.canvas.width,h.canvas.height},0x12a4ef);
    assert(!srvrui_sdl3_present(&h));
    SDL_Surface *surface=SDL_GetWindowSurface(w); Uint8 r,g,blue,a;
    assert(surface && SDL_ReadSurfacePixel(surface,0,0,&r,&g,&blue,&a));
    assert(r==0x12 && g==0xa4 && blue==0xef);
    assert(!srvrui_sdl3_set_density(&h,1) && desk_canvas_scale(&h.canvas)==1);
    assert(SDL_SetClipboardText(saved)); SDL_free(saved);
    srvrui_sdl3_destroy(&h); SDL_DestroyWindow(w); SDL_Quit();
    puts("SDL3 adapter: PASS"); return 0;
}
