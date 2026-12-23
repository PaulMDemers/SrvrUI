#ifndef SRVRUI_SDL3_IMAGE_H
#define SRVRUI_SDL3_IMAGE_H
#include <stddef.h>
#include <stdint.h>
#include <srvros/desk_image.h>
/* Load BMP from a UTF-8 local path or encoded memory. Loads return 0 on
 * success and -1 on failure, preserving the existing view on failure.
 * Initialize the owner to zero; the image view borrows the owned pixels. The same view
 * must be used for loads and destruction, and must outlive this owner.
 * Each owner is paired with one view; do not copy the owner or share it
 * between views. Destroy before discarding or replacing the view. */
struct srvrui_sdl3_image { uint32_t *pixels; };
int srvrui_sdl3_image_load_memory(struct srvrui_sdl3_image *owner, struct desk_image *view, const void *bytes, size_t size);
int srvrui_sdl3_image_load_file(struct srvrui_sdl3_image *owner, struct desk_image *view, const char *path);
void srvrui_sdl3_image_destroy(struct srvrui_sdl3_image *owner, struct desk_image *view);
#endif
