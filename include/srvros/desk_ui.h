#ifndef SRVROS_DESK_UI_H
#define SRVROS_DESK_UI_H
#include <srvros/desk_edit.h>
#include <srvros/desk_list.h>
#include <srvros/desk_table.h>
#include <srvros/desk_calendar.h>
#include <srvros/desk_tabs.h>
#include <srvros/desk_image.h>
#include <srvros/desk_document.h>
#include <srvros/desk_properties.h>
#include <srvros/desk_slider.h>
#include <srvros/desk_paint.h>
#include <srvros/desk_viewport.h>
#include <srvros/desk_form.h>
#include <srvros/desk_flyout.h>
#include <srvros/desk_collection_view.h>
#include <srvros/desk_carousel.h>
#define DESK_UI_MAX_CONTROLS 40
enum desk_control_kind {
    DESK_CONTROL_BUTTON, DESK_CONTROL_EDIT, DESK_CONTROL_LIST, DESK_CONTROL_CHECK,
    DESK_CONTROL_TABLE, DESK_CONTROL_CALENDAR, DESK_CONTROL_TABS, DESK_CONTROL_IMAGE,
    DESK_CONTROL_DOCUMENT, DESK_CONTROL_PROPERTIES, DESK_CONTROL_SLIDER, DESK_CONTROL_PAINT,
    DESK_CONTROL_SWITCH, DESK_CONTROL_STEPPER, DESK_CONTROL_IMAGE_BUTTON, DESK_CONTROL_PICKER_FIELD,
    DESK_CONTROL_COLLECTION, DESK_CONTROL_CAROUSEL
};
struct desk_control {
    unsigned id;
    enum desk_control_kind kind;
    void *state;
    const char *label; /* Borrowed accessible name and, for labeled controls, caption. */
};
struct desk_action { unsigned id, flags; };
struct desk_ui {
    struct desk_control controls[DESK_UI_MAX_CONTROLS];
    unsigned count;
    int focus, capture, active;
    struct desk_viewport *viewport; /* Optional, borrowed. NULL keeps flat routing. */
    struct desk_flyout *flyout;
    int pending; /* Gesture candidate before a drag direction is resolved. */
};
void desk_ui_init(struct desk_ui *ui);
/* Set before layout. Controls use canvas coordinates from desk_viewport_place.
 * The router clips drawing, presses and wheel input to the same view. */
void desk_ui_set_viewport(struct desk_ui *ui,struct desk_viewport *viewport);
/* Borrow an initialized flyout. Open only when no control owns capture.
 * The active menu draws above the viewport and owns input until dismissal.
 * Leaf commands return their ID and ACTIVATED. Keep IDs unique in this UI. */
void desk_ui_set_flyout(struct desk_ui *ui,struct desk_flyout *flyout);
int desk_ui_flyout_active(const struct desk_ui *ui);
int desk_ui_captured(const struct desk_ui *ui);
int desk_ui_add(struct desk_ui *ui,unsigned id,enum desk_control_kind kind,void *state,const char *label);
unsigned desk_ui_focus(struct desk_ui *ui,unsigned id);
unsigned desk_ui_window_focus(struct desk_ui *ui,int active);
/* Call after layout/enabled-state updates. Cancels capture and repairs focus. */
unsigned desk_ui_layout_changed(struct desk_ui *ui);
struct desk_action desk_ui_pointer(struct desk_ui *ui,struct desk_widget_event event,uint64_t time_us);
struct desk_action desk_ui_key(struct desk_ui *ui,const struct srv_key_event *key);
struct desk_action desk_ui_scroll(struct desk_ui *ui,int32_t x,int32_t y,int32_t delta_x,int32_t delta_y);
void desk_ui_draw(struct desk_canvas *canvas,const struct desk_ui *ui,const struct desk_theme *theme);
#endif
