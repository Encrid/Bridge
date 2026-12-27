/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_versions.h"

const char *const VERSIONS_ID[VERSIONS_MODULES] = { "pb:one@0.1.0",
    "pb:two@0.1.0" };
static const char *const FILES[VERSIONS_MODULES] = { "planned",
    "planned-two" };
const char *const VERSIONS_NAMES[VERSIONS_TYPES] = { "pb:V0", "pb:V1",
    "pb:V2", "pb:V3" };

constexpr uint32_t LOSS = 32;

static void set_budget(host_t *h, void *ud)
{
    const versions_t *s = ud;

    h->cfg.table_keep = s->keeps;
    h->cfg.budget.references = 256;
    h->cfg.budget.sparse_sets = 2 * VERSIONS_TYPES;
    h->cfg.budget.direct_indexed = 2 * VERSIONS_TYPES;
}

static void state(const versions_t *s, uint32_t k, plan_t *p)
{
    const version_t *v = &s->next[k];
    const uint32_t unit = s->refers ? 8 : 4;
    char field[32] = "";
    char more[VERSIONS_WORDS * 4] = "";
    int len = 0;

    if (versions_has_field(s, k, false))
        (void)snprintf(field, sizeof(field), "V%u v; ", s->below[k]);
    for (uint32_t i = 0; i < v->more; i++)
        len += snprintf(more + len, sizeof(more) - (size_t)len, "%s m%u; ",
            s->refers ? "uint64_t" : "uint32_t", i);
    if (!v->words)
        plan_add(p, "t %u %u 0 1 %s ", (uint32_t)BRIDGE_TAG, v->storage,
            VERSIONS_NAMES[k]);
    else
        plan_add(p, "t 1 %u %u %u %s { %s a; %s%s}", v->storage,
            v->words * unit, unit, VERSIONS_NAMES[k], !s->refers ? "uint32_t"
            : k % 2 ? "bridge_ref_cascade_t" : "bridge_ref_clear_t", field,
            more);
}

/*
** The name of the field that goes from the rows of k: its own one, or one of a
** type below it. An empty name if none goes.
*/
static void name_loss(const versions_t *s, uint32_t k, char name[LOSS])
{
    int len = snprintf(name, LOSS, "%s", VERSIONS_NAMES[k]);
    uint32_t i = k;

    while (s->next[i].stated && versions_has_field(s, i, true)
        && versions_has_field(s, i, false)) {
        len += snprintf(name + len, LOSS - (size_t)len, ".v");
        i = s->below[i];
    }
    if (s->has[k] && s->next[i].stated && versions_has_field(s, i, true))
        (void)snprintf(name + len, LOSS - (size_t)len, ".v");
    else
        name[0] = 0;
}

static int load(versions_t *s, uint32_t module, bool reload)
{
    char names[VERSIONS_TYPES][LOSS];
    const char *losses[VERSIONS_TYPES];
    plan_module_t m = { .identity = VERSIONS_ID[module],
        .file = FILES[module], .guarded = true, .reload = reload,
        .losses = losses, .spawns = VERSIONS_IDS };
    plan_t p = {};

    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        if (s->next[k].finders >> module & 1)
            plan_add(&p, "f %s 0", VERSIONS_NAMES[k]);
        if (versions_get_owner(s, k) != module || !s->next[k].stated)
            continue;
        state(s, k, &p);
        name_loss(s, k, names[k]);
        if (names[k][0])
            losses[m.loss_count++] = names[k];
    }
    plan_add(&p, "s update - - -");
    return (plan_load(&s->w, &p, &m));
}

/* Each unit of a value refers to the next entity, or is a number. */
static void fill(const versions_t *s, uint32_t e, uint32_t *value)
{
    for (uint32_t i = 0; i < 2 * VERSIONS_WORDS; i += 2) {
        value[i] = value[i + 1] = 7 + e;
        if (s->refers)
            memcpy(value + i, &s->ids[(e + 1) % VERSIONS_IDS], 8);
    }
}

