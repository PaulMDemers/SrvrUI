#ifndef SRVROS_DESK_FORM_H
#define SRVROS_DESK_FORM_H
#include <srvros/desk_slider.h>
/* Zero-initialize switches and steppers before configuration. */
struct desk_switch { struct desk_check check; };
void desk_switch_configure(struct desk_switch *,struct desk_rect,int enabled,int checked);
unsigned desk_switch_event(struct desk_switch *,struct desk_widget_event);
unsigned desk_switch_key(struct desk_switch *,const struct srv_key_event *);
void desk_switch_draw(struct desk_canvas *,const struct desk_switch *,const char *,const struct desk_theme *);
struct desk_stepper {
    struct desk_rect frame;
    int32_t minimum,maximum,value;
    uint32_t step;
    int enabled,focused,armed,inside;
};
void desk_stepper_init(struct desk_stepper *);
int desk_stepper_range(struct desk_stepper *,int32_t minimum,int32_t maximum,uint32_t step);
void desk_stepper_configure(struct desk_stepper *,struct desk_rect,int enabled);
unsigned desk_stepper_set(struct desk_stepper *,int64_t value);
unsigned desk_stepper_event(struct desk_stepper *,struct desk_widget_event);
unsigned desk_stepper_key(struct desk_stepper *,const struct srv_key_event *);
void desk_stepper_draw(struct desk_canvas *,const struct desk_stepper *,const struct desk_theme *);
/* Slider values are integer fixed-point units; the caller chooses a positive
 * scale (e.g. 100 for hundredths) and formats values in application code. */
/* Signed fraction magnitude must be smaller than scale. Nonzero parts must
 * have matching signs. Scale is 1..1000000000. Results outside the slider
 * range or int32 units are rejected; outputs are unchanged on failure. */
int desk_slider_from_parts(const struct desk_slider *,int32_t whole,int32_t fraction,uint32_t scale,int32_t *units);
int desk_slider_to_parts(const struct desk_slider *,int32_t units,uint32_t scale,int32_t *whole,int32_t *fraction);
/* phase is caller-controlled and wraps every 1000 units. */
void desk_indeterminate_draw(struct desk_canvas *,struct desk_rect,const struct desk_theme *,uint32_t phase);
#endif
