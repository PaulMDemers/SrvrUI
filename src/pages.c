#include <srvros/desk_pages.h>
#include <string.h>

static struct desk_page_entry *current(struct desk_pages *p) {
    if (!p || !p->count) return 0;
    return p->modal_count ? &p->modals[p->modal_count - 1] : &p->pages[p->count - 1];
}

static const struct desk_page_entry *current_const(const struct desk_pages *p) {
    if (!p || !p->count) return 0;
    return p->modal_count ? &p->modals[p->modal_count - 1] : &p->pages[p->count - 1];
}

static void suspend(struct desk_page_entry *e) {
    struct desk_ui *u = e->ui;
    e->focus_id = (u->focus >= 0 && (unsigned)u->focus < u->count)
                      ? u->controls[u->focus].id : 0;
    desk_ui_window_focus(u, 0);
}

static void resume(struct desk_page_entry *e) {
    struct desk_ui *ui = e->ui;
    int32_t x = 0, y = 0;
    if (ui->viewport) {
        x = ui->viewport->horizontal.offset;
        y = ui->viewport->vertical.offset;
    }
    desk_ui_focus(ui, e->focus_id);
    if (e->focus_id) desk_ui_layout_changed(ui);
    /* Restoration must not silently scroll without reporting SCROLLED. */
    if (ui->viewport) {
        ui->viewport->horizontal.offset = x;
        ui->viewport->vertical.offset = y;
    }
    desk_ui_window_focus(ui, 1);
}

static int available(struct desk_pages *p, unsigned id, struct desk_ui *ui) {
    unsigned i;
    if (!p || !id || !ui) return 0;
    for (i = 0; i < p->count; i++)
        if (p->pages[i].id == id || p->pages[i].ui == ui) return 0;
    for (i = 0; i < p->modal_count; i++)
        if (p->modals[i].id == id || p->modals[i].ui == ui) return 0;
    return 1;
}

int desk_pages_init(struct desk_pages *p, unsigned id, struct desk_ui *ui) {
    if (!p || !id || !ui) return 0;
    memset(p, 0, sizeof *p);
    p->pages[0] = (struct desk_page_entry){.id = id, .ui = ui};
    p->count = 1;
    return 1;
}

int desk_pages_push(struct desk_pages *p, unsigned id, struct desk_ui *ui) {
    if (!p || !p->count || p->modal_count || p->count == DESK_PAGES_LIMIT ||
        !available(p, id, ui)) return 0;
    current(p)->tab = p->tab;
    current(p)->drawer = p->drawer;
    suspend(current(p));
    p->pages[p->count++] = (struct desk_page_entry){.id = id, .ui = ui,
                                                    .tab = p->tab, .drawer = p->drawer};
    desk_ui_window_focus(ui, 1);
    return 1;
}

int desk_pages_back(struct desk_pages *p) {
    if (!p || !p->count) return 0;
    if (p->modal_count) return desk_pages_close_modal(p);
    if (p->count == 1) return 0;
    suspend(current(p));
    --p->count;
    p->tab = current(p)->tab;
    p->drawer = current(p)->drawer;
    resume(current(p));
    return 1;
}

int desk_pages_open_modal(struct desk_pages *p, unsigned id, struct desk_ui *ui) {
    if (!p || !p->count || p->modal_count == DESK_MODALS_LIMIT ||
        !available(p, id, ui)) return 0;
    suspend(current(p));
    p->modals[p->modal_count++] = (struct desk_page_entry){.id = id, .ui = ui};
    desk_ui_window_focus(ui, 1);
    return 1;
}

int desk_pages_close_modal(struct desk_pages *p) {
    if (!p || !p->modal_count) return 0;
    suspend(current(p));
    --p->modal_count;
    resume(current(p));
    return 1;
}

int desk_pages_select_tab(struct desk_pages *p, uint64_t id) {
    if (!p || !p->count || !id || p->modal_count) return 0;
    p->tab = id;
    return 1;
}

int desk_pages_select_drawer(struct desk_pages *p, uint64_t id) {
    if (!p || !p->count || !id || p->modal_count) return 0;
    p->drawer = id;
    return 1;
}

unsigned desk_pages_active(const struct desk_pages *p) {
    const struct desk_page_entry *e = current_const(p);
    return e ? e->id : 0;
}

struct desk_ui *desk_pages_ui(const struct desk_pages *p) {
    const struct desk_page_entry *e = current_const(p);
    return e ? e->ui : 0;
}

struct desk_action desk_pages_pointer(struct desk_pages *p, struct desk_widget_event e, uint64_t t) {
    struct desk_ui *u = desk_pages_ui(p);
    return u ? desk_ui_pointer(u, e, t) : (struct desk_action){0, 0};
}

struct desk_action desk_pages_key(struct desk_pages *p, const struct srv_key_event *k) {
    struct desk_ui *u = desk_pages_ui(p);
    return u && k ? desk_ui_key(u, k) : (struct desk_action){0, 0};
}

struct desk_action desk_pages_scroll(struct desk_pages *p, int32_t x, int32_t y,
                                     int32_t dx, int32_t dy) {
    struct desk_ui *u = desk_pages_ui(p);
    return u ? desk_ui_scroll(u, x, y, dx, dy) : (struct desk_action){0, 0};
}
