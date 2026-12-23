#ifndef SRVRUI_EXAMPLE_WORKSPACE_H
#define SRVRUI_EXAMPLE_WORKSPACE_H
#include <srvros/desk_pages.h>
#include <srvros/desk_picker_field.h>
#include <srvros/desk_prompt.h>
#include <srvros/desk_toolbar.h>

enum workspace_route { LIBRARY_PAGE=1, DETAIL_PAGE, DRAWER_PANEL, FIND_PANEL,
                       RENAME_PANEL, SCHEDULE_PANEL, RESET_PANEL, DISCARD_PANEL };
enum workspace_tab { OVERVIEW_TAB=1, SETTINGS_TAB };
struct workspace_record {
    char name[DESK_PROMPT_BYTES];
    const char *description;
    uint64_t schedule;
    int notifications;
};
struct workspace {
    struct desk_pages pages;
    struct desk_rect bounds, body;
    struct desk_ui detail;
    struct desk_ui drawer;
    struct desk_button destinations[4];
    struct desk_list list;
    struct workspace_record records[24];
    struct desk_list_item rows[24];
    struct desk_button open;
    struct desk_tabs tabs;
    struct desk_toolbar toolbar;
    struct desk_flyout flyout;
    struct desk_picker_field schedule;
    struct desk_switch notifications;
    struct desk_button edit,apply,revert;
    struct desk_picker_popup picker;
    struct desk_palette palette;
    struct desk_prompt prompt;
    struct desk_dialog dialog;
    const char *message;
};
int workspace_init(struct workspace *,struct desk_ui *,const struct desk_list_item *,unsigned count);
int workspace_layout(struct workspace *,const struct desk_theme *,int width,int height);
void workspace_draw(const struct workspace *,struct desk_canvas *,const struct desk_theme *);
/* Input has already reached the active router. Handle only its reported action
 * and application shortcuts not consumed by an open flyout. */
int workspace_action(struct workspace *,const struct desk_theme *,struct desk_action,
                     unsigned shortcut,int keyboard);
#endif
