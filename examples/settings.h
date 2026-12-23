#ifndef SRVRUI_EXAMPLE_SETTINGS_H
#define SRVRUI_EXAMPLE_SETTINGS_H
#include <srvros/desk_ui.h>
#include <srvros/desk_layout.h>
#include <srvros/desk_pages.h>
#include <srvros/desk_picker_field.h>
#include <srvros/desk_content.h>

enum settings_id { PROFILE=1, CLEAR_NAME, MOTION, COPIES, SPACING, STARTUP,
                   SCHEDULE, FIRST_DATE, BACKUP_TIME, DEFAULTS, REVERT, APPLY };
enum { FIELD_COUNT=8 };
struct preferences {
    char name[96];
    int motion, copies, spacing, startup;
    uint64_t schedule;
    struct desk_date date;
    struct desk_time_of_day time;
};
struct settings {
    struct desk_viewport view;
    struct desk_panel panel;
    struct desk_rect labels[FIELD_COUNT], fields[FIELD_COUNT], actions[3], description, status;
    struct desk_pages pages;
    struct desk_picker_field pickers[3];
    struct desk_picker_popup popup;
    struct desk_rect bounds;
    char date_text[32], time_text[16];
    struct desk_image_button clear;
    uint32_t clear_icon[16*16];
    struct desk_edit name;
    struct desk_text_buffer text;
    char data[96], undo[96];
    struct desk_switch motion;
    struct desk_stepper copies;
    struct desk_slider spacing;
    struct desk_list startup;
    struct desk_button buttons[3];
    struct preferences saved;
    const char *message;
    int compact;
};
int settings_init(struct settings *,struct desk_ui *);
int settings_layout(struct settings *,struct desk_ui *,const struct desk_theme *,int w,int h);
struct desk_action settings_action(struct settings *,const struct desk_theme *,struct desk_action,int escape);
void settings_draw(const struct settings *,const struct desk_ui *,struct desk_canvas *,
                   const struct desk_theme *,uint32_t phase);
#endif
