#include <srvros/desk_form.h>
#include <srvros/desk_ui.h>
#include <assert.h>
#include <limits.h>
#include <string.h>
enum { W = 103, H = 83, STRIDE = W * 2 + 7, ROWS = H * 2 };
static uint32_t full[STRIDE * ROWS + 2], tiled[STRIDE * ROWS + 2];
static void scene(struct desk_canvas *c, const struct desk_theme *t) {
    struct desk_switch sw = {0};
    desk_switch_configure(&sw, (struct desk_rect){-3, 2, 70, 24}, 1, 1);
    desk_switch_draw(c, &sw, "Label", t);
    desk_switch_configure(&sw, (struct desk_rect){45, 28, 50, 24}, 0, 0);
    desk_switch_draw(c, &sw, 0, t);
    struct desk_stepper step;
    desk_stepper_init(&step);
    desk_stepper_configure(&step, (struct desk_rect){3, 29, 40, 24}, 1);
    desk_stepper_draw(c, &step, t);
    desk_indeterminate_draw(c, (struct desk_rect){-5, 59, 110, 12}, t, 537);
}
static void drawing(void) {
    for (unsigned scale = 1; scale <= 2; scale++)
        for (unsigned style = 0; style < 3; style++) {
            int stride = W * scale + 7, rows = H * scale;
            size_t count = (size_t)stride * rows + 2;
            for (size_t i = 0; i < count; i++)
                full[i] = tiled[i] = 0x91abcdef;
            struct desk_canvas a, b;
            struct desk_theme theme;
            assert(!desk_theme_configure_style(&theme, style, 1, 2, 16));
            assert(!desk_canvas_init_scaled(&a, full + 1, W, H, stride, scale));
            assert(!desk_canvas_init_scaled(&b, tiled + 1, W, H, stride, scale));
            scene(&a, &theme);
            for (int y = 0; y < H; y += 7)
                for (int x = 0; x < W; x += 11) {
                    desk_clip(&b, (struct desk_rect){x, y, 11, 7});
                    scene(&b, &theme);
                }
            assert(!memcmp(full, tiled, count * sizeof(*full)));
            assert(full[0] == 0x91abcdef && full[count - 1] == 0x91abcdef);
            for (int y = 0; y < rows; y++)
                for (int x = W * (int)scale; x < stride; x++)
                    assert(full[1 + y * stride + x] == 0x91abcdef);
        }
}
static void activity_phase(void) {
    uint32_t a[100 * 12], b[100 * 12], c[100 * 12];
    struct desk_canvas ca, cb, cc;
    memset(a, 0, sizeof a); memset(b, 0, sizeof b); memset(c, 0, sizeof c);
    assert(!desk_canvas_init_scaled(&ca, a, 100, 12, 100, 1));
    assert(!desk_canvas_init_scaled(&cb, b, 100, 12, 100, 1));
    assert(!desk_canvas_init_scaled(&cc, c, 100, 12, 100, 1));
    desk_indeterminate_draw(&ca, (struct desk_rect){0,0,100,12}, &desk_theme_silver, 250);
    desk_indeterminate_draw(&cb, (struct desk_rect){0,0,100,12}, &desk_theme_silver, 1250);
    desk_indeterminate_draw(&cc, (struct desk_rect){0,0,100,12}, &desk_theme_silver, 500);
    assert(!memcmp(a, b, sizeof a));
    assert(memcmp(a, c, sizeof a));
    memset(b, 0, sizeof b);
    desk_indeterminate_draw(&cb, (struct desk_rect){0,0,100,12}, &desk_theme_silver, 250);
    assert(!memcmp(a, b, sizeof a));
}
static void routed_fraction_slider(void) {
    struct desk_slider s; struct desk_ui ui;
    int32_t units, whole, fraction;
    struct srv_key_event key={.usage=SRV_KEY_RIGHT,.flags=SRV_KEY_DOWN_EVENT};
    desk_slider_init(&s);
    assert(!desk_slider_range(&s,-125,125,50));
    desk_slider_configure(&s,(struct desk_rect){0,0,100,24},1);
    desk_ui_init(&ui); assert(!desk_ui_add(&ui,5,DESK_CONTROL_SLIDER,&s,0));
    desk_ui_focus(&ui,5);
    key.usage=SRV_KEY_HOME; desk_ui_key(&ui,&key);
    assert(!desk_slider_to_parts(&s,s.value,100,&whole,&fraction));
    assert(whole==-1 && fraction==-25);
    key.usage=SRV_KEY_RIGHT;
    assert(desk_ui_key(&ui,&key).flags & DESK_WIDGET_CHANGED);
    assert(s.value==-75);
    assert(!desk_slider_to_parts(&s,s.value,100,&whole,&fraction));
    assert(whole==0 && fraction==-75);
    assert(!desk_slider_from_parts(&s,1,25,100,&units) && units==125);
    key.usage=SRV_KEY_END; desk_ui_key(&ui,&key);
    assert(s.value==units);
    assert(!desk_slider_to_parts(&s,s.value,100,&whole,&fraction));
    assert(whole==1 && fraction==25);
}
int main(void) {
    activity_phase(); routed_fraction_slider();
    drawing();
    struct desk_slider slider;
    desk_slider_init(&slider);
    assert(!desk_slider_range(&slider, INT_MIN, INT_MAX, 1));
    int32_t units = 123, whole = 9, fraction = 9;
    assert(!desk_slider_from_parts(&slider, -1, -25, 100, &units) && units == -125);
    assert(!desk_slider_to_parts(&slider, units, 100, &whole, &fraction) && whole == -1 &&
           fraction == -25);
    assert(!desk_slider_from_parts(&slider, 0, -5, 100, &units) && units == -5);
    assert(desk_slider_from_parts(&slider, 1, -1, 100, &units) == -1 && units == -5);
    assert(desk_slider_from_parts(&slider, INT_MAX, 0, 100, &units) == -1 && units == -5);
    assert(desk_slider_from_parts(&slider, 0, 100, 100, &units) == -1);
    assert(desk_slider_to_parts(&slider, units, 0, &whole, &fraction) == -1 && whole == -1 &&
           fraction == -25);

    struct desk_switch sw = {0};
    desk_switch_configure(&sw, (struct desk_rect){0, 0, 100, 24}, 1, 0);
    desk_switch_event(&sw, (struct desk_widget_event){.type = DESK_WIDGET_FOCUS_IN});
    struct srv_key_event key = {.usage = SRV_KEY_SPACE, .flags = SRV_KEY_DOWN_EVENT};
    assert(desk_switch_key(&sw, &key) & DESK_WIDGET_CHANGED);
    assert(sw.check.checked);
    desk_switch_event(&sw,
                      (struct desk_widget_event){
                          .type = DESK_WIDGET_POINTER, .x = 4, .y = 4, .pressed = 1, .down = 1});
    desk_switch_event(&sw, (struct desk_widget_event){.type = DESK_WIDGET_CANCEL});
    assert(!(desk_switch_event(
                 &sw, (struct desk_widget_event){.type = DESK_WIDGET_POINTER, .x = 4, .y = 4}) &
             DESK_WIDGET_CHANGED));
    assert(sw.check.checked);
    struct desk_stepper s;
    desk_stepper_init(&s);
    assert(!desk_stepper_range(&s, INT_MIN, INT_MAX, UINT_MAX));
    desk_stepper_configure(&s, (struct desk_rect){0, 0, 40, 20}, 1);
    desk_stepper_event(&s, (struct desk_widget_event){.type = DESK_WIDGET_FOCUS_IN});
    key.usage = SRV_KEY_RIGHT;
    assert(desk_stepper_key(&s, &key) & DESK_WIDGET_CHANGED);
    assert(s.value == INT_MAX);
    key.usage = SRV_KEY_LEFT;
    desk_stepper_key(&s, &key);
    assert(s.value == INT_MIN);
    desk_stepper_event(&s,
                       (struct desk_widget_event){
                           .type = DESK_WIDGET_POINTER, .x = 30, .y = 10, .pressed = 1, .down = 1});
    desk_stepper_event(&s,
                       (struct desk_widget_event){.type = DESK_WIDGET_POINTER, .x = 10, .y = 10});
    assert(s.value == INT_MIN);
    desk_stepper_event(&s,
                       (struct desk_widget_event){
                           .type = DESK_WIDGET_POINTER, .x = 30, .y = 10, .pressed = 1, .down = 1});
    desk_stepper_configure(&s, (struct desk_rect){0, 0, 40, 20}, 0);
    assert(!s.armed && !s.focused);
    desk_stepper_configure(&s, (struct desk_rect){0, -20000, 40, 20}, 1);
    assert(!s.enabled && !s.armed);
    desk_switch_configure(&sw, (struct desk_rect){0, 0, 20, 20}, 1, 0);
    assert(!sw.check.button.enabled);
    desk_stepper_init(&s);
    desk_stepper_configure(&s, (struct desk_rect){0, -5, 40, 20}, 1);
    desk_stepper_event(&s,
                       (struct desk_widget_event){
                           .type = DESK_WIDGET_POINTER, .x = 5, .y = 5, .pressed = 1, .down = 1});
    assert(!(desk_stepper_event(
                 &s, (struct desk_widget_event){.type = DESK_WIDGET_POINTER, .x = 5, .y = 5}) &
             DESK_WIDGET_ACTIVATED));
    return 0;
}
