/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept_doom.h"
#include "rules_spoiled.h"

constexpr uint32_t DOOM_SECTION = 6;

static const enum bridge_storage KEPTS[3] = { BRIDGE_TABLE,
    BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED };

static void lay_table(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.tables = 5;
    h->cfg.budget.sparse_sets = BRIDGE_NONE;
}

/* The actor of a plan that makes its calls in shutdown. */
constexpr uint32_t DOOM_ENDS = 7;

/* What a load states: its first plan, a type 0 or a type 2 with a field more. */
enum doom_plan {
    DOOM_FIRST,
    DOOM_GROWS,
    DOOM_FREES
};

/*
** An entity that lives and names a dead one in a field of cascade, of a type
** that the end of the instance does not write.
*/
static bool is_late(const doom_t *s, uint32_t e)
{
    bool late = false;

    for (uint32_t k = 0; k < DOOM_TYPES; k += 2)
        late = late || (s->has[e][k] && s->names[e][k][1]
            && s->state[s->names[e][k][1] - 1] == DOOM_DEAD);
    return (late && s->state[e] == DOOM_ALIVE);
}

/*
** The end of an instance gives a value of zero of type 1 to each entity. The 2
** instances share their memory, so both plans state it.
*/
static void add_calls(plan_t *p)
{
    for (uint32_t e = 0; e < DOOM_ENTITIES; e++) {
        plan_add(p, "i 1,%u", e + 1);
        plan_add(p, "c %u 1 %u,%u,1,0", DOOM_ENDS, (uint32_t)PLAYED_ATTACH,
            e + 1);
    }
}

/*
** The module, or its reload. DOOM_FREES states the first type of a filler no
** more, so the reload frees the table of that type.
*/
static int load(plan_world_t *w, const uint32_t *kept, enum doom_plan plan)
{
    static const char DESC[] = "{ bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }";
    static const char MORE[] = "{ bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; uint64_t c; }";
    const plan_module_t m = { .identity = doom_module, .file = "planned",
        .spawns = DOOM_ENTITIES + DOOM_FILLERS, .failures = 99,
        .reload = plan != DOOM_FIRST,
        .guarded = w->set != nullptr };
    plan_t p = {};

    plan_add(&p, "t 1 %u %u 8 pa:T0 %s", kept[0], plan == DOOM_GROWS ? 24
        : 16, plan == DOOM_GROWS ? MORE : DESC);
    plan_add(&p, "t 9 %u 16 8 pa:T1 %s", kept[1], DESC);
    plan_add(&p, "t 1 %u %u 8 pa:T2 %s", kept[2], plan == DOOM_FREES ? 24
        : 16, plan == DOOM_FREES ? MORE : DESC);
    for (uint32_t i = plan == DOOM_FREES; i < DOOM_FILLERS - 1; i++)
        plan_add(&p, "t 1 %u 4 4 pa:Fill%u { uint32_t v; }", BRIDGE_TABLE, i);
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    if (w->set)
        add_calls(&p);
    return (plan_load(w, &p, &m));
}

