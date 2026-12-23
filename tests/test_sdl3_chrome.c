#include "srvrui_sdl3_chrome.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    struct srvrui_sdl3 host;
    struct srvrui_sdl3_chrome bar={0};
    struct desk_ui ui;
    desk_ui_init(&ui);
    assert(SDL_Init(SDL_INIT_VIDEO));
    SDL_Window *window=SDL_CreateWindow("Chrome test",420,500,SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIDDEN);
    assert(window && !srvrui_sdl3_init(&host,window,&ui));
    int attached=srvrui_sdl3_chrome_attach(&bar,&host);
    printf("%s chrome %s\n",SDL_GetCurrentVideoDriver(),attached?"active":"native fallback");
    assert(!!(SDL_GetWindowFlags(window)&SDL_WINDOW_BORDERLESS)==attached);
    /* Exercise the logical regions even on the dummy driver. */
    struct srvrui_sdl3_chrome regions={.host=&host};
    srvrui_sdl3_chrome_layout(&regions,(struct desk_rect){0,0,300,50},(struct desk_rect){120,10,80,32});
    for(unsigned scale=1;scale<=2;scale++) {
        assert(!srvrui_sdl3_set_density(&host,scale));
        assert(srvrui_sdl3_chrome_hit(&regions,15,15)==SDL_HITTEST_DRAGGABLE);
        assert(srvrui_sdl3_chrome_hit(&regions,120,25)==SDL_HITTEST_NORMAL);
        assert(srvrui_sdl3_chrome_hit(&regions,300,20)==SDL_HITTEST_NORMAL);
        assert(srvrui_sdl3_chrome_hit(&regions,1,1)==SDL_HITTEST_RESIZE_TOPLEFT);
        assert(srvrui_sdl3_chrome_hit(&regions,host.canvas.width-1,host.canvas.height-1)==SDL_HITTEST_RESIZE_BOTTOMRIGHT);
        assert(srvrui_sdl3_chrome_hit(&regions,-1,0)==SDL_HITTEST_NORMAL);
    }
    if(attached) assert(srvrui_sdl3_chrome_command(&bar,SRVRUI_CLOSE)==SRVRUI_SDL3_QUIT);
    srvrui_sdl3_chrome_detach(&bar);
    assert(!(SDL_GetWindowFlags(window)&SDL_WINDOW_BORDERLESS));
    assert(srvrui_sdl3_chrome_command(&bar,SRVRUI_CLOSE)==SRVRUI_SDL3_ERROR);
    srvrui_sdl3_chrome_detach(&bar);
    srvrui_sdl3_destroy(&host);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
