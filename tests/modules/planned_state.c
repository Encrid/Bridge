/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** Puts the terms of a list of triples: type, access, operator, which holds the
** field of a target term too, times 16. Keeps if there is one, and how
** many bytes a removed value of them has. A list with no term has a place. A
** term comes so many times more as its access divided by 256.
*/
static uint32_t put_terms(const test_api_t *api, planned_line_t *l,
    uint32_t *count)
{
    uint32_t raw[3 * 8];
    bridge_term_t terms[8] = {};
    const uint32_t n = planned_read_list(l, raw, 3 * 8) / 3;
    uint32_t first = n ? 0 : test_put(api, terms, (uint32_t)sizeof(*terms));
    uint32_t at;

    planned.repeats = 0;
    planned.term_size = 0;
    planned.follows = false;
    for (uint32_t i = 0; i < n; i++) {
        terms[i] = (bridge_term_t){ planned.types[raw[3 * i] % PLANNED_MOST],
            (enum bridge_access)(raw[3 * i + 1] % 256),
            (enum bridge_oper)(raw[3 * i + 2] % 16), raw[3 * i + 2] / 16 };
        planned.follows |= terms[i].oper >= BRIDGE_TARGET_AND;
        if (terms[i].oper != BRIDGE_NOT)
            planned.term_size += planned.sizes[raw[3 * i] % PLANNED_MOST];
        for (uint32_t k = 0; k <= raw[3 * i + 1] / 256; k++) {
            at = test_put(api, &terms[i], (uint32_t)sizeof(*terms));
            first = i + k ? first : at;
        }
        planned.repeats += raw[3 * i + 1] / 256;
    }
    *count = planned.repeats + n;
    memcpy(planned.stated, terms, sizeof(terms));
    return (first);
}

/* Puts the slots that a list of places in from names. */
static uint32_t put_slots(const test_api_t *api, planned_line_t *l,
    const uint32_t *from, uint32_t *count)
{
    uint32_t raw[PLANNED_MOST];
    uint32_t n = planned_read_list(l, raw, PLANNED_MOST);

    for (uint32_t i = 0; i < n; i++)
        raw[i] = from[raw[i] % PLANNED_MOST];
    *count = n;
    return (n ? test_put(api, raw, n * (uint32_t)sizeof(*raw)) : 0);
}

/* Keeps what system k states, for what it says and sees when it runs. */
static void keep_statement(uint32_t k, uint32_t terms)
{
    planned.lists[k] = planned.follows;
    planned.drops[k] = planned.skips > 1 && planned.skips < 4
        ? planned.skips - 1 : 0;
    planned.asked_count[k] = terms - planned.repeats;
    memcpy(planned.asked[k], planned.stated, sizeof(planned.stated));
}

/* s <phase> <terms> <before> <changes>: the system sa, sb, ... in order. */
void planned_add_system(const test_api_t *api, planned_line_t *l)
{
    char name[2] = { 's', (char)('a' + planned.system_count % 26) };
    bridge_system_statement_t st = { .struct_size = sizeof(st) };
    const char *phase;

    st.phase_len = planned_read_word(l, &phase);
    st.terms = put_terms(api, l, &st.term_count);
    st.before = put_slots(api, l, planned.systems, &st.before_count);
    st.changes = put_slots(api, l, planned.types, &st.change_count);
    st.name = test_put(api, name, 2);
    st.name_len = 2;
    st.phase = test_put(api, phase, st.phase_len);
    st.idle = planned.skips == 1 ? BRIDGE_IDLE_SKIP : BRIDGE_IDLE_RUN;
    st.run = BRIDGE_RUN_SHARED;
    keep_statement(planned.system_count % PLANNED_MOST, st.term_count);
    planned.systems[planned.system_count % PLANNED_MOST] = api->add_system(
        api, test_put(api, &st, sizeof(st)));
    planned.system_count++;
}

/*
** k <phase> <run> <terms> <before> <changes>: the next system, with a kind of enum
** bridge_run. It destroys what it walks, after n 2.
*/
void planned_add_kind(const test_api_t *api, planned_line_t *l)
{
    const uint32_t k = planned.system_count++ % PLANNED_MOST;
    char name[2] = { 's', (char)('a' + k) };
    bridge_system_statement_t st = { .struct_size = sizeof(st),
        .name_len = 2, .idle = BRIDGE_IDLE_RUN };
    const char *phase;

    st.phase_len = planned_read_word(l, &phase);
    st.run = (enum bridge_run)planned_read_number(l);
    st.terms = put_terms(api, l, &st.term_count);
    st.before = put_slots(api, l, planned.systems, &st.before_count);
    st.changes = put_slots(api, l, planned.types, &st.change_count);
    st.name = test_put(api, name, 2);
    st.phase = test_put(api, phase, st.phase_len);
    keep_statement(k, st.term_count);
    planned.sliced[k] = st.run == BRIDGE_RUN_SPLIT;
    planned.alone[k] = st.run == BRIDGE_RUN_EXCLUSIVE;
    planned.systems[k] = api->add_system(api, test_put(api, &st, sizeof(st)));
}

