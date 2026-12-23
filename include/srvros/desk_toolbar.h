#ifndef SRVROS_DESK_TOOLBAR_H
#define SRVROS_DESK_TOOLBAR_H
#include <srvros/desk_ui.h>
#include <srvros/desk_popup.h>
#define DESK_TOOLBAR_ITEMS DESK_POPUP_ITEMS
/* Items and labels are borrowed and must remain stable while registered. Item IDs are command IDs and router action IDs. Initialize once
 * on a freshly configured router; call desk_ui_layout_changed after layout. */
struct desk_toolbar {
    struct desk_button buttons[DESK_TOOLBAR_ITEMS], more;
    const struct desk_menu_item *items;
    unsigned count, visible, overflow_count;
    const struct desk_menu_item *overflow;
};
int desk_toolbar_init(struct desk_toolbar *toolbar,struct desk_ui *ui,
    const struct desk_menu_item *items,unsigned count,unsigned more_id);
/* Returns -1 without changes for invalid geometry or insufficient More space. */
int desk_toolbar_layout(struct desk_toolbar *toolbar,struct desk_rect frame,
    const struct desk_font *font,int gap);
#endif
