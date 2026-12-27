/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** 2 modules go through versions. Each version declares some of the types of its
** module, gives one a field more or another storage layout, and can leave out
** one that a field of another type needs. A later version declares that one
** again, as it was or in another way. A type can have a field of each type
** below it. One that has none, and that no other type has, can be a tag. After each reload, a new world takes the image: inputs_meet_peer.
** So nothing of an older version stays. At the end no type is left.
*/
constexpr uint32_t VERSIONS_TYPES = 4;
constexpr uint32_t VERSIONS_MODULES = 2;
constexpr uint32_t VERSIONS_STEPS = 6;
constexpr uint32_t VERSIONS_IDS = 3;
constexpr uint32_t VERSIONS_WORDS = 64;

static const char *const ID[VERSIONS_MODULES] = { "pb:one@0.1.0",
    "pb:two@0.1.0" };
static const char *const FILES[VERSIONS_MODULES] = { "planned",
    "planned-two" };
static const char *const NAMES[VERSIONS_TYPES] = { "pb:V0", "pb:V1",
    "pb:V2", "pb:V3" };

typedef struct {
    enum bridge_storage storage;
    uint32_t more;
    uint32_t words;
    bool stated;
} version_t;

/* The type below each one that it has a field of, or its own number. */
typedef struct {
    plan_world_t w;
    uint32_t below[VERSIONS_TYPES];
    version_t now[VERSIONS_TYPES];
    version_t next[VERSIONS_TYPES];
    uint64_t ids[VERSIONS_IDS];
    uint32_t taken;
    uint32_t again;
} versions_t;

static void set_budget(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.sparse_sets = 2 * VERSIONS_TYPES;
    h->cfg.budget.direct_indexed = 2 * VERSIONS_TYPES;
}

/* The first 2, 3 or 4 types are of the first module. */
static uint32_t get_owner(const versions_t *s, uint32_t k)
{
    return (k > s->below[0] + 1);
}

/* Whether no type has a field of k, and k has none. */
static bool is_lone(const versions_t *s, uint32_t k)
{
    bool lone = !k || s->below[k] == k;

    for (uint32_t i = k + 1; i < VERSIONS_TYPES; i++)
        lone &= s->below[i] != k;
    return (lone);
}

/* A type that a version leaves out keeps the layout that the world has. */
static void draw(versions_t *s, uint32_t module, rules_rng_t *r)
{
    static const enum bridge_storage KEPT[5] = { BRIDGE_TABLE,
        BRIDGE_TOGGLE, BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };

    memcpy(s->next, s->now, sizeof(s->next));
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        version_t *v = &s->next[k];

        if (get_owner(s, k) != module)
            continue;
        v->stated = !v->storage || rules_below(r, 3);
        if (v->stated) {
            v->more += !rules_below(r, 4);
            if (!s->now[k].stated || !rules_below(r, 3))
                v->storage = KEPT[rules_below(r, 5)];
            v->words = 1 + v->more + (k && s->below[k] < k
                ? s->next[s->below[k]].words : 0);
            v->words *= !is_lone(s, k) || rules_below(r, 3) != 0;
        }
    }
}

static int load(versions_t *s, uint32_t module, bool reload)
{
    const plan_module_t m = { .identity = ID[module], .file = FILES[module],
        .guarded = true, .reload = reload, .spawns = VERSIONS_IDS };
    plan_t p = {};
    char field[32];
    char more[VERSIONS_WORDS * 4];
    int len;

    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        const version_t *v = &s->next[k];

        if (get_owner(s, k) != module || !v->stated)
            continue;
        field[0] = more[0] = '\0';
        len = 0;
        if (k && s->below[k] < k)
            (void)snprintf(field, sizeof(field), "V%u v; ", s->below[k]);
        for (uint32_t i = 0; i < v->more; i++)
            len += snprintf(more + len, sizeof(more) - (size_t)len,
                "uint32_t m%u; ", i);
        if (!v->words)
            plan_add(&p, "t %u %u 0 1 %s ", (uint32_t)BRIDGE_TAG, v->storage,
                NAMES[k]);
        else
            plan_add(&p, "t 1 %u %u 4 %s { uint32_t a; %s%s}", v->storage,
                v->words * 4, NAMES[k], field, more);
    }
    plan_add(&p, "s update - - -");
    return (plan_load(&s->w, &p, &m));
}