/* x <phase> <type> <drops> <answer>: the next system, which runs alone. */
void planned_add_alone(const test_api_t *api, planned_line_t *l)
{
    uint32_t k = planned.system_count % PLANNED_MOST;
    char name[2] = { 's', (char)('a' + k) };
    bridge_term_t term = { 0, BRIDGE_READ, BRIDGE_AND, 0 };
    bridge_system_statement_t st = { .struct_size = sizeof(st),
        .name_len = 2, .term_count = 1, .idle = BRIDGE_IDLE_SKIP,
        .run = BRIDGE_RUN_EXCLUSIVE };
    const char *phase;

    st.phase_len = planned_read_word(l, &phase);
    term.slot = planned.types[planned_read_number(l) % PLANNED_MOST];
    planned.alone[k] = true;
    planned.drops[k] = planned_read_number(l);
    planned.answers[k] = planned_read_number(l);
    planned.asked_count[k] = 1;
    planned.asked[k][0] = term;
    st.terms = test_put(api, &term, sizeof(term));
    st.name = test_put(api, name, 2);
    st.phase = test_put(api, phase, st.phase_len);
    planned.systems[k] = api->add_system(api, test_put(api, &st, sizeof(st)));
    planned.system_count++;
}

/*
** v <phase> <type> <before> <add> <copies>: the next system, which runs alone
** and filters its type. If copies is not 0, it adds no type, but an entity.
*/
void planned_add_filter(const test_api_t *api, planned_line_t *l)
{
    const uint32_t k = planned.system_count++ % PLANNED_MOST;
    char name[2] = { 's', (char)('a' + k) };
    bridge_term_t term = { 0, BRIDGE_READ, BRIDGE_CHANGED, 0 };
    bridge_system_statement_t st = { .struct_size = sizeof(st),
        .name_len = 2, .term_count = 1, .idle = BRIDGE_IDLE_RUN,
        .run = BRIDGE_RUN_EXCLUSIVE };
    const char *phase;
    uint32_t add;

    st.phase_len = planned_read_word(l, &phase);
    term.slot = planned.types[planned_read_number(l) % PLANNED_MOST];
    st.before = put_slots(api, l, planned.systems, &st.before_count);
    add = planned_read_number(l) % PLANNED_MOST;
    planned.adds[k] = add + 1;
    planned.asked_count[k] = 1;
    planned.asked[k][0] = term;
    planned.copies[k] = planned_read_number(l) != 0;
    st.changes = test_put(api, &planned.types[add], sizeof(uint32_t));
    st.change_count = 1;
    st.terms = test_put(api, &term, sizeof(term));
    st.name = test_put(api, name, 2);
    st.phase = test_put(api, phase, st.phase_len);
    planned.systems[k] = api->add_system(api, test_put(api, &st, sizeof(st)));
}

/*
** o <events> <terms> <before> <changes> <attach>: the observer oa, ob, ...
** in order. It attaches the type of attach to each entity that enters it. An
** observer of messages has the type that it hears in the place of attach.
*/
void planned_observe(const test_api_t *api, planned_line_t *l)
{
    uint32_t k = planned.watcher_count % PLANNED_WATCHERS;
    char name[2] = { 'o', (char)('a' + k) };
    bridge_observer_statement_t st = { .struct_size = sizeof(st) };
    uint32_t attach[1];

    st.events = (enum bridge_event)planned_read_number(l);
    st.terms = put_terms(api, l, &st.term_count);
    planned.asked_count[PLANNED_MOST + k] = st.term_count - planned.repeats;
    memcpy(planned.asked[PLANNED_MOST + k], planned.stated,
        sizeof(planned.stated));
    st.before = put_slots(api, l, planned.watchers, &st.before_count);
    st.changes = put_slots(api, l, planned.types, &st.change_count);
    planned.attach[k] = planned_read_list(l, attach, 1) ? attach[0]
        % PLANNED_MOST : PLANNED_NONE;
    planned.valued[k] = planned.term_size != 0;
    planned.hears[k] = st.events == BRIDGE_ON_MESSAGE ? 1 : 0;
    st.name = test_put(api, name, 2);
    st.name_len = 2;
    planned.watchers[k] = api->observe(api, test_put(api, &st, sizeof(st)));
    planned.watcher_count++;
}