static bool open_one(plan_world_t *w, const uint32_t *kept, rules_try_t *t)
{
    w->wide = true;
    return ((!plan_open(w) && !load(w, kept, DOOM_FIRST))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

/*
** In a world that lacks room, 3 entities of other types take 3 of 5 tables. One
** more has type 0 alone and names nothing, so its table stays.
*/
static bool take_tables(doom_t *s)
{
    static const char *const TYPES[DOOM_FILLERS] = { "pa:Fill0", "pa:Fill1",
        "pa:Fill2", "pa:T0" };
    static const uint64_t value[2] = {};
    bridge_world_t *w = s->w.h.w;
    bridge_edit_t e[DOOM_FILLERS];

    if (!s->lacks)
        return (true);
    if (bridge_spawn(w, doom_module, s->fillers, DOOM_FILLERS))
        return (false);
    for (uint32_t i = 0; i < DOOM_FILLERS; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w,
            TYPES[i]), s->fillers[i], value };
    return (!bridge_write(w, doom_module, e, DOOM_FILLERS));
}

/*
** The old instance gives a value of zero of type 1 to each entity, so a dead
** name of that type goes. Then the reload frees a table. Each entity that still
** stays with a dead name becomes a husk before the reload ends. If type 0 grows
** in place of that, 2 more tables are free before it, and no entity stays.
*/
bool doom_reload(doom_t *s, bool grows, uint32_t *late, rules_try_t *t)
{
    static const uint32_t KEPT[DOOM_TYPES] = { BRIDGE_TABLE, BRIDGE_TABLE,
        BRIDGE_DIRECT_INDEXED };
    const bridge_edit_t gone[2] = { { .kind = BRIDGE_EDIT_DESTROY,
        .id = s->fillers[1] }, { .kind = BRIDGE_EDIT_DESTROY,
        .id = s->fillers[2] } };
    uint64_t now[2];
    bool dies;

    if ((grows && bridge_write(s->w.h.w, doom_module, gone, 2))
        || load(&s->w, KEPT, grows ? DOOM_GROWS : DOOM_FREES))
        return (kept_fail(t, "no reload: %s", plan_heard.error));
    s->types[0] = plan_find_type(s->w.h.w, "pa:T0");
    s->types[1] = plan_find_type(s->w.h.w, "pa:T1");
    for (uint32_t e = 0; e < DOOM_ENTITIES; e++) {
        if (s->state[e] != DOOM_ALIVE || !s->has[e][0] || !s->has[e][1])
            continue;
        dies = is_late(s, e);
        *late += dies;
        if (bridge_read_value(s->w.h.w, s->ids[e], s->types[0],
            (bridge_buffer_t){}) != !dies || bridge_read_value(s->w.h.w,
            s->ids[e], s->types[1], (bridge_buffer_t){ now, sizeof(now) })
            != 1 || now[1])
            return (kept_fail(t, "after a reload, entity %u is %s husk, or "
                "names %llx", e, dies ? "no" : "a",
                (unsigned long long)now[1]));
    }
    return (true);
}

/* Opens a world and its peer, with random storage layouts of the types. */
bool doom_open(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t kept[DOOM_TYPES] = {
        KEPTS[s->lacks ? 0 : rules_below(r, 3)],
        KEPTS[s->lacks ? 0 : rules_below(r, 3)],
        KEPTS[s->lacks ? 2 : rules_below(r, 3)] };

    s->w.set = s->lacks ? lay_table : nullptr;
    s->peer.set = s->w.set;
    if (!open_one(&s->peer, kept, t) || !open_one(&s->w, kept, t))
        return (false);
    if (bridge_spawn(s->w.h.w, doom_module, s->ids, DOOM_ENTITIES)
        || !take_tables(s) || s->ids[0] != (1ull << 32 | 1))
        return (kept_fail(t, "no entities: %s", plan_heard.error));
    s->types[0] = plan_find_type(s->w.h.w, "pa:T0");
    s->types[1] = plan_find_type(s->w.h.w, "pa:T1");
    s->types[2] = plan_find_type(s->w.h.w, "pa:T2");
    return (true);
}

/*
** Gives the entry of a holder of type 0 or 1 alone the id of the other type.
** The ids of both types are in the entries of the holders without type 2.
*/
static bool spoil(const doom_t *s, rules_bytes_t b)
{
    uint64_t len;
    /* The count of the entries, then 32 bytes for each, from 1. */
    uint32_t *refs = spoil_body(b, DOOM_SECTION, &len);
    uint32_t ids[2] = { UINT32_MAX, 0 };
    bool done = false;

    for (uint32_t i = 0; i < 2 * DOOM_ENTITIES; i++) {
        const uint32_t k = i % DOOM_ENTITIES;
        const bool swaps = i >= DOOM_ENTITIES && ids[0] < ids[1]
            && s->has[k][0] != s->has[k][1];

        for (uint32_t e = 1; !s->has[k][2] && e < refs[0]; e++) {
            uint32_t *p = refs + 4 + 8ull * (e - 1);

            if (p[3] == UINT32_MAX || p[2] != (uint32_t)s->ids[k])
                continue;
            ids[0] = p[3] < ids[0] ? p[3] : ids[0];
            ids[1] = p[3] > ids[1] ? p[3] : ids[1];
            p[3] = swaps ? ids[0] + ids[1] - p[3] : p[3];
            done |= swaps;
        }
    }
    return (done);
}

/*
** Each entity takes the values that it has. No name changes, so no entry does,
** and the delta states no run of entries and no page of their heads.
*/
bool doom_keep(const doom_t *s, rules_try_t *t)
{
    uint64_t values[DOOM_ENTITIES * DOOM_TYPES][2];
    bridge_edit_t edits[DOOM_ENTITIES * DOOM_TYPES];
    const int64_t since = bridge_read_tick(s->w.h.w);
    const uint32_t *refs;
    rules_bytes_t b;
    uint64_t len;
    uint32_t n = 0;
    bool ok;

    for (uint32_t i = 0; i < DOOM_ENTITIES * DOOM_TYPES; i++) {
        const uint64_t id = s->ids[i / DOOM_TYPES];
        const uint32_t type = s->types[i % DOOM_TYPES];

        if (bridge_read_value(s->w.h.w, id, type, (bridge_buffer_t){
            values[n], sizeof(values[n]) }) != 1)
            continue;
        edits[n] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type, id, values[n] };
        n++;
    }
    if (bridge_write(s->w.h.w, doom_module, edits, n))
        return (kept_fail(t, "no value again: %s", plan_heard.error));
    b = rules_take(s->w.h.w, since);
    refs = b.len > 0 ? spoil_body(b, DOOM_SECTION, &len) : nullptr;
    ok = refs && (refs[0] < 2 || (refs[3] == 1 && !refs[4] && !refs[5]));
    ok = ok || kept_fail(t, "the names are the same, and the delta has %u "
        "runs of entries", refs ? refs[4] : 0);
    free(b.at);
    return (ok);
}

