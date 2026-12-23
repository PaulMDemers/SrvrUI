#ifndef SRVROS_DESK_CONTENT_H
#define SRVROS_DESK_CONTENT_H
#include <srvros/desk_widgets.h>
/* Pixels are borrowed immutable ARGB; stride is in pixels. Keep them alive
 * until replaced or until the button is no longer drawn. */
struct desk_image_button { struct desk_button button; const uint32_t *pixels; uint32_t width,height,stride; };
void desk_image_button_configure(struct desk_image_button *v,struct desk_rect frame,int enabled);
int desk_image_button_set(struct desk_image_button *v,const uint32_t *pixels,uint32_t width,uint32_t height,uint32_t stride);
void desk_image_button_draw(struct desk_canvas *c,const struct desk_image_button *v,const struct desk_theme *theme);
/* Runs and their NUL-terminated UTF-8 text are borrowed. Wraps at glyph
 * boundaries; explicit newlines start a new line. No shaping or kerning. */
struct desk_text_run { const char *text; const struct desk_font *font; uint32_t color; };
int desk_runs_height(const struct desk_text_run *runs,size_t count,int width);
void desk_runs_draw(struct desk_canvas *c,struct desk_rect frame,const struct desk_text_run *runs,size_t count);
#endif
