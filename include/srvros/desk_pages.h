#ifndef SRVROS_DESK_PAGES_H
#define SRVROS_DESK_PAGES_H
#include <srvros/desk_ui.h>
#define DESK_PAGES_LIMIT 16
#define DESK_MODALS_LIMIT 8
struct desk_page_entry { unsigned id; struct desk_ui *ui; unsigned focus_id; uint64_t tab, drawer; };
struct desk_pages {
    struct desk_page_entry pages[DESK_PAGES_LIMIT], modals[DESK_MODALS_LIMIT];
    unsigned count, modal_count;
    uint64_t tab, drawer;
};
/* UI and all page state are borrowed and must outlive their stack entries.
 * IDs are nonzero. Selection values are application-defined stable IDs.
 * Operations return 1 on success and 0 on failure; failures do not mutate state.
 * Tab and drawer selections are restored with each page. */
int desk_pages_init(struct desk_pages *p,unsigned id,struct desk_ui *ui);
int desk_pages_push(struct desk_pages *p,unsigned id,struct desk_ui *ui);
int desk_pages_back(struct desk_pages *p);
int desk_pages_open_modal(struct desk_pages *p,unsigned id,struct desk_ui *ui);
int desk_pages_close_modal(struct desk_pages *p);
int desk_pages_select_tab(struct desk_pages *p,uint64_t id);
int desk_pages_select_drawer(struct desk_pages *p,uint64_t id);
unsigned desk_pages_active(const struct desk_pages *p);
struct desk_ui *desk_pages_ui(const struct desk_pages *p);
struct desk_action desk_pages_pointer(struct desk_pages *p,struct desk_widget_event e,uint64_t time_us);
struct desk_action desk_pages_key(struct desk_pages *p,const struct srv_key_event *key);
struct desk_action desk_pages_scroll(struct desk_pages *p,int32_t x,int32_t y,int32_t dx,int32_t dy);
#endif