/* Each entity gets each type that a module declares. */
static bool give(versions_t *s)
{
    static const uint32_t value[VERSIONS_WORDS] = { 7, 8, 9 };
    bool ok = true;

    for (uint32_t i = 0; ok && i < VERSIONS_IDS * VERSIONS_TYPES; i++) {
        const uint32_t k = i % VERSIONS_TYPES;
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, NAMES[k]), s->ids[i / VERSIONS_TYPES],
            s->now[k].words ? value : nullptr };

        ok = !s->now[k].stated || !bridge_write(s->w.h.w, ID[get_owner(s,
            k)], &e, 1);
    }
    return (ok);
}

/* Whether the world has each type that the version has a field of. */
static bool knows(const versions_t *s, uint32_t module)
{
    bool ok = true;

    for (uint32_t k = 1; k < VERSIONS_TYPES; k++)
        ok &= get_owner(s, k) != module || !s->next[k].stated
            || s->below[k] >= k || s->next[s->below[k]].stated
            || plan_find_type(s->w.h.w, NAMES[s->below[k]]) != UINT32_MAX;
    return (ok);
}

static void note(versions_t *s)
{
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        const version_t *was = &s->now[k];
        const version_t *v = &s->next[k];
        const bool held = !was->stated && v->stated && plan_find_type(
            s->w.h.w, NAMES[k]) != UINT32_MAX;

        s->taken += held && (was->storage != v->storage
            || was->words != v->words);
        s->again += held && was->storage == v->storage
            && was->words == v->words;
    }
}

static bool step(versions_t *s, rules_rng_t *r, uint32_t *refused,
    rules_try_t *t)
{
    const uint32_t module = !rules_below(r, 4);
    versions_t was;

    do
        draw(s, module, r);
    while (!knows(s, module));
    was = *s;
    note(s);
    if (load(s, module, true)) {
        s->taken = was.taken;
        s->again = was.again;
        ++*refused;
        return (true);
    }
    memcpy(s->now, s->next, sizeof(s->now));
    return ((give(s) && !bridge_run_phase(s->w.h.w, "update"))
        || kept_fail(t, "no phase after a reload: %s", plan_heard.error));
}

static bool leave(const versions_t *s, rules_try_t *t)
{
    bridge_budget_t used = {};
    const bool ok = !bridge_unload(s->w.h.w, ID[1])
        && !bridge_unload(s->w.h.w, ID[0])
        && !bridge_usage(s->w.h.w, &used, nullptr) && !used.types;

    return (ok || kept_fail(t, "%u types stay with no module: %s",
        used.types, plan_heard.error));
}

bool rules_kept_versions(rules_rng_t *r, rules_try_t *t)
{
    static uint32_t seen[3];
    static versions_t s;
    bool ok;

    s = (versions_t){ .w = { .wide = true, .set = set_budget } };
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++)
        s.below[k] = rules_below(r, k ? k + 1 : 3);
    ok = !plan_open(&s.w);
    for (uint32_t i = 0; ok && i < VERSIONS_MODULES; i++) {
        draw(&s, i, r);
        ok = !load(&s, i, false);
        memcpy(s.now, s.next, sizeof(s.now));
    }
    ok = (ok && !bridge_spawn(s.w.h.w, ID[0], s.ids, VERSIONS_IDS)
        && give(&s)) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < VERSIONS_STEPS; i++)
        ok = step(&s, r, &seen[2], t);
    ok = ok && leave(&s, t);
    seen[0] += s.taken;
    seen[1] += s.again;
    rules_need("a version that changes a type that no module had", seen[0]);
    rules_need("a version that takes a type that no module had", seen[1]);
    rules_need("a version that is refused", seen[2]);
    plan_close(&s.w);
    return (ok);
}
