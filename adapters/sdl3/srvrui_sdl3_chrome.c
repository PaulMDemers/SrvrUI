#include "srvrui_sdl3_chrome.h"

SDL_HitTestResult srvrui_sdl3_chrome_hit(const struct srvrui_sdl3_chrome *bar,int x,int y) {
    if(!bar || !bar->host) return SDL_HITTEST_NORMAL;
    const struct desk_canvas *c=&bar->host->canvas;
    if(x<0 || y<0 || x>=c->width || y>=c->height) return SDL_HITTEST_NORMAL;
    SDL_WindowFlags flags=SDL_GetWindowFlags(bar->host->window);
    if(flags & SDL_WINDOW_FULLSCREEN) return SDL_HITTEST_NORMAL;
    if(!(flags & SDL_WINDOW_MAXIMIZED)) {
        int left=x<5, right=x>=c->width-5;
        if(y<5) return left?SDL_HITTEST_RESIZE_TOPLEFT:right?SDL_HITTEST_RESIZE_TOPRIGHT:SDL_HITTEST_RESIZE_TOP;
        if(y>=c->height-5) return left?SDL_HITTEST_RESIZE_BOTTOMLEFT:right?SDL_HITTEST_RESIZE_BOTTOMRIGHT:SDL_HITTEST_RESIZE_BOTTOM;
        if(left) return SDL_HITTEST_RESIZE_LEFT;
        if(right) return SDL_HITTEST_RESIZE_RIGHT;
    }
    return desk_widget_contains(bar->drag,x,y) && !desk_widget_contains(bar->exclude,x,y)
        ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
}
static SDL_HitTestResult SDLCALL hit(SDL_Window *w,const SDL_Point *p,void *data) {
    const struct srvrui_sdl3_chrome *bar=data;
    if(!bar->host || bar->host->window!=w) return SDL_HITTEST_NORMAL;
    double scale=bar->host->coordinate_scale;
    double x=p->x/scale,y=p->y/scale;
    if(!(x>=0 && y>=0 && x<bar->host->canvas.width && y<bar->host->canvas.height))
        return SDL_HITTEST_NORMAL;
    return srvrui_sdl3_chrome_hit(bar,(int)x,(int)y);
}
int srvrui_sdl3_chrome_attach(struct srvrui_sdl3_chrome *bar,struct srvrui_sdl3 *host) {
    if(!bar || bar->host || !host || !host->window) return 0;
    SDL_WindowFlags flags=SDL_GetWindowFlags(host->window);
    if(!(flags & SDL_WINDOW_RESIZABLE) || (flags & (SDL_WINDOW_FULLSCREEN|SDL_WINDOW_BORDERLESS))) return 0;
    if(!SDL_SetWindowHitTest(host->window,hit,bar)) return 0;
    if(!SDL_SetWindowBordered(host->window,false)) {
        SDL_SetWindowHitTest(host->window,NULL,NULL);
        return 0;
    }
    bar->host=host;
    return 1;
}
void srvrui_sdl3_chrome_layout(struct srvrui_sdl3_chrome *bar,struct desk_rect drag,struct desk_rect exclude) {
    bar->drag=drag;
    bar->exclude=exclude;
}
unsigned srvrui_sdl3_chrome_command(struct srvrui_sdl3_chrome *bar,enum srvrui_window_command cmd) {
    if(!bar || !bar->host) return SRVRUI_SDL3_ERROR;
    SDL_Window *w=bar->host->window;
    bool ok;
    switch(cmd) {
    case SRVRUI_CLOSE: return SRVRUI_SDL3_QUIT;
    case SRVRUI_MINIMIZE: ok=SDL_MinimizeWindow(w); break;
    case SRVRUI_TOGGLE_MAXIMIZE:
        ok=(SDL_GetWindowFlags(w)&SDL_WINDOW_MAXIMIZED)?SDL_RestoreWindow(w):SDL_MaximizeWindow(w);
        break;
    default: return SRVRUI_SDL3_ERROR;
    }
    return ok?DESK_WIDGET_REDRAW:SRVRUI_SDL3_ERROR;
}
void srvrui_sdl3_chrome_detach(struct srvrui_sdl3_chrome *bar) {
    if(!bar || !bar->host) return;
    SDL_Window *w=bar->host->window;
    SDL_SetWindowHitTest(w,NULL,NULL);
    SDL_SetWindowBordered(w,true);
    *bar=(struct srvrui_sdl3_chrome){0};
}
