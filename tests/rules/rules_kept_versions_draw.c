/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_versions.h"

/*
** How a version differs from the one before. VERSIONS_LEFT declares only the
** types that no field needs. VERSIONS_CALM and VERSIONS_BARE change only the
** orphans that the world has.
*/
enum versions_kind { VERSIONS_ANY, VERSIONS_LEFT, VERSIONS_CALM,
    VERSIONS_BARE, VERSIONS_KINDS };

/* The first 2, 3 or 4 types are of the first module. */
uint32_t versions_get_owner(const versions_t *s, uint32_t k)
{
    return (k > s->below[0] + 1);
}

bool versions_has_field(const versions_t *s, uint32_t k, bool now)
{
    return (k && s->below[k] < k && !(now ? s->now[k].bare
        : s->next[k].bare));
}

bool versions_is_known(const versions_t *s, uint32_t k, bool now)
{
    bool known[VERSIONS_TYPES] = {};

    for (uint32_t i = VERSIONS_TYPES; i-- > k;) {
        const version_t *v = now ? &s->now[i] : &s->next[i];

        known[i] |= v->stated || v->finders;
        if (versions_has_field(s, i, now))
            known[s->below[i]] |= known[i];
    }
    return (known[k]);
}

/* Whether no type has a field of k, and k has none. */
static bool is_lone(const versions_t *s, uint32_t k)
{
    bool lone = !k || s->below[k] == k;

    for (uint32_t i = k + 1; i < VERSIONS_TYPES; i++)
        lone &= s->below[i] != k;
    return (lone);
}

/* The units of 4 bytes, or of 8 if the first one is a reference. */
static uint32_t count_words(const versions_t *s, uint32_t k)
{
    const version_t *v = &s->next[k];

    return (1 + v->more + (versions_has_field(s, k, false)
        ? s->next[s->below[k]].words : 0));
}

static bool is_orphan(const versions_t *s, uint32_t k)
{
    return (!s->now[k].stated && s->knew[k]);
}

static bool is_needed(const versions_t *s, uint32_t k)
{
    bool needed = false;

    for (uint32_t i = k + 1; i < VERSIONS_TYPES; i++)
        needed |= s->below[i] == k && versions_has_field(s, i, true)
            && s->knew[i];
    return (needed);
}

static void change(versions_t *s, uint32_t k, rules_rng_t *r)
{
    static const enum bridge_storage KEPT[5] = { BRIDGE_TABLE,
        BRIDGE_TOGGLE, BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };
    version_t *v = &s->next[k];

    v->bare |= s->now[k].storage && !rules_below(r, 4);
    v->more += !rules_below(r, 4);
    if (!s->now[k].stated || !rules_below(r, 3))
        v->storage = KEPT[s->apart ? 3 + rules_below(r, 2)
            : rules_below(r, 5)];
    v->words = count_words(s, k);
    v->words *= !is_lone(s, k) || rules_below(r, 3) != 0;
}

/*
** A version that changes only orphans: their storage layout, or also the field
** of a type below, which goes. Then no type of the version has a field of one,
** and an orphan below one can end. With only another storage layout, no other
** type goes, so no other release frees an empty table.
*/
static bool change_orphan(versions_t *s, uint32_t k, bool bare, bool above,
    rules_rng_t *r)
{
    version_t *v = &s->next[k];
    const bool tabled = v->storage == BRIDGE_TABLE
        || v->storage == BRIDGE_TOGGLE;

    v->stated &= !above;
    if (!is_orphan(s, k) || above || !rules_below(r, 4)
        || (bare && !versions_has_field(s, k, true)))
        return (above);
    v->stated = true;
    if (!bare && !rules_below(r, 4))
        return (false);
    if (s->apart)
        v->storage ^= BRIDGE_SPARSE_SET ^ BRIDGE_DIRECT_INDEXED;
    else
        v->storage = !tabled ? BRIDGE_TABLE : rules_below(r, 2)
            ? BRIDGE_SPARSE_SET : BRIDGE_DIRECT_INDEXED;
    if (!bare)
        return (false);
    v->bare = true;
    v->words = count_words(s, k);
    return (true);
}

