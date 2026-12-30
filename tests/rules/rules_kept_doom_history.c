/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept_doom.h"

/*
** 1 world goes on, and a second one takes its image at some of the steps. Both
** make the same calls, and give the same image after each step. The tables are
** 1 for the holders and 1 for the filler. So a holder that must go has no room
** for its husk while the filler lives, and it stays.
**
** A name can be of an id that no entity has yet. A cascade takes its holder
** then as for a dead one, unless the module holds the id for a spawn to come.
** A spawn can give that id while the holder waits, and a destroy can end it.
** The holder follows that end too, as each other holder.
** The component that a husk keeps has such names too, and nothing follows them.
*/
constexpr uint32_t PAST_STEPS = 24;
constexpr uint32_t PAST_IDS = 32;
constexpr uint32_t PAST_AHEAD = 10;
constexpr uint32_t PAST_SPAWNS = 4;
constexpr uint32_t PAST_HOLDERS = 3;

typedef struct {
    plan_world_t w[2];
    rules_rng_t *r;
    uint32_t types[3];
    uint64_t ids[PAST_IDS];
    uint32_t count;
    uint64_t filler;
    uint64_t values[4];
    /* The name of a holder that was of no entity as the holder took it. */
    uint64_t early[PAST_IDS];
    bool lived[PAST_IDS];
} past_t;

enum past_type { PAST_K, PAST_R, PAST_L };

static const uint32_t SEVEN = 7;

static void lay_two(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.tables = 2;
}

static bool open_past(past_t *s)
{
    const plan_module_t m = { .identity = doom_module, .file = "planned",
        .spawns = PAST_SPAWNS, .failures = BRIDGE_NO_LIMIT };
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        plan_t p = {};

        s->w[i] = (plan_world_t){ .wide = true, .set = lay_two };
        plan_add(&p, "t 9 %u 16 8 pa:K { bridge_ref_clear_t a; "
            "bridge_ref_cascade_t b; }", BRIDGE_TABLE);
        plan_add(&p, "t 1 %u 16 8 pa:R { bridge_ref_clear_t a; "
            "bridge_ref_cascade_t b; }", BRIDGE_TABLE);
        plan_add(&p, "t 1 %u 4 4 pa:L { uint32_t v; }", BRIDGE_TABLE);
        ok = !plan_open(&s->w[i]) && !plan_load(&s->w[i], &p, &m);
    }
    for (uint32_t k = 0; ok && k < 3; k++)
        s->types[k] = plan_find_type(s->w[0].h.w, (const char *[]){ "pa:K",
            "pa:R", "pa:L" }[k]);
    return (ok);
}

static bool is_there(const past_t *s, uint64_t id)
{
    return (bridge_read_value(s->w[0].h.w, id, s->types[PAST_K],
        (bridge_buffer_t){}) != BRIDGE_READ_DEAD);
}

static uint64_t name_one(past_t *s)
{
    return (rules_below(s->r, 5) ? 1ull << 32 | (1 + rules_below(s->r,
        s->count + PAST_AHEAD)) : 0);
}

/* Both worlds get an id more, and it is the same. */
static bool spawn_one(past_t *s, rules_try_t *t)
{
    uint64_t got[2];

    if (s->count == PAST_IDS)
        return (true);
    for (uint32_t i = 0; i < 2; i++)
        if (bridge_spawn(s->w[i].h.w, doom_module, &got[i], 1))
            return (kept_fail(t, "no id: %s", plan_heard.error));
    s->ids[s->count++] = got[0];
    return (got[0] == got[1] || kept_fail(t, "a world that took an image "
        "gives the id %llx, and not %llx", (unsigned long long)got[1],
        (unsigned long long)got[0]));
}

/* The filler goes, or a new entity is one. */
static uint32_t turn_table(past_t *s, bridge_edit_t *e)
{
    if (s->filler) {
        e[0] = (bridge_edit_t){ .kind = BRIDGE_EDIT_DESTROY, .id = s->filler };
        s->filler = 0;
        return (1);
    }
    if (!is_there(s, s->ids[s->count - 1]))
        return (0);
    s->filler = s->ids[s->count - 1];
    e[0] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[PAST_L], s->filler,
        &SEVEN };
    return (1);
}

/*
** 1 of the first ids is a holder, or takes other names. The component that stays
** names less often, so most holders wait for 1 name.
*/
static uint32_t hold(past_t *s, bridge_edit_t *e)
{
    const uint32_t i = rules_below(s->r, PAST_HOLDERS);

    for (uint32_t k = 0; k < 4; k++)
        s->values[k] = k < 2 || !rules_below(s->r, 4) ? name_one(s) : 0;
    s->early[i] = s->values[1] && !is_there(s, s->values[1])
        && (uint32_t)s->values[1] > s->count + PAST_SPAWNS ? s->values[1] : 0;
    s->lived[i] = false;
    e[0] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[PAST_K], s->ids[i],
        s->values + 2 };
    e[1] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[PAST_R], s->ids[i],
        s->values };
    return (2);
}

