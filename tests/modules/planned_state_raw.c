/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** b <events> <name> <phase> <terms> <changes> <count> <before> <count>: a
** system, or an observer if events is not 0. Its terms read the first types
** of the plan. The slots of changes and of before go over as they are, with
** their counts. A list of no item lies at the address 0.
*/
void planned_state_lists(const test_api_t *api, planned_line_t *l)
{
    const uint32_t events = planned_read_number(l);
    bridge_system_statement_t s = { .struct_size = sizeof(s),
        .idle = BRIDGE_IDLE_RUN, .run = BRIDGE_RUN_SHARED };
    bridge_observer_statement_t o = { .struct_size = sizeof(o),
        .events = (enum bridge_event)events };
    uint32_t raw[2][PLANNED_MOST] = {};
    bridge_term_t terms[PLANNED_MOST] = {};
    const char *at;

    s.name_len = planned_read_word(l, &at);
    s.name = test_put(api, at, s.name_len);
    s.phase_len = planned_read_word(l, &at);
    s.phase = test_put(api, at, s.phase_len);
    s.term_count = planned_read_number(l) % (PLANNED_MOST + 1);
    for (uint32_t i = 0; i < PLANNED_MOST; i++)
        terms[i] = (bridge_term_t){ planned.types[i], BRIDGE_READ,
            BRIDGE_AND, 0 };
    (void)planned_read_list(l, raw[0], PLANNED_MOST);
    s.change_count = planned_read_number(l);
    (void)planned_read_list(l, raw[1], PLANNED_MOST);
    s.before_count = planned_read_number(l);
    s.terms = s.term_count ? test_put(api, terms, sizeof(terms)) : 0;
    s.changes = s.change_count ? test_put(api, raw[0], sizeof(raw[0])) : 0;
    s.before = s.before_count ? test_put(api, raw[1], sizeof(raw[1])) : 0;
    if (!events) {
        (void)api->add_system(api, test_put(api, &s, sizeof(s)));
        return;
    }
    o.name = s.name;
    o.name_len = s.name_len;
    o.terms = s.terms;
    o.term_count = s.term_count;
    o.changes = s.changes;
    o.change_count = s.change_count;
    o.before = s.before;
    o.before_count = s.before_count;
    (void)api->observe(api, test_put(api, &o, sizeof(o)));
}

/*
** q <events> <idle> <run> <count> <terms>: the system sa of the phase
** update, or the observer oa if events is not 0. Each term is 4 numbers, a
** slot, an access, an operator and a field, which go over as they are. A
** list with no term lies at the address 0.
*/
void planned_state_raw(const test_api_t *api, planned_line_t *l)
{
    const uint32_t events = planned_read_number(l);
    bridge_system_statement_t s = { .struct_size = sizeof(s), .name_len = 2,
        .phase_len = 6 };
    bridge_observer_statement_t o = { .struct_size = sizeof(o),
        .name_len = 2 };
    uint32_t raw[4 * PLANNED_MOST] = {};
    bridge_term_t terms[PLANNED_MOST] = {};
    uint32_t count;

    s.idle = (enum bridge_idle)planned_read_number(l);
    s.run = (enum bridge_run)planned_read_number(l);
    count = planned_read_number(l) % (PLANNED_MOST + 1);
    (void)planned_read_list(l, raw, 4 * PLANNED_MOST);
    for (uint32_t i = 0; i < count; i++)
        terms[i] = (bridge_term_t){ raw[4 * i], (enum bridge_access)raw[4 * i
            + 1], (enum bridge_oper)raw[4 * i + 2],
            (uint16_t)raw[4 * i + 3] };
    s.terms = count ? test_put(api, terms, sizeof(terms)) : 0;
    s.term_count = count;
    if (events) {
        o.terms = s.terms;
        o.term_count = count;
        o.events = (enum bridge_event)events;
        o.name = test_put(api, "oa", 2);
        planned.watchers[0] = api->observe(api, test_put(api, &o,
            sizeof(o)));
        return;
    }
    s.name = test_put(api, "sa", 2);
    s.phase = test_put(api, "update", 6);
    planned.systems[0] = api->add_system(api, test_put(api, &s, sizeof(s)));
}
