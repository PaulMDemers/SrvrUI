#ifndef SRVROS_DESK_SEMANTICS_H
#define SRVROS_DESK_SEMANTICS_H
#include <srvros/desk_ui.h>
/* Snapshot strings are borrowed from the control and remain valid only while
 * the caller keeps their backing storage alive and unchanged. No platform
 * accessibility bridge or action execution is implied by this query. */
enum desk_semantic_role { DESK_SEM_BUTTON, DESK_SEM_CHECK, DESK_SEM_RADIO, DESK_SEM_SWITCH, DESK_SEM_STEPPER, DESK_SEM_SLIDER, DESK_SEM_EDIT, DESK_SEM_LIST, DESK_SEM_PICKER, DESK_SEM_DATE_PICKER, DESK_SEM_TIME_PICKER, DESK_SEM_CALENDAR, DESK_SEM_INDICATOR };
#define DESK_SEM_ACTIVATE 1u
#define DESK_SEM_CHANGE 2u
#define DESK_SEM_SELECT 4u
struct desk_semantics {
    enum desk_semantic_role role;
    const char *name, *text;
    int enabled, focused;
    unsigned actions;
    int32_t value, minimum, maximum;
    struct desk_date date; /* Calendar selection; zero for other roles. */
};
/* Returns 0 for null or unsupported controls, leaving output unchanged. */
int desk_semantics_query(const struct desk_control *,struct desk_semantics *);
/* Indeterminate indicator has no value or actions. */
int desk_semantics_indicator(const char *name,struct desk_semantics *);
#endif