/* Each entity gets each type that a module declares, or that it found. */
static bool give(versions_t *s)
{
    uint32_t value[2 * VERSIONS_WORDS];
    bool ok = true;

    for (uint32_t i = 0; ok && i < VERSIONS_IDS * VERSIONS_TYPES; i++) {
        const uint32_t k = i % VERSIONS_TYPES;
        const version_t *v = &s->now[k];
        const uint32_t by = v->stated ? versions_get_owner(s, k)
            : v->finders >> 1;
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, VERSIONS_NAMES[k]), s->ids[i / VERSIONS_TYPES],
            v->words ? value : nullptr };

        if (!v->stated && !v->finders)
            continue;
        fill(s, i / VERSIONS_TYPES, value);
        ok = !bridge_write(s->w.h.w, VERSIONS_ID[by], &e, 1);
        s->seen[VERSIONS_GIVEN] += !v->stated && !s->has[k];
        s->has[k] |= i / VERSIONS_TYPES == VERSIONS_IDS - 1;
    }
    return (ok);
}

/*
** The rows of a type go with its last declarer, and those of an orphan go with
** the orphan. All others stay, with the first field of each value.
*/
static bool judge(versions_t *s, rules_try_t *t)
{
    uint32_t value[2 * VERSIONS_WORDS];
    uint32_t got[4 * VERSIONS_WORDS];

    for (uint32_t i = 0; i < VERSIONS_IDS * VERSIONS_TYPES; i++) {
        const uint32_t k = i % VERSIONS_TYPES;
        const uint32_t e = i / VERSIONS_TYPES;
        int is;

        if (!versions_is_known(s, k))
            continue;
        fill(s, e, value);
        memcpy(got, value, sizeof(value));
        is = bridge_read_value(s->w.h.w, s->ids[e], plan_find_type(
            s->w.h.w, VERSIONS_NAMES[k]), (bridge_buffer_t){ got,
                sizeof(got) });
        if (is != s->has[k] || memcmp(got, value, s->refers ? 8 : 4))
            return (kept_fail(t, "after a reload, entity %u has '%s' as %d "
                "with %u, and it had it as %d with %u", e, VERSIONS_NAMES[k],
                is, got[0], s->has[k], value[0]));
    }
    return (kept_carry(&s->w, &s->w, -1, t));
}

/* What the version does with the orphans that the world has before it. */
static void note(versions_t *s)
{
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        const version_t *was = &s->now[k];
        const version_t *v = &s->next[k];
        const bool held = !was->stated && v->stated && versions_is_known(s, k);
        const bool moves = was->storage != v->storage
            || was->words != v->words;

        s->seen[VERSIONS_TAKEN] += held && moves;
        s->seen[VERSIONS_AGAIN] += held && !moves;
        s->seen[VERSIONS_MOVED] += held && moves && s->has[k];
        s->seen[VERSIONS_EMPTIED] += held && s->has[k] && s->keeps > 1
            && was->storage == BRIDGE_TABLE && v->storage != BRIDGE_TABLE
            && v->storage != BRIDGE_TOGGLE;
    }
}

/* Whether a type with a field of k was an orphan too, and has it no more. */
static bool is_below(const versions_t *s, uint32_t k)
{
    bool below = false;

    for (uint32_t i = k + 1; i < VERSIONS_TYPES; i++)
        below |= s->below[i] == k && !s->now[i].stated && !s->now[i].bare
            && s->next[i].stated && s->next[i].bare;
    return (below);
}

/* The world has the version now, so the rows of some types went. */
static void follow(versions_t *s)
{
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        const bool ends = !versions_is_known(s, k);

        s->seen[VERSIONS_ENDED] += ends && s->has[k] && !s->now[k].stated
            && s->refers && is_below(s, k);
        s->has[k] &= !ends && (!s->now[k].stated || s->next[k].stated);
    }
    memcpy(s->now, s->next, sizeof(s->now));
}

/*
** A refused reload changes nothing in the image but 2 sections, since the new
** instance took ids: the section 2 has the first spare id of each range, and the
** section 9 tells that a module asks for ids at the next barrier.
*/
static bool stays(versions_t *s, rules_bytes_t was, rules_try_t *t)
{
    rules_bytes_t now = rules_take(s->w.h.w, -1);
    bool ok = true;

    for (uint32_t id = 0; id < RULES_SECTIONS; id++)
        ok = ok && (id == 1 || id == 8 || rules_same_section(was, now, id)
            || kept_fail(t, "a version that is refused changes the section "
                "%u of the image", id + 1));
    free(now.at);
    return (ok);
}

