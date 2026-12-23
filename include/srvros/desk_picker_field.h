#ifndef SRVROS_DESK_PICKER_FIELD_H
#define SRVROS_DESK_PICKER_FIELD_H
#include <srvros/desk_palette.h>

/* A field is a button with a committed value. Keep item IDs unique and nonzero.
 * The owner supplies display text, item storage and title for the field's lifetime.
 * Refresh display after CHANGED. Use stable addresses while the popup is open.
 * Item popups copy up to DESK_PALETTE_ITEMS options on open. */
enum desk_picker_kind { DESK_PICKER_ITEM, DESK_PICKER_DATE, DESK_PICKER_TIME };
struct desk_time_of_day { unsigned hour, minute; };
int desk_time_of_day_valid(struct desk_time_of_day value);
struct desk_picker_field {
    struct desk_button button;
    enum desk_picker_kind kind;
    const char *display;
    const struct desk_palette_item *items;
    unsigned count;
    union {
        uint64_t item;
        struct desk_date date;
        struct desk_time_of_day time;
    } value;
};
#define DESK_PICKER_OPEN (1u << 13)
unsigned desk_picker_field_event(struct desk_picker_field *,struct desk_widget_event);
void desk_picker_field_draw(struct desk_canvas *,const struct desk_picker_field *,const struct desk_theme *);

/* Share a single zero-initialized popup between fields. Do not copy after open.
 * On DESK_PICKER_OPEN suspend the parent and route only to popup.ui. Pass each
 * routed action through desk_picker_popup_update, setting cancel on Escape.
 * When field becomes NULL restore the parent. Only a confirmed selection emits
 * ACTIVATED. Cancellation discards the draft. All coordinates are logical.
 * Open and layout return 0 on success. Minimum bounds are 316 by 336 pixels. */
struct desk_picker_popup {
    struct desk_picker_field *field;
    const char *title;
    struct desk_rect frame;
    struct desk_ui ui;
    struct desk_button accept,cancel;
    union {
        struct desk_palette choices;
        struct desk_calendar calendar;
        struct desk_stepper clock[2];
    } draft;
};
int desk_picker_popup_open(struct desk_picker_popup *,struct desk_picker_field *,
                           const char *title,struct desk_rect bounds);
int desk_picker_popup_layout(struct desk_picker_popup *,struct desk_rect bounds);
unsigned desk_picker_popup_update(struct desk_picker_popup *,struct desk_action,int cancel);
void desk_picker_popup_draw(struct desk_canvas *,const struct desk_picker_popup *,const struct desk_theme *);
#endif