/*
** In a deep world the types that a field needs go, until one of them is an
** orphan with rows. Then the version is one that changes orphans, 2 of 3 times.
** In a low world it is most often one that takes the field of an orphan away, and
** no other module finds an orphan.
*/
static enum versions_kind draw_kind(const versions_t *s, uint32_t module,
    rules_rng_t *r)
{
    bool any = false;
    bool rows = false;
    bool needed = false;

    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        needed |= versions_get_owner(s, k) == module && s->now[k].stated
            && is_needed(s, k);
        if (versions_get_owner(s, k) != module || !is_orphan(s, k))
            continue;
        any = true;
        rows |= s->has[k];
    }
    if (s->low && (rows || needed) && rules_below(r, 4))
        return (rows ? VERSIONS_BARE : VERSIONS_LEFT);
    if (rows && rules_below(r, 3))
        return (VERSIONS_CALM + rules_below(r, 2));
    if (s->deep && needed && rules_below(r, 3))
        return (VERSIONS_LEFT);
    return (rules_below(r, any ? VERSIONS_KINDS : VERSIONS_CALM));
}

/*
** A type that a version leaves out keeps the layout that the world has, and the
** version can find it if the world has it.
*/
static void draw(versions_t *s, uint32_t module, rules_rng_t *r)
{
    const enum versions_kind kind = draw_kind(s, module, r);
    bool above[VERSIONS_TYPES] = {};

    memcpy(s->next, s->now, sizeof(s->next));
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        version_t *v = &s->next[k];
        const bool own = versions_get_owner(s, k) == module;

        v->finders &= ~(1u << module);
        if (own && kind == VERSIONS_LEFT)
            v->stated &= !is_needed(s, k);
        else if (own && kind)
            above[k] = change_orphan(s, k, kind == VERSIONS_BARE,
                versions_has_field(s, k, true) && above[s->below[k]], r);
        else if (own)
            v->stated = !v->storage || rules_below(r, 3);
        v->stated &= !(own && s->low && is_orphan(s, k) && s->has[k]);
        if (own && v->stated && !kind)
            change(s, k, r);
        if (own ? !v->stated && kind != VERSIONS_BARE : !s->low && kind
            != VERSIONS_BARE)
            v->finders |= (uint32_t)(s->knew[k]
                && rules_below(r, 4) < (own ? 3 : 1)) << module;
    }
}

/* Whether the world has each type that the version has a field of. */
static bool knows(const versions_t *s, uint32_t module)
{
    bool ok = true;

    for (uint32_t k = 1; k < VERSIONS_TYPES; k++)
        ok &= versions_get_owner(s, k) != module || !s->next[k].stated
            || !versions_has_field(s, k, false)
            || s->next[s->below[k]].stated || s->knew[s->below[k]];
    return (ok);
}

void versions_draw(versions_t *s, uint32_t module, rules_rng_t *r)
{
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++)
        s->knew[k] = versions_is_known(s, k, true);
    do
        draw(s, module, r);
    while (!knows(s, module));
}

bool versions_draw_through(versions_t *s)
{
    constexpr uint32_t LAST = VERSIONS_TYPES - 1;

    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        s->knew[k] = versions_is_known(s, k, true);
        if (versions_get_owner(s, k) || !s->knew[k]
            || (k && (s->below[k] != k - 1 || !versions_has_field(s, k, true))))
            return (false);
    }
    memcpy(s->next, s->now, sizeof(s->next));
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        s->next[k].stated = k == 0 || k == LAST - 1;
        s->next[k].finders &= ~1u;
    }
    s->next[LAST].finders |= 1;
    s->next[0].more++;
    s->next[0].words = count_words(s, 0);
    s->next[LAST - 1].bare = true;
    s->next[LAST - 1].words = count_words(s, LAST - 1);
    return (true);
}
