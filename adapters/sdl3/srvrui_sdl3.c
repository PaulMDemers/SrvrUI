#include "srvrui_sdl3.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static void clear_preedit(struct srvrui_sdl3 *h) {
    free(h->preedit); h->preedit=NULL; h->composing=0;
    h->preedit_start=h->preedit_length=0;
}

static struct desk_control *focused_text_control(struct srvrui_sdl3 *h) {
    if (desk_ui_flyout_active(h->ui)) return NULL;
    if (!h->ui->active || h->ui->focus < 0 || (unsigned)h->ui->focus >= h->ui->count) return NULL;
    struct desk_control *c = &h->ui->controls[h->ui->focus];
    if (c->kind == DESK_CONTROL_EDIT) {
        struct desk_edit *e = c->state;
        return e->enabled && e->focused ? c : NULL;
    }
    if (c->kind == DESK_CONTROL_LIST) {
        struct desk_list *l = c->state;
        return l->enabled && l->focused ? c : NULL;
    }
    if (c->kind == DESK_CONTROL_TABLE) {
        struct desk_table *t = c->state;
        return t->body.enabled && t->body.focused ? c : NULL;
    }
    return NULL;
}

static struct desk_edit *focused_edit(struct srvrui_sdl3 *h) {
    struct desk_control *c = focused_text_control(h);
    return c && c->kind == DESK_CONTROL_EDIT ? c->state : NULL;
}

static int resize_canvas(struct srvrui_sdl3 *h,unsigned render_scale) {
    if(render_scale!=1 && render_scale!=2) { SDL_SetError("SrvrUI density must be 1 or 2");return -1; }
    int w, height;
    if (!SDL_GetWindowSize(h->window, &w, &height)) return -1;
    float density = SDL_GetWindowPixelDensity(h->window);
    float scale = SDL_GetWindowDisplayScale(h->window);
    float coordinates = density > 0 ? scale / density : 1;
    if (!isfinite(coordinates) || coordinates <= 0) coordinates = 1;
    double width = floor(w / (double)coordinates), rows = floor(height / (double)coordinates);
    if (width < 1 || rows < 1 || width*render_scale > 8192 || rows*render_scale > 8192) {
        SDL_SetError("SrvrUI physical canvas dimensions must be between 1 and 8192");
        return -1;
    }
    int iw = (int)width, ih = (int)rows;
    if (h->pixels && iw == h->canvas.width && ih == h->canvas.height && render_scale==desk_canvas_scale(&h->canvas)) {
        h->coordinate_scale = coordinates;
        return 0;
    }
    uint32_t *pixels = calloc((size_t)iw * ih * render_scale * render_scale, sizeof(*pixels));
    if (!pixels) { SDL_SetError("SrvrUI canvas allocation failed"); return -1; }
    struct desk_canvas canvas;
    if (desk_canvas_init_scaled(&canvas, pixels, iw, ih, iw*(int)render_scale,render_scale)) { free(pixels); return -1; }
    free(h->pixels);
    h->pixels = pixels;
    h->canvas = canvas;
    h->coordinate_scale = coordinates;
    return 0;
}

int srvrui_sdl3_sync_text_input(struct srvrui_sdl3 *h) {
    struct desk_edit *e = focused_edit(h);
    struct desk_control *c = focused_text_control(h);
    int target = c ? h->ui->focus : -1;
    if (target != h->text_focus || (c ? c->state : NULL) != h->text_state) {
        clear_preedit(h);
        if (h->text_active) {
            if (!SDL_StopTextInput(h->window)) return -1;
            h->text_active = 0;
            h->text_focus = -1;
        }
        h->text_state=NULL;
        if (target >= 0) {
            if (!SDL_StartTextInput(h->window)) return -1;
            h->text_active = 1;
            h->text_focus = target;
            h->text_state=c->state;
        }
    }
    if (c) {
        struct desk_rect r = e ? desk_edit_viewport(e) :
            c->kind == DESK_CONTROL_LIST ? ((struct desk_list *)c->state)->frame :
            ((struct desk_table *)c->state)->frame;
        if (h->ui->viewport) {
            struct desk_rect clip=h->ui->viewport->clip;
            r=desk_intersect(r,clip);
            if (!r.w || !r.h) r=clip;
        }
        float s = h->coordinate_scale;
        SDL_Rect area = {(int)(r.x*s), (int)(r.y*s), (int)(r.w*s), (int)(r.h*s)};
        if (!SDL_SetTextInputArea(h->window, &area, 0)) return -1;
    }
    return 0;
}

