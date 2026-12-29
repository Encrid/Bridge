/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_versions.h"

/*
** The types that the version declares in another way than the world has them:
** with another storage layout, or with another component layout.
*/
typedef struct {
    bool moves[VERSIONS_TYPES];
    bool relaid[VERSIONS_TYPES];
} versions_change_t;

static void compare(const versions_t *s, uint32_t module,
    versions_change_t *c)
{
    for (uint32_t k = 0; k < VERSIONS_TYPES; k++) {
        const version_t *was = &s->now[k];
        const version_t *v = &s->next[k];

        c->moves[k] = c->relaid[k] = false;
        if (versions_get_owner(s, k) != module || !v->stated
            || !was->storage || !s->knew[k])
            continue;
        c->moves[k] = was->storage != v->storage;
        c->relaid[k] = !was->words != !v->words || (v->words
            && (was->more != v->more || versions_has_field(s, k, true)
                != versions_has_field(s, k, false)))
            || (versions_has_field(s, k, true) && c->relaid[s->below[k]]);
    }
}

static bool is_said(const char *text, const char *name, const char *second,
    const char *third)
{
    char want[PLAN_LINE];

    (void)snprintf(want, sizeof(want), text, name, second, third);
    return (plan_said(want));
}

/* Whether the other module has k, as its own one or by a find. */
static bool has_other(const versions_t *s, uint32_t module, uint32_t k)
{
    return (s->knew[k] && (s->now[k].finders >> !module & 1
        || (s->now[k].stated && versions_get_owner(s, k) != module)));
}

/*
** The nearest types with k in a field, at any depth, that the other module has.
** 2 of them can be at 1 depth, and the text names one of these.
*/
static bool judge_holder(const versions_t *s, uint32_t module, uint32_t k,
    bool *said)
{
    uint32_t level[VERSIONS_TYPES] = {};
    uint32_t near = UINT32_MAX;

    *said = false;
    for (uint32_t i = k + 1; i < VERSIONS_TYPES; i++) {
        const uint32_t of = s->below[i];

        if (!s->knew[i] || !versions_has_field(s, i, true)
            || (of != k && !level[of]))
            continue;
        level[i] = level[of] + 1;
        if (has_other(s, module, i) && level[i] < near)
            near = level[i];
    }
    for (uint32_t i = k + 1; i < VERSIONS_TYPES; i++)
        *said |= level[i] == near && has_other(s, module, i)
            && is_said("type '%s' has another component layout here, and "
                "'%s', which module '%s' declares, has a field of it",
                VERSIONS_NAMES[k], VERSIONS_NAMES[i], VERSIONS_ID[!module]);
    return (near != UINT32_MAX);
}

/* Whether the version may not change k, and if the text of that came. */
static bool judge_type(const versions_t *s, uint32_t module, uint32_t k,
    const versions_change_t *c, bool *said)
{
    const bool tagged = !s->next[k].words;

    if (!c->moves[k] && !c->relaid[k])
        return (false);
    if (has_other(s, module, k)) {
        *said = is_said(c->relaid[k] ? "type '%s' has another component "
            "layout here: fingerprint " : "type '%s' is stated as ",
            VERSIONS_NAMES[k], "", "") && is_said(". It is also declared by "
            "'%s'", VERSIONS_ID[!module], "", "");
        return (true);
    }
    if (c->relaid[k] && judge_holder(s, module, k, said))
        return (true);
    if (tagged == !s->now[k].words)
        return (false);
    *said = is_said("type '%s' is %s here and was %s: a reload does not "
        "change what kind of type one is", VERSIONS_NAMES[k],
        tagged ? "a tag" : "a struct", tagged ? "a struct" : "a tag");
    return (true);
}

/*
** A type that the version only finds, or only has in a field, keeps the old
** layout of a type below it. A type that the version declares again can keep it
** too: a type above that is not declared again has the old one of its layouts.
*/
static bool judge_left(versions_t *s, uint32_t module,
    const versions_change_t *c, bool *said)
{
    bool held[VERSIONS_TYPES] = {};
    bool old[VERSIONS_TYPES] = {};
    bool left = false;

    for (uint32_t k = VERSIONS_TYPES; k--;) {
        const bool own = versions_get_owner(s, k) == module
            && s->next[k].stated;
        const bool plain = !own && (held[k]
            || (s->next[k].finders >> module & 1));
        const uint32_t of = s->below[k];

        old[k] |= plain;
        held[of] |= (own || plain) && versions_has_field(s, k, plain);
        if (!old[k] || !versions_has_field(s, k, true))
            continue;
        old[of] = true;
        if (own || !c->relaid[of])
            continue;
        left = true;
        s->seen[VERSIONS_THROUGH] += !plain;
        *said |= is_said("type '%s' has a field of '%s', which has another "
            "component layout here, and no module of the reload declares "
            "'%s' again", VERSIONS_NAMES[k], VERSIONS_NAMES[of],
            VERSIONS_NAMES[k]);
    }
    return (left);
}

bool versions_judge(versions_t *s, uint32_t module, bool refused,
    rules_try_t *t)
{
    versions_change_t c;
    bool fault = false;
    bool said = false;

    compare(s, module, &c);
    for (uint32_t k = 0; k < VERSIONS_TYPES && !fault; k++)
        fault = judge_type(s, module, k, &c, &said);
    fault = fault || judge_left(s, module, &c, &said);
    return ((fault == refused && said == refused) || kept_fail(t, "a version "
        "of '%s' has %s, and the reload %s: %s", VERSIONS_ID[module], fault
        ? "a fault" : "no fault", refused ? "is refused" : "is taken",
        plan_heard.error));
}
