#include "srvrui_sdl3_image.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

static int fail(const char *message) { SDL_SetError("%s", message); return -1; }
static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
int srvrui_sdl3_image_load_memory(struct srvrui_sdl3_image *owner, struct desk_image *view, const void *bytes, size_t size) {
    const unsigned char *p = bytes;
    uint32_t w, h, raw_h, dib, offset, declared;
    SDL_IOStream *io;
    SDL_Surface *surface, *converted;
    uint32_t *pixels;
    if (!owner || !view || !p || size < 54 || size > SRV_IMAGE_MAX_FILE || p[0]!='B' || p[1]!='M') return fail("Invalid BMP header or size");
    dib=le32(p+14); offset=le32(p+10); declared=le32(p+2);
    if (dib<40 || dib>size-14 || offset<14u+dib || offset>size || declared>size || declared<offset) return fail("Invalid BMP ranges");
    w=le32(p+18); raw_h=le32(p+22);
    if (!raw_h || raw_h==0x80000000u) return fail("Invalid BMP height");
    h=(raw_h & 0x80000000u) ? (~raw_h+1u) : raw_h;
    if (!w || w>SRV_IMAGE_MAX_DIMENSION || h>SRV_IMAGE_MAX_DIMENSION || (uint64_t)w*h>SRV_IMAGE_MAX_PIXELS) return fail("BMP dimensions exceed limits");
    if (le32(p+30)==0) {
        unsigned bits=(unsigned)p[28] | ((unsigned)p[29]<<8);
        if (!bits || bits>32 || (((uint64_t)w*bits+31)/32)*4*h > declared-offset) return fail("Truncated BMP pixels");
    }
    io=SDL_IOFromConstMem(bytes,size);
    if (!io) return -1;
    surface=SDL_LoadBMP_IO(io,true);
    if (!surface) return -1;
    if (surface->w!=(int)w || surface->h!=(int)h) { SDL_DestroySurface(surface); return fail("BMP dimensions changed during decode"); }
    converted=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_ARGB8888);
    SDL_DestroySurface(surface);
    if (!converted) return -1;
    pixels=malloc((size_t)w*h*sizeof(*pixels));
    if (!pixels) { SDL_DestroySurface(converted); return fail("Out of memory"); }
    for (uint32_t y=0;y<h;y++) memcpy(pixels+(size_t)y*w,(const unsigned char *)converted->pixels+(size_t)y*converted->pitch,(size_t)w*4);
    SDL_DestroySurface(converted);
    if (desk_image_set(view,pixels,w,h)) { free(pixels); return fail("Image view rejected pixels"); }
    free(owner->pixels); owner->pixels=pixels;
    return 0;
}
int srvrui_sdl3_image_load_file(struct srvrui_sdl3_image *owner, struct desk_image *view, const char *path) {
    SDL_IOStream *io; Sint64 length; void *bytes; int result;
    if (!owner || !view || !path) return fail("Invalid image file arguments");
    io=SDL_IOFromFile(path,"rb");
    if (!io) return -1;
    length=SDL_GetIOSize(io);
    if (length<=0 || length>SRV_IMAGE_MAX_FILE) { SDL_CloseIO(io); return fail("Invalid image file size"); }
    bytes=malloc((size_t)length);
    if (!bytes) { SDL_CloseIO(io); return fail("Out of memory"); }
    if (SDL_ReadIO(io,bytes,(size_t)length)!=(size_t)length) { free(bytes); SDL_CloseIO(io); return fail("Could not read image file"); }
    SDL_CloseIO(io);
    result=srvrui_sdl3_image_load_memory(owner,view,bytes,(size_t)length);
    free(bytes); return result;
}
void srvrui_sdl3_image_destroy(struct srvrui_sdl3_image *owner, struct desk_image *view) {
    if (!owner) return;
    if (view && view->pixels==owner->pixels && owner->pixels) desk_image_set(view,NULL,0,0);
    free(owner->pixels); owner->pixels=NULL;
}
