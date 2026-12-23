#include "srvrui_sdl3_image.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#endif

int main(void) {
    /* 2x2, 24-bit bottom-up BMP; each six-byte row has two padding bytes. */
    unsigned char bmp[] = {
        0x42,0x4d,70,0,0,0,0,0,0,0,54,0,0,0,40,0,0,0,
        2,0,0,0,2,0,0,0,1,0,24,0,0,0,0,0,16,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        255,0,0,255,255,255,0,0, 0,0,255,0,255,0,0,0
    };
    struct srvrui_sdl3_image owner={0}; struct desk_image view, before;
    FILE *f; int loaded;
    desk_image_init(&view);
    desk_image_configure(&view,(struct desk_rect){0,0,3,3},1);
    assert(srvrui_sdl3_image_load_memory(&owner,&view,bmp,sizeof bmp)==0);
    assert(view.width==2 && view.height==2);
    assert(view.pixels[0]==0xffff0000u && view.pixels[1]==0xff00ff00u);
    assert(view.pixels[2]==0xff0000ffu && view.pixels[3]==0xffffffffu);
    desk_image_actual(&view); desk_image_zoom(&view,1); desk_image_scroll(&view,1,1); before=view;
    assert(srvrui_sdl3_image_load_memory(&owner,&view,bmp,20)==-1);
    assert(memcmp(&before,&view,sizeof view)==0);
    assert(srvrui_sdl3_image_load_memory(&owner,&view,bmp,sizeof bmp-1)==-1);
    assert(memcmp(&before,&view,sizeof view)==0);
    assert(srvrui_sdl3_image_load_file(&owner,&view,"srvrui-image-test-missing/nonexistent.bmp")==-1);
    assert(memcmp(&before,&view,sizeof view)==0);
    bmp[18]=1; bmp[19]=0x10;
    assert(srvrui_sdl3_image_load_memory(&owner,&view,bmp,sizeof bmp)==-1);
    assert(memcmp(&before,&view,sizeof view)==0);
    bmp[18]=2; bmp[19]=0;
    /* Exclusive creation avoids overwriting an existing fixture. */
#ifdef _WIN32
    { int fd=_open("srvrui-image-test-fixture.bmp",_O_CREAT|_O_EXCL|_O_WRONLY|_O_BINARY,_S_IREAD|_S_IWRITE);
      assert(fd>=0); f=_fdopen(fd,"wb"); assert(f); }
#else
    f=fopen("srvrui-image-test-fixture.bmp","wbx"); assert(f);
#endif
    assert(fwrite(bmp,1,sizeof bmp,f)==sizeof bmp); assert(!fclose(f));
    loaded=srvrui_sdl3_image_load_file(&owner,&view,"srvrui-image-test-fixture.bmp");
    assert(remove("srvrui-image-test-fixture.bmp")==0);
    assert(loaded==0);
    assert(srvrui_sdl3_image_load_memory(&owner,&view,bmp,sizeof bmp)==0);
    srvrui_sdl3_image_destroy(&owner,&view);
    assert(!owner.pixels && !view.pixels);
    srvrui_sdl3_image_destroy(&owner,&view);
    return 0;
}