int srvrui_sdl3_init(struct srvrui_sdl3 *h, SDL_Window *window, struct desk_ui *ui) {
    if (!h || !window || !ui) { SDL_SetError("SrvrUI requires a window and UI"); return -1; }
    *h = (struct srvrui_sdl3){.window=window, .ui=ui, .coordinate_scale=1, .text_focus=-1};
    if (resize_canvas(h,1) || srvrui_sdl3_sync_text_input(h)) {
        srvrui_sdl3_destroy(h);
        return -1;
    }
    return 0;
}

int srvrui_sdl3_set_density(struct srvrui_sdl3 *h,unsigned density) {
    if(!h || !h->window || !h->ui || resize_canvas(h,density))return -1;
    clear_preedit(h);
    h->down=0;h->wheel_x=h->wheel_y=0;
    (void)SDL_CaptureMouse(false);
    (void)desk_ui_pointer(h->ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
    return 0;
}

void srvrui_sdl3_destroy(struct srvrui_sdl3 *h) {
    if (!h) return;
    if (h->text_active) (void)SDL_StopTextInput(h->window);
    if (h->down) (void)SDL_CaptureMouse(false);
    if (h->ui) (void)desk_ui_pointer(h->ui, (struct desk_widget_event){.type=DESK_WIDGET_CANCEL}, 0);
    clear_preedit(h);
    free(h->pixels);
    *h = (struct srvrui_sdl3){0};
}

void srvrui_sdl3_draw_preedit(struct srvrui_sdl3 *h,const struct desk_theme *theme) {
    if (!h || !theme || !h->preedit || !h->canvas.pixels) return;
    struct desk_control *control=focused_text_control(h);
    if (!control || h->text_focus!=h->ui->focus) return;
    struct desk_edit *e=focused_edit(h);
    struct desk_rect area=e?desk_edit_viewport(e):control->kind==DESK_CONTROL_LIST ?
        ((struct desk_list *)control->state)->frame:((struct desk_table *)control->state)->frame;
    const struct desk_font *font=e?e->font:theme->body;
    if (!font) return;
    int64_t x=area.x, y=area.y;
    if (e) {
        x-=e->scroll_x; y-=e->scroll_y;
        size_t end=e->text->caret;
        for(size_t p=0;p<end;p=desk_text_next(e->text,p)) {
            if(e->text->data[p]=='\n') { x=area.x-(int64_t)e->scroll_x; y+=font->line_height; }
            else if(e->text->data[p]=='\t') x+=desk_text_width(font,"    ");
            else { size_t n=desk_text_next(e->text,p)-p; char glyph[5];
                if(n>4) n=4;
                memcpy(glyph,e->text->data+p,n); glyph[n]=0;
                x+=desk_text_width(font,glyph); }
        }
    }
    /* Keep the composition visible when the document caret is at the edge. */
    int width=desk_text_width(font,h->preedit);
    if (area.w>0 && x+width>(int64_t)area.x+area.w)
        x=(int64_t)area.x+area.w-(width<area.w?width:area.w);
    struct desk_rect saved=h->canvas.clip;
    struct desk_rect clip=desk_intersect(saved,area);
    if(h->ui->viewport) clip=desk_intersect(clip,h->ui->viewport->clip);
    desk_clip(&h->canvas,clip);
    const char *p=h->preedit; int index=0;
    while(*p && x<INT32_MAX && y>=INT32_MIN && y<=INT32_MAX-font->line_height) {
        const char *next=p; (void)desk_utf8_next(&next);
        size_t n=(size_t)(next-p); if(n>4 || !n) break;
        char glyph[5]; memcpy(glyph,p,n); glyph[n]=0;
        int width=desk_text_width(font,glyph);
        int selected=h->preedit_start>=0 && h->preedit_length>0 &&
            index>=h->preedit_start && (int64_t)index<(int64_t)h->preedit_start+h->preedit_length;
        if(x>=INT32_MIN && x<=INT32_MAX) {
            struct desk_rect cell={(int32_t)x,(int32_t)y,width,font->line_height};
            desk_fill(&h->canvas,cell,selected?theme->selected:desk_theme_field(theme));
            desk_text(&h->canvas,font,(int32_t)x,(int32_t)y,glyph,theme->text);
            desk_fill(&h->canvas,(struct desk_rect){(int32_t)x,(int32_t)(y+font->line_height-1),width,1},theme->accent);
            if(index==h->preedit_start) desk_fill(&h->canvas,(struct desk_rect){(int32_t)x,(int32_t)y,1,font->line_height},theme->accent);
        }
        x+=width; p=next; index++;
    }
    if(index==h->preedit_start && x>=INT32_MIN && x<=INT32_MAX && y>=INT32_MIN && y<=INT32_MAX-font->line_height)
        desk_fill(&h->canvas,(struct desk_rect){(int32_t)x,(int32_t)y,1,font->line_height},theme->accent);
    h->canvas.clip=saved;
}

int srvrui_sdl3_present(struct srvrui_sdl3 *h) {
    /* Never retain the SDL surface across resizes. SrvrUI's high byte is unused,
     * not alpha: explicitly use XRGB8888 and convert to the host format. */
    SDL_Surface *target = SDL_GetWindowSurface(h->window);
    if (!target) return -1;
    SDL_Surface *source = SDL_CreateSurfaceFrom(desk_canvas_pixel_width(&h->canvas), desk_canvas_pixel_height(&h->canvas),
        SDL_PIXELFORMAT_XRGB8888, h->pixels, h->canvas.stride * (int)sizeof(uint32_t));
    if (!source) return -1;
    bool ok = SDL_BlitSurfaceScaled(source, NULL, target, NULL, SDL_SCALEMODE_NEAREST);
    SDL_DestroySurface(source);
    return ok && SDL_UpdateWindowSurface(h->window) ? 0 : -1;
}

static uint32_t modifiers(SDL_Keymod mod) {
    return ((mod & SDL_KMOD_CTRL) ? SRV_KEY_CTRL : 0) |
        ((mod & SDL_KMOD_SHIFT) ? SRV_KEY_SHIFT : 0) |
        ((mod & SDL_KMOD_ALT) ? SRV_KEY_ALT : 0) |
        ((mod & SDL_KMOD_GUI) ? SRV_KEY_META : 0) |
        ((mod & SDL_KMOD_CAPS) ? SRV_KEY_CAPS : 0);
}

static int position(float value, float scale) {
    double n = floor(value / (double)scale);
    if (!isfinite(n)) return 0;
    if (n < INT32_MIN) return INT32_MIN;
    if (n > INT32_MAX) return INT32_MAX;
    return (int)n;
}

static unsigned insert_text(struct desk_edit *e, const char *text) {
    if (!text) return 0;
    size_t n = strlen(text);
    if (!desk_text_utf8_valid(text, n)) return DESK_EDIT_FULL;
    /* Match the editor's single-line contract; reject control characters rather
     * than hiding newlines in a field. Multiline accepts tabs and newlines. */
    for (size_t i=0; i<n; ++i) {
        unsigned char c = (unsigned char)text[i];
        if ((c < 32 && !(e->multiline && (c == '\n' || c == '\t'))) || c == 127)
            return DESK_EDIT_FULL;
    }
    int result = desk_text_buffer_insert(e->text, text, n);
    if (result < 0) return DESK_EDIT_FULL;
    if (!result) return 0;
    e->preferred_x = -1;
    desk_edit_reveal(e);
    return DESK_WIDGET_CHANGED | DESK_WIDGET_REDRAW;
}

static unsigned clipboard(struct desk_edit *e, unsigned flags) {
    if (flags & DESK_EDIT_PASTE) {
        char *text = SDL_GetClipboardText();
        if (!text) return SRVRUI_SDL3_ERROR;
        unsigned result = insert_text(e, text);
        SDL_free(text);
        return result;
    }
    struct desk_text_buffer *t = e->text;
    size_t lo = t->caret < t->anchor ? t->caret : t->anchor;
    size_t hi = t->caret > t->anchor ? t->caret : t->anchor;
    if (lo == hi) return 0;
    char *copy = malloc(hi-lo+1);
    if (!copy) { SDL_SetError("SrvrUI clipboard allocation failed"); return SRVRUI_SDL3_ERROR; }
    memcpy(copy, t->data+lo, hi-lo);
    copy[hi-lo] = 0;
    bool ok = SDL_SetClipboardText(copy);
    free(copy);
    if (!ok) return SRVRUI_SDL3_ERROR;
    /* A failed copy must never destroy the selected text. */
    if (flags & DESK_EDIT_CUT) return insert_text(e, "");
    return 0;
}

static int wheel_delta(double *rest, double delta) {
    if (!isfinite(delta)) return 0;
    *rest += delta;
    if (*rest > 8192) *rest = 8192;
    if (*rest < -8192) *rest = -8192;
    int whole = (int)*rest;
    *rest -= whole;
    return whole;
}

struct desk_action srvrui_sdl3_event(struct srvrui_sdl3 *h, const SDL_Event *ev) {
    struct desk_action result = {0};
    SDL_WindowID id = SDL_GetWindowID(h->window);
    SDL_WindowID event_id = 0;
    switch (ev->type) {
    case SDL_EVENT_QUIT: result.flags = SRVRUI_SDL3_QUIT; return result;
    case SDL_EVENT_MOUSE_MOTION: event_id=ev->motion.windowID; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: event_id=ev->button.windowID; break;
    case SDL_EVENT_MOUSE_WHEEL: event_id=ev->wheel.windowID; break;
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: event_id=ev->key.windowID; break;
    case SDL_EVENT_TEXT_INPUT: event_id=ev->text.windowID; break;
    case SDL_EVENT_TEXT_EDITING: event_id=ev->edit.windowID; break;
    default:
        if (ev->type >= SDL_EVENT_WINDOW_FIRST && ev->type <= SDL_EVENT_WINDOW_LAST)
            event_id=ev->window.windowID;
        else return result;
    }
    if (event_id != id) return result;
    switch (ev->type) {
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: result.flags=SRVRUI_SDL3_QUIT; break;
    case SDL_EVENT_WINDOW_RESIZED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        result.flags=resize_canvas(h,desk_canvas_scale(&h->canvas)) ? SRVRUI_SDL3_ERROR : SRVRUI_SDL3_LAYOUT | DESK_WIDGET_REDRAW;
        clear_preedit(h);
        h->down=0; h->wheel_x=h->wheel_y=0;
        (void)SDL_CaptureMouse(false);
        result.flags |= desk_ui_pointer(h->ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0).flags;
        break;
    case SDL_EVENT_WINDOW_EXPOSED: result.flags=DESK_WIDGET_REDRAW; break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        clear_preedit(h);
        h->down=0; h->wheel_x=h->wheel_y=0;
        (void)SDL_CaptureMouse(false);
        result.flags=desk_ui_window_focus(h->ui,0) | DESK_WIDGET_REDRAW;
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        result.flags=desk_ui_window_focus(h->ui,1) | DESK_WIDGET_REDRAW;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
        if (ev->button.button != SDL_BUTTON_LEFT) break;
        h->down=ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        int was_composing=h->down && h->composing;
        if (was_composing) clear_preedit(h);
        result=desk_ui_pointer(h->ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,
            .x=position(ev->button.x,h->coordinate_scale), .y=position(ev->button.y,h->coordinate_scale),
            .down=h->down,.pressed=h->down},ev->button.timestamp/1000);
        if (was_composing) result.flags |= DESK_WIDGET_REDRAW;
        /* SDL also captures automatically while held on supported backends. */
        (void)SDL_CaptureMouse(h->down && desk_ui_captured(h->ui));
        break;
    case SDL_EVENT_MOUSE_MOTION:
        /* The state in the event repairs a missed release, without activating. */
        if (h->down && !(ev->motion.state & SDL_BUTTON_LMASK)) {
            h->down=0;
            result=desk_ui_pointer(h->ui,(struct desk_widget_event){.type=DESK_WIDGET_CANCEL},0);
            (void)SDL_CaptureMouse(false);
        } else {
            int captured=desk_ui_captured(h->ui);
            result=desk_ui_pointer(h->ui,(struct desk_widget_event){.type=DESK_WIDGET_POINTER,
                .x=position(ev->motion.x,h->coordinate_scale), .y=position(ev->motion.y,h->coordinate_scale),
                .down=h->down},ev->motion.timestamp/1000);
            if(h->down && captured!=desk_ui_captured(h->ui))
                (void)SDL_CaptureMouse(desk_ui_captured(h->ui));
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL: {
        if (!h->ui->active) break;
        double sign=ev->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1;
        int dx=wheel_delta(&h->wheel_x,ev->wheel.x*sign*32);
        int dy=wheel_delta(&h->wheel_y,-ev->wheel.y*sign*32);
        result=desk_ui_scroll(h->ui,position(ev->wheel.mouse_x,h->coordinate_scale),
            position(ev->wheel.mouse_y,h->coordinate_scale),dx,dy);
        break;
    }
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: {
        /* Composing keys belong to the native input method, not the document. */
        if (h->composing && !(ev->key.mod & (SDL_KMOD_CTRL|SDL_KMOD_GUI))) break;
        struct srv_key_event key={.abi_version=SRV_KEY_EVENT_VERSION,.struct_size=sizeof(key),
            .time_us=ev->key.timestamp/1000,.usage=(uint32_t)ev->key.scancode,
            .modifiers=modifiers(ev->key.mod),.flags=(ev->type==SDL_EVENT_KEY_DOWN?SRV_KEY_DOWN_EVENT:0) |
                (ev->key.repeat?SRV_KEY_REPEAT:0)};
        /* Image commands are physical shortcuts; text entry remains driven by
         * committed SDL text events. Do not route shortcuts through a flyout. */
        if (ev->type==SDL_EVENT_KEY_DOWN && h->ui->active && !desk_ui_flyout_active(h->ui) &&
            h->ui->focus>=0 && (unsigned)h->ui->focus<h->ui->count &&
            h->ui->controls[h->ui->focus].kind==DESK_CONTROL_IMAGE &&
            !(ev->key.mod & (SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI))) {
            int shift=(ev->key.mod & SDL_KMOD_SHIFT)!=0;
            switch (ev->key.scancode) {
            case SDL_SCANCODE_EQUALS: key.codepoint=shift?'+':'='; break;
            case SDL_SCANCODE_MINUS: if (!shift) key.codepoint='-'; break;
            case SDL_SCANCODE_0: if (!shift) key.codepoint='0'; break;
            case SDL_SCANCODE_1: if (!shift) key.codepoint='1'; break;
            case SDL_SCANCODE_KP_PLUS: if (!shift) key.codepoint='+'; break;
            case SDL_SCANCODE_KP_MINUS: if (!shift) key.codepoint='-'; break;
            case SDL_SCANCODE_KP_0: if (!shift) key.codepoint='0'; break;
            case SDL_SCANCODE_KP_1: if (!shift) key.codepoint='1'; break;
            default: break;
            }
        }
        int captured=desk_ui_captured(h->ui);
        result=desk_ui_key(h->ui,&key);
        if(h->down && captured && !desk_ui_captured(h->ui)) (void)SDL_CaptureMouse(false);
        struct desk_edit *e=focused_edit(h);
        if (e && (result.flags & (DESK_EDIT_COPY|DESK_EDIT_CUT|DESK_EDIT_PASTE)))
            result.flags |= clipboard(e,result.flags);
        break;
    }
    case SDL_EVENT_TEXT_EDITING:
        if (focused_text_control(h)) {
            const char *text=ev->edit.text;
            char *copy=NULL;
            if (text && *text && desk_text_utf8_valid(text,strlen(text))) {
                size_t n=strlen(text)+1; copy=malloc(n);
                if (!copy) { result.flags=SRVRUI_SDL3_ERROR; break; }
                memcpy(copy,text,n);
            }
            clear_preedit(h); h->preedit=copy; h->composing=copy!=NULL;
            h->preedit_start=ev->edit.start; h->preedit_length=ev->edit.length;
            result.flags=DESK_WIDGET_REDRAW;
        }
        break;
    case SDL_EVENT_TEXT_INPUT: {
        struct desk_edit *e=focused_edit(h);
        if (h->composing) result.flags |= DESK_WIDGET_REDRAW;
        clear_preedit(h);
        if (e) {
            result.id=h->ui->controls[h->ui->focus].id;
            result.flags|=insert_text(e,ev->text.text);
        } else if (focused_text_control(h) && ev->text.text &&
                   desk_text_utf8_valid(ev->text.text,strlen(ev->text.text))) {
            const char *p=ev->text.text;
            while (*p) {
                struct srv_key_event key={.abi_version=SRV_KEY_EVENT_VERSION,
                    .struct_size=sizeof(key), .time_us=ev->text.timestamp/1000,
                    .flags=SRV_KEY_DOWN_EVENT, .codepoint=desk_utf8_next(&p)};
                struct desk_action next=desk_ui_key(h->ui,&key);
                result.id=next.id;
                result.flags|=next.flags;
            }
        }
        break;
    }
    default: break;
    }
    if (srvrui_sdl3_sync_text_input(h)) result.flags |= SRVRUI_SDL3_ERROR;
    return result;
}
