/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** a <run> <changes>: the actor ca, cb, ... in order, a system of the phase
** update with no term, of a kind of enum bridge_run. It runs after the one
** before it.
*/
void planned_add_actor(const test_api_t *api, planned_line_t *l)
{
    const char name[2] = { 'c', (char)('a' + planned.actor_count
        % PLANNED_WATCHES) };
    bridge_system_statement_t st = { .struct_size = sizeof(st) };
    uint32_t raw[PLANNED_MOST];
    static uint32_t last;

    st.run = (enum bridge_run)planned_read_number(l);
    st.change_count = planned_read_list(l, raw, PLANNED_MOST);
    for (uint32_t i = 0; i < st.change_count; i++)
        raw[i] = planned.types[raw[i] % PLANNED_MOST];
    st.changes = TEST_PUT_SLOTS(api, raw, st.change_count);
    st.name = test_put(api, name, 2);
    st.name_len = 2;
    st.phase = test_put(api, "update", 6);
    st.phase_len = 6;
    st.terms = st.phase;
    st.idle = BRIDGE_IDLE_RUN;
    st.before = TEST_PUT_SLOTS(api, &last, planned.actor_count != 0);
    st.before_count = planned.actor_count != 0;
    last = api->add_system(api, test_put(api, &st, sizeof(st)));
    planned.actors[planned.actor_count % PLANNED_WATCHES] = last;
    planned.actor_count++;
}

/* c <actor> <run> <calls>: each call has PLAYED_WORDS numbers. */
void planned_add_calls([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    const uint32_t actor = planned_read_number(l);
    const uint32_t run = planned_read_number(l);
    uint32_t raw[128];
    const uint32_t n = planned_read_list(l, raw, 128) / PLAYED_WORDS;
    planned_call_t *c;

    for (uint32_t i = 0; i < n && planned.call_count < PLANNED_CALLS; i++) {
        c = &planned.calls[planned.call_count];
        *c = (planned_call_t){ actor, run, {} };
        memcpy(c->w, raw + PLAYED_WORDS * i, sizeof(c->w));
        planned.call_count++;
    }
}

/* i <ids>: entities of before, each with a generation and an index. */
void planned_add_ids([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    uint32_t raw[2 * PLAYED_MADE];
    const uint32_t n = planned_read_list(l, raw, 2 * PLAYED_MADE) / 2;

    for (uint32_t i = 0; i < n && planned.made_count < PLAYED_MADE; i++)
        planned.made[planned.made_count++] = (uint64_t)raw[2 * i] << 32
            | raw[2 * i + 1];
}

/*
** Makes the calls of a run of an actor, and answers by its plan. The query of
** a system with no term has no span.
*/
int planned_act(const test_api_t *api, uint32_t actor)
{
    planned.runs[actor]++;
    if (!planned_see_room(api))
        planned_say(api, "strange memory", actor, 6);
    if (actor < PLANNED_WATCHES && test_get_query(api,
        planned.actors[actor])->spans)
        planned_say(api, "strange memory", actor, 4);
    if (!actor && planned.runs[0] == 1)
        planned_repeat_raw(api);
    for (uint32_t i = 0; i < planned.call_count; i++)
        if (planned.calls[i].actor == actor
            && planned.calls[i].run == planned.runs[actor])
            planned_play(api, planned.calls[i].w);
    return (planned_answer(api, 1, actor));
}

TEST(ca)
{
    return (planned_act(api, 0));
}

TEST(cb)
{
    return (planned_act(api, 1));
}