static bool step(versions_t *s, rules_rng_t *r, uint32_t *refused,
    rules_try_t *t)
{
    const uint32_t module = !rules_below(r, 4);
    uint32_t seen[VERSIONS_WAYS];
    rules_bytes_t was;
    bool fails;
    bool ok;

    versions_draw(s, module, r);
    was = rules_take(s->w.h.w, -1);
    memcpy(seen, s->seen, sizeof(seen));
    note(s);
    plan_forget();
    fails = load(s, module, true) != 0;
    ok = versions_judge(s, module, fails, t);
    if (fails) {
        memcpy(s->seen, seen, sizeof(seen));
        ++*refused;
        ok = ok && stays(s, was, t) && judge(s, t);
    } else {
        follow(s);
        ok = ok && judge(s, t) && ((give(s) && !bridge_run_phase(s->w.h.w,
            "update")) || kept_fail(t, "no phase after a reload: %s",
            plan_heard.error));
    }
    free(was.at);
    return (ok);
}

static bool leave(const versions_t *s, rules_try_t *t)
{
    bridge_budget_t used = {};
    const bool ok = !bridge_unload(s->w.h.w, VERSIONS_ID[1])
        && !bridge_unload(s->w.h.w, VERSIONS_ID[0])
        && !bridge_usage(s->w.h.w, &used, nullptr) && !used.types
        && !(used.tables | used.sparse_sets | used.direct_indexed
        | used.references);

    return (ok || kept_fail(t, "%u types, %u tables and %u references stay "
        "with no module: %s", used.types, used.tables, used.references,
        plan_heard.error));
}

/* In half of the worlds each type of the first module is below the next one. */
static void lay(versions_t *s, rules_rng_t *r)
{
    s->deep = rules_below(r, 2);
    s->below[0] = s->deep ? 2 : rules_below(r, 3);
    for (uint32_t k = 1; k < VERSIONS_TYPES; k++)
        s->below[k] = s->deep ? k - 1 : rules_below(r, k + 1);
}

static bool try_world(versions_t *s, rules_rng_t *r, uint32_t *refused,
    rules_try_t *t)
{
    bool ok;

    *s = (versions_t){ .w = { .wide = true, .set = set_budget, .ud = s },
        .refers = rules_below(r, 2), .apart = !rules_below(r, 3),
        .keeps = 1 + rules_below(r, 4) };
    lay(s, r);
    ok = !plan_open(&s->w);
    for (uint32_t i = 0; ok && i < VERSIONS_MODULES; i++) {
        versions_draw(s, i, r);
        ok = !load(s, i, false);
        memcpy(s->now, s->next, sizeof(s->now));
    }
    ok = (ok && !bridge_spawn(s->w.h.w, VERSIONS_ID[0], s->ids, VERSIONS_IDS)
        && give(s)) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < VERSIONS_STEPS; i++)
        ok = step(s, r, refused, t);
    ok = ok && leave(s, t);
    plan_close(&s->w);
    return (ok);
}

bool rules_versions(rules_try_t *t)
{
    static const char *const NEEDS[VERSIONS_WAYS] = {
        "a version that changes a type that no module had",
        "a version that takes a type that no module had",
        "a version that gives a type that no module declares",
        "a version that changes a type that no module had, with its rows",
        "a type that no module had, whose empty table stays",
        "a type with references that ends below one that no module had" };
    static uint32_t seen[VERSIONS_WAYS];
    static uint32_t refused;
    static versions_t s;
    rules_rng_t r = { t->seed ^ 0x5be0cd19137e2179ull };
    bool ok = true;

    plan_room.leaves = true;
    for (uint32_t w = 0; ok && w < VERSIONS_WORLDS; w++) {
        ok = try_world(&s, &r, &refused, t);
        for (uint32_t i = 0; i < VERSIONS_WAYS; i++)
            seen[i] += s.seen[i];
    }
    for (uint32_t i = 0; i < VERSIONS_WAYS; i++)
        rules_need(NEEDS[i], seen[i]);
    rules_need("a version that is refused", refused);
    return (ok);
}