/* An id that a spawn gave: the early name of a holder, or a random one. */
static uint64_t draw_end(const past_t *s)
{
    const uint64_t early = s->early[rules_below(s->r, PAST_HOLDERS)];

    for (uint32_t i = PAST_HOLDERS; i < s->count; i++)
        if (s->ids[i] == early)
            return (early);
    return (s->ids[PAST_HOLDERS + rules_below(s->r, s->count
        - PAST_HOLDERS)]);
}

static uint32_t draw_edits(past_t *s, bridge_edit_t *e)
{
    const uint32_t k = rules_below(s->r, 16);
    uint64_t id;

    if (k < 3)
        return (hold(s, e));
    if (k == 3)
        return (turn_table(s, e));
    if (k > 8)
        return (0);
    id = draw_end(s);
    e[0] = (bridge_edit_t){ .kind = BRIDGE_EDIT_DESTROY, .id = id };
    return (id != s->filler);
}

/* The holders that wait while an id comes to life that they name, and ends. */
static void count_early(past_t *s, uint32_t *early)
{
    for (uint32_t i = 0; i < PAST_HOLDERS; i++) {
        const bool there = is_there(s, s->early[i]);

        if (!s->early[i] || bridge_read_value(s->w[0].h.w, s->ids[i],
            s->types[PAST_R], (bridge_buffer_t){}) != 1)
            continue;
        *early += s->lived[i] && !there;
        s->early[i] = s->lived[i] && !there ? 0 : s->early[i];
        s->lived[i] = there;
    }
}

static bool compare(const past_t *s, uint32_t step, rules_try_t *t)
{
    const rules_bytes_t b[2] = { rules_take(s->w[0].h.w, -1),
        rules_take(s->w[1].h.w, -1) };
    const bool ok = rules_same(b[0], b[1], t, "a world that took an image "
        "while its holders wait");

    free(b[0].at);
    free(b[1].at);
    return (ok || kept_fail(t, "that was step %u", step));
}

static bool step_one(past_t *s, uint32_t step, uint32_t *early, rules_try_t *t)
{
    bridge_edit_t e[2];
    uint32_t n;

    if (!rules_below(s->r, 3) && !kept_carry(&s->w[0], &s->w[1], -1, t))
        return (false);
    n = draw_edits(s, e);
    for (uint32_t i = 0; n && i < 2; i++)
        if (bridge_write(s->w[i].h.w, doom_module, e, n) == 1)
            return (kept_fail(t, "no write: %s", plan_heard.error));
    if (!n && !spawn_one(s, t))
        return (false);
    count_early(s, early);
    return (compare(s, step, t));
}

/*
** The filler goes at the end, and each id that the module holds becomes an
** entity. So no holder with a dead name stays.
*/
static bool end_past(past_t *s, rules_try_t *t)
{
    bridge_edit_t e;
    uint64_t v[2] = {};
    uint64_t held[PAST_SPAWNS];

    for (uint32_t i = 0; s->filler && i < 2; i++) {
        e = (bridge_edit_t){ .kind = BRIDGE_EDIT_DESTROY, .id = s->filler };
        if (bridge_write(s->w[i].h.w, doom_module, &e, 1))
            return (kept_fail(t, "no table: %s", plan_heard.error));
    }
    for (uint32_t i = 0; i < 2; i++)
        if (bridge_spawn(s->w[i].h.w, doom_module, held, PAST_SPAWNS))
            return (kept_fail(t, "no ids: %s", plan_heard.error));
    for (uint32_t i = 0; i < PAST_HOLDERS; i++)
        if (bridge_read_value(s->w[0].h.w, s->ids[i], s->types[PAST_R],
            (bridge_buffer_t){ v, sizeof(v) }) == 1 && v[1]
            && !is_there(s, v[1]))
            return (kept_fail(t, "with a free table, holder %u stays and "
                "names %llx, which is dead", i, (unsigned long long)v[1]));
    return (compare(s, PAST_STEPS, t));
}

bool doom_past(rules_rng_t *r, uint32_t *early, rules_try_t *t)
{
    static past_t s;
    bool ok;

    s = (past_t){ .r = r };
    ok = open_past(&s) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i <= PAST_HOLDERS; i++)
        ok = spawn_one(&s, t);
    if (ok) {
        s.filler = s.ids[PAST_HOLDERS];
        for (uint32_t i = 0; i < 2; i++)
            (void)bridge_write(s.w[i].h.w, doom_module, &(bridge_edit_t){
                BRIDGE_EDIT_ATTACH, s.types[PAST_L], s.filler, &SEVEN }, 1);
    }
    for (uint32_t i = 0; ok && i < PAST_STEPS; i++)
        ok = step_one(&s, i, early, t);
    ok = ok && end_past(&s, t);
    plan_close(&s.w[0]);
    plan_close(&s.w[1]);
    return (ok);
}
