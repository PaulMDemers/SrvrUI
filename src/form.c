#include <srvros/desk_form.h>
#include <string.h>
void desk_switch_configure(struct desk_switch *s, struct desk_rect r, int enabled, int checked) {
    desk_check_configure(&s->check, r, enabled && r.w >= 44 && r.h >= 20, checked, 0);
}
unsigned desk_switch_event(struct desk_switch *s, struct desk_widget_event e) {
    return desk_check_event(&s->check, e);
}
unsigned desk_switch_key(struct desk_switch *s, const struct srv_key_event *k) {
    if (k->flags & SRV_KEY_CANCEL)
        return desk_switch_event(s, (struct desk_widget_event){.type = DESK_WIDGET_CANCEL});
    if (!(k->flags & SRV_KEY_DOWN_EVENT) || (k->flags & SRV_KEY_REPEAT) ||
        (k->modifiers & (SRV_KEY_CTRL | SRV_KEY_ALT | SRV_KEY_META)) ||
        (k->usage != SRV_KEY_ENTER && k->usage != SRV_KEY_SPACE))
        return 0;
    return desk_switch_event(s, (struct desk_widget_event){.type = DESK_WIDGET_ACTIVATE});
}
void desk_switch_draw(struct desk_canvas *c, const struct desk_switch *s, const char *label,
                      const struct desk_theme *t) {
    const struct desk_button *b = &s->check.button;
    struct desk_rect r = b->frame, old = c->clip;
    if (r.w < 44 || r.h < 20)
        return;
    desk_clip(c, desk_intersect(old, r));
    if (b->focused) {
        desk_fill(c, (struct desk_rect){r.x, r.y, r.w, 1}, t->accent);
        desk_fill(c, (struct desk_rect){r.x, r.y + r.h - 1, r.w, 1}, t->accent);
        desk_fill(c, (struct desk_rect){r.x, r.y, 1, r.h}, t->accent);
        desk_fill(c, (struct desk_rect){r.x + r.w - 1, r.y, 1, r.h}, t->accent);
    }
    int x = r.x + 3, y = r.y + (r.h - 18) / 2;
    uint32_t track = b->enabled && s->check.checked ? t->accent : t->track;
    uint32_t thumb = b->enabled ? t->thumb : t->muted;
    desk_theme_glass(c, (struct desk_rect){x, y, 36, 18}, track, track, 255, 9);
    desk_theme_glass(c, (struct desk_rect){x + (s->check.checked ? 19 : 1), y + 1, 16, 16}, thumb,
                     thumb, 255, 8);
    if (label && r.w > 44 && r.h >= t->body->line_height)
        desk_label_draw(c,
                        (struct desk_rect){r.x + 43, r.y + (r.h - t->body->line_height) / 2,
                                           r.w - 44, t->body->line_height},
                        t->body, label, b->enabled ? t->text : t->muted);
    c->clip = old;
}
void desk_stepper_init(struct desk_stepper *s) {
    *s = (struct desk_stepper){.maximum = 100, .step = 1};
}
unsigned desk_stepper_set(struct desk_stepper *s, int64_t v) {
    if (v < s->minimum)
        v = s->minimum;
    if (v > s->maximum)
        v = s->maximum;
    if (v == s->value)
        return 0;
    s->value = (int32_t)v;
    return DESK_WIDGET_CHANGED | DESK_WIDGET_REDRAW;
}
int desk_stepper_range(struct desk_stepper *s, int32_t min, int32_t max, uint32_t step) {
    if (max < min || !step)
        return -1;
    s->minimum = min;
    s->maximum = max;
    s->step = step;
    s->armed = s->inside = 0;
    desk_stepper_set(s, s->value);
    if (min == max)
        s->enabled = s->focused = 0;
    return 0;
}
void desk_stepper_configure(struct desk_stepper *s, struct desk_rect r, int enabled) {
    if (r.x < -16384 || r.y < -16384 || r.x > 16384 || r.y > 16384 || r.w < 0 || r.h < 0 ||
        r.w > 16384 || r.h > 16384) {
        s->frame = (struct desk_rect){0};
        s->enabled = s->focused = s->armed = s->inside = 0;
        return;
    }
    if (memcmp(&s->frame, &r, sizeof r) || !enabled)
        s->armed = s->inside = 0;
    s->frame = r;
    s->enabled = enabled && r.w >= 40 && r.h >= 20 && s->step && s->minimum < s->maximum;
    if (!s->enabled)
        s->focused = s->armed = s->inside = 0;
}
static int part(const struct desk_stepper *s, int x, int y) {
    return !desk_widget_contains(s->frame, x, y) ? 0 : (x < s->frame.x + s->frame.w / 2 ? -1 : 1);
}
unsigned desk_stepper_event(struct desk_stepper *s, struct desk_widget_event e) {
    if (e.type == DESK_WIDGET_CANCEL || e.type == DESK_WIDGET_FOCUS_OUT) {
        int changed = s->armed || (e.type == DESK_WIDGET_FOCUS_OUT && s->focused);
        s->armed = s->inside = 0;
        if (e.type == DESK_WIDGET_FOCUS_OUT)
            s->focused = 0;
        return changed ? DESK_WIDGET_REDRAW : 0;
    }
    if (!s->enabled)
        return 0;
    if (e.type == DESK_WIDGET_FOCUS_IN) {
        s->focused = 1;
        return DESK_WIDGET_REDRAW;
    }
    if (e.type != DESK_WIDGET_POINTER)
        return 0;
    if (e.pressed) {
        s->armed = e.down ? part(s, e.x, e.y) : 0;
        s->inside = s->armed != 0;
        return s->armed ? DESK_WIDGET_REDRAW : 0;
    }
    if (!s->armed)
        return 0;
    int inside = part(s, e.x, e.y) == s->armed, changed = inside != s->inside;
    s->inside = inside;
    if (e.down)
        return changed ? DESK_WIDGET_REDRAW : 0;
    int direction = s->armed;
    s->armed = s->inside = 0;
    unsigned result =
        inside ? desk_stepper_set(s, (int64_t)s->value + (int64_t)direction * s->step) : 0;
    return DESK_WIDGET_REDRAW | result |
           ((result & DESK_WIDGET_CHANGED) ? DESK_WIDGET_ACTIVATED : 0);
}
unsigned desk_stepper_key(struct desk_stepper *s, const struct srv_key_event *k) {
    if (k->flags & SRV_KEY_CANCEL)
        return desk_stepper_event(s, (struct desk_widget_event){.type = DESK_WIDGET_CANCEL});
    if (!s->enabled || !s->focused || !(k->flags & SRV_KEY_DOWN_EVENT) ||
        (k->modifiers & (SRV_KEY_CTRL | SRV_KEY_ALT | SRV_KEY_META)))
        return 0;
    int dir;
    switch (k->usage) {
    case SRV_KEY_LEFT:
    case SRV_KEY_DOWN:
        dir = -1;
        break;
    case SRV_KEY_RIGHT:
    case SRV_KEY_UP:
        dir = 1;
        break;
    default:
        return 0;
    }
    unsigned redraw = s->armed ? DESK_WIDGET_REDRAW : 0;
    s->armed = s->inside = 0;
    return redraw | desk_stepper_set(s, (int64_t)s->value + (int64_t)dir * s->step);
}
void desk_stepper_draw(struct desk_canvas *c, const struct desk_stepper *s,
                       const struct desk_theme *t) {
    struct desk_rect r = s->frame, old = c->clip;
    if (r.w < 40 || r.h < 20)
        return;
    desk_clip(c, desk_intersect(old, r));
    struct desk_rect a = {r.x, r.y, r.w / 2, r.h}, b = {r.x + r.w / 2, r.y, r.w - r.w / 2, r.h};
    desk_theme_panel(c, a, t, s->armed == -1 && s->inside, s->focused);
    desk_theme_panel(c, b, t, s->armed == 1 && s->inside, s->focused);
    int y = r.y + r.h / 2;
    uint32_t minus = s->enabled && s->value > s->minimum ? t->text : t->muted;
    uint32_t plus = s->enabled && s->value < s->maximum ? t->text : t->muted;
    desk_fill(c, (struct desk_rect){a.x + a.w / 2 - 4, y, 9, 1}, minus);
    desk_fill(c, (struct desk_rect){b.x + b.w / 2 - 4, y, 9, 1}, plus);
    desk_fill(c, (struct desk_rect){b.x + b.w / 2, y - 4, 1, 9}, plus);
    c->clip = old;
}
void desk_indeterminate_draw(struct desk_canvas *c, struct desk_rect r, const struct desk_theme *t,
                             uint32_t phase) {
    if (r.w <= 0 || r.h <= 0 || r.w > 16384 || r.h > 16384 || r.x < -16384 || r.y < -16384 ||
        r.x > 16384 || r.y > 16384)
        return;
    struct desk_rect old = c->clip;
    desk_clip(c, desk_intersect(old, r));
    desk_fill(c, r, t->track);
    int width = r.w / 3;
    if (width < 1)
        width = 1;
    int x = (int)(((uint64_t)(phase % 1000) * (r.w + width)) / 1000) - width;
    desk_fill(c, (struct desk_rect){r.x + x, r.y, width, r.h}, t->accent);
    c->clip = old;
}

int desk_slider_from_parts(const struct desk_slider *s, int32_t whole, int32_t fraction,
                           uint32_t scale, int32_t *units) {
    if (!s || !units || !scale || scale > 1000000000u || (int64_t)fraction <= -(int64_t)scale ||
        (int64_t)fraction >= (int64_t)scale || (whole > 0 && fraction < 0) ||
        (whole < 0 && fraction > 0))
        return -1;
    int64_t value = (int64_t)whole * scale + fraction;
    if (value < s->minimum || value > s->maximum)
        return -1;
    *units = (int32_t)value;
    return 0;
}
int desk_slider_to_parts(const struct desk_slider *s, int32_t units, uint32_t scale, int32_t *whole,
                         int32_t *fraction) {
    if (!s || !whole || !fraction || whole == fraction || !scale || scale > 1000000000u ||
        units < s->minimum || units > s->maximum)
        return -1;
    *whole = (int32_t)((int64_t)units / scale);
    *fraction = (int32_t)((int64_t)units % scale);
    return 0;
}