/*
** A peer refuses an image in which the first entity is held and no module has
** it, or is a husk with a component that no destroy keeps.
*/
static bool spoil_first(doom_t *s, rules_try_t *t)
{
    const bool goes = s->has[0][0] || s->has[0][2];
    rules_bytes_t b = rules_take(s->w.h.w, -1);
    uint64_t len;
    bool taken = true;

    if (b.len <= 0 || s->state[0] != DOOM_ALIVE || (!goes && s->has[0][1])) {
        free(b.at);
        return (b.len > 0 || kept_fail(t, "no image: %s", plan_heard.error));
    }
    if (goes)
        (void)spoil_mark_husk(&b, 1);
    else
        spoil_body(b, 2, &len)[2 + 3 + 1] = UINT32_MAX;
    taken = !bridge_apply_image(s->peer.h.w, b.at, (uint64_t)b.len);
    free(b.at);
    return ((!taken && strstr(plan_heard.error, goes ? "a husk carries no "
        "component that a destroy keeps" : "an id is held, and no module "
        "holds it")) || kept_fail(t, "an image with a wrong first entity: %s",
        taken ? "taken" : plan_heard.error));
}

/*
** A peer refuses an image with entries of a type that their holder does not
** have, and takes the good image after it.
*/
bool doom_spoil(doom_t *s, rules_try_t *t)
{
    rules_bytes_t b = rules_take(s->w.h.w, -1);
    const bool spoilt = b.len > 0 && spoil(s, b);
    const bool taken = spoilt && !bridge_apply_image(s->peer.h.w, b.at,
        (uint64_t)b.len);

    s->spoilt += spoilt;
    free(b.at);
    if (taken || (spoilt && !strstr(plan_heard.error,
        "the references do not form their lists")))
        return (kept_fail(t, "an image with an entry of another type: %s",
            taken ? "taken" : plan_heard.error));
    return (spoil_first(s, t) && kept_carry(&s->w, &s->peer, -1, t));
}
