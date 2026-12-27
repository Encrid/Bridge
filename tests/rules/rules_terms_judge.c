/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>

#include "rules_terms.h"

/*
** docs/extern/bridge_abi.h.md, *bridge_term_t*, *Target terms* and
** *add_system*.
*/

const terms_type_t TERMS_TYPE[TERMS_TYPES] = {
    { "{ uint32_t v; }", BRIDGE_TABLE, 4, 4, 0 },
    { "{ bridge_ref_clear_t a; bridge_ref_keep_t k; "
        "bridge_ref_cascade_t b; }", BRIDGE_TABLE, 24, 8, 2 },
    { "{ bridge_ref_keep_t a; }", BRIDGE_TABLE, 8, 8, 0 },
    { "{ uint32_t v; }", BRIDGE_TOGGLE, 4, 4, 0 },
    { "{ uint32_t v; }", BRIDGE_SPARSE_SET, 4, 4, 0 },
    { "{ bridge_ref_clear_t a; }", BRIDGE_SPARSE_SET, 8, 8, 1 },
    { "{ uint32_t v; }", BRIDGE_DIRECT_INDEXED, 4, 4, 0 },
    { "{ uint32_t v; }", BRIDGE_SINGLETON, 4, 4, 0 },
    { "{ uint32_t v; }", BRIDGE_MESSAGE, 4, 4, 0 },
    { "", BRIDGE_TABLE, 0, 1, 0 }
};

static void add(terms_t *x, const char *format, ...)
{
    va_list args;

    x->kind = format;
    va_start(args, format);
    vsnprintf(x->fault[x->fault_count++ % TERMS_FAULTS],
        sizeof(x->fault[0]), format, args);
    va_end(args);
}

static const char *who(const terms_t *x)
{
    return (x->events ? "observer 'oa'" : "system 'sa'");
}

static bool selects(const terms_term_t *t)
{
    return (t->oper == BRIDGE_AND || t->oper == BRIDGE_CHANGED
        || t->oper == BRIDGE_OR);
}

static bool is_target(const terms_term_t *t)
{
    return (t->oper == BRIDGE_TARGET_AND || t->oper == BRIDGE_TARGET_NOT);
}

static enum bridge_storage kept(const terms_term_t *t)
{
    return (TERMS_TYPE[t->slot].storage);
}

/* The faults of the 4 numbers of term i alone. */
static void judge_values(terms_t *x, uint32_t i)
{
    const terms_term_t *t = &x->term[i];

    if (!t->access)
        add(x, "term %u of %s: its access is unset", i, who(x));
    if (t->access > 2)
        add(x, "term %u of %s: its access is %u, and there is read and "
            "write", i, who(x), t->access);
    if (!t->oper)
        add(x, "term %u of %s: its operator is unset", i, who(x));
    if (t->oper > 7)
        add(x, "term %u of %s: its operator is %u, and there are seven", i,
            who(x), t->oper);
    if (t->field && t->oper && t->oper <= 7 && !is_target(t))
        add(x, "term %u of %s: its field is %u, and only a target term "
            "follows a field", i, who(x), t->field);
    if (t->oper == BRIDGE_CHANGED && x->events)
        add(x, "term %u of %s: an observer hears no write in place, so it "
            "has no term of BRIDGE_CHANGED", i, who(x));
    if (t->oper == BRIDGE_CHANGED && !x->tracked)
        add(x, "term %u of %s: BRIDGE_CHANGED needs track_changes of the "
            "deployment", i, who(x));
    if (is_target(t) && x->events)
        add(x, "term %u of %s: an observer hears the components of its own "
            "entity, so it has no target term", i, who(x));
}

/* The faults of the type of term i for its access and its operator. */
static void judge_type(terms_t *x, uint32_t i)
{
    const terms_term_t *t = &x->term[i];
    const bool hears = (x->events & BRIDGE_ON_MESSAGE) != 0;
    const bool walks = !x->events && (t->oper == BRIDGE_AND
        || t->oper == BRIDGE_NOT || t->oper == BRIDGE_CHANGED);

    if (hears && kept(t) != BRIDGE_MESSAGE)
        add(x, "term %u of %s: an observer of BRIDGE_ON_MESSAGE hears a "
            "message, and 'pa:K%u' is none", i, who(x), t->slot);
    if (!hears && kept(t) == BRIDGE_MESSAGE)
        add(x, "term %u of %s: 'pa:K%u' is a message, which only an "
            "observer of BRIDGE_ON_MESSAGE reads", i, who(x), t->slot);
    if (hears && (t->oper != BRIDGE_AND || t->access != BRIDGE_READ))
        add(x, "term %u of %s: an observer of BRIDGE_ON_MESSAGE reads its "
            "message, with BRIDGE_AND and BRIDGE_READ", i, who(x));
    if (t->access == BRIDGE_WRITE && TERMS_TYPE[t->slot].refs)
        add(x, "term %u of %s: 'pa:K%u' holds a reference that clears or "
            "cascades, which only an attach changes", i, who(x), t->slot);
    if (t->oper == BRIDGE_OR && kept(t) != BRIDGE_TABLE
        && kept(t) != BRIDGE_TOGGLE)
        add(x, "term %u of %s: 'pa:K%u' is kept in no table, and a group of "
            "BRIDGE_OR selects tables", i, who(x), t->slot);
    if (walks && kept(t) == BRIDGE_SINGLETON)
        add(x, "term %u of %s: 'pa:K%u' is a singleton, and is on no entity "
            "a system walks. It is stated optional and read where it is", i,
            who(x), t->slot);
    if (walks && kept(t) == BRIDGE_DIRECT_INDEXED)
        add(x, "term %u of %s: 'pa:K%u' is direct-indexed, and does not "
            "select what a system walks. It is stated optional and reached "
            "by the entity's id", i, who(x), t->slot);
}

/* A target term follows the closest earlier term that is no target term. */
static void judge_target(terms_t *x, uint32_t i)
{
    int64_t h = (int64_t)i - 1;
    const terms_term_t *t;
    uint32_t refs;

    while (h >= 0 && is_target(&x->term[h]))
        h--;
    if (h < 0) {
        add(x, "term %u of %s: a target term follows the closest earlier "
            "term that is not one, and there is none", i, who(x));
        return;
    }
    t = &x->term[h];
    if (t->oper != BRIDGE_AND)
        add(x, "term %u of %s: it follows term %u, which is not of "
            "BRIDGE_AND", i, who(x), (uint32_t)h);
    refs = t->slot < TERMS_TYPES ? TERMS_TYPE[t->slot].refs : 0;
    if (x->term[i].field >= refs)
        add(x, "term %u of %s: it follows reference %u of 'pa:K%u', which "
            "holds %u that clear or cascade", i, who(x), x->term[i].field,
            t->slot, refs);
}

/* A change of a sparse set only leads a walk that no table selects. */
static void judge_lead(terms_t *x)
{
    int64_t lead = -1;
    bool tables = false;

    for (uint32_t i = 0; i < x->count; i++) {
        if (x->term[i].slot >= TERMS_TYPES || !selects(&x->term[i]))
            continue;
        tables = tables || kept(&x->term[i]) == BRIDGE_TABLE
            || kept(&x->term[i]) == BRIDGE_TOGGLE;
        if (lead < 0 && kept(&x->term[i]) == BRIDGE_SPARSE_SET)
            lead = i;
    }
    for (uint32_t i = 0; i < x->count; i++)
        if (x->term[i].slot < TERMS_TYPES
            && x->term[i].oper == BRIDGE_CHANGED
            && kept(&x->term[i]) == BRIDGE_SPARSE_SET
            && (tables || (int64_t)i != lead))
            add(x, "term %u of %s: 'pa:K%u' is kept in a sparse set, and "
                "only the term that leads the walk is of BRIDGE_CHANGED", i,
                who(x), x->term[i].slot);
}

static void judge_query(terms_t *x)
{
    bool targets = false;
    bool changes = false;

    for (uint32_t i = 0; i < x->count; i++) {
        const bool before = i && x->term[i - 1].oper == BRIDGE_OR;
        const bool after = i + 1 < x->count
            && x->term[i + 1].oper == BRIDGE_OR;

        if (x->term[i].oper == BRIDGE_OR && !before && !after)
            add(x, "term %u of %s is a group of BRIDGE_OR alone, which "
                "BRIDGE_AND states", i, who(x));
        if (is_target(&x->term[i]) && !x->events)
            judge_target(x, i);
        targets = targets || is_target(&x->term[i]);
        changes = changes || x->term[i].oper == BRIDGE_CHANGED;
    }
    if (targets && changes && !x->events)
        add(x, "%s: a change of a target is no change of the walked table, "
            "so a system with a target term has no term of BRIDGE_CHANGED",
            who(x));
    if (!x->events)
        judge_lead(x);
}

static void judge_options(terms_t *x)
{
    bool any = false;

    for (uint32_t i = 0; i < x->count; i++)
        any = any || selects(&x->term[i]);
    if (x->count > TERMS_MOST)
        add(x, "%s asks for %u terms, which is more than [budget] terms of "
            "%u", x->events ? "an observer" : "a system", x->count,
            TERMS_MOST);
    if (x->events > 15)
        add(x, "observe: its events are unset, or name one there is not");
    if ((x->events & BRIDGE_ON_MESSAGE) && (x->events != BRIDGE_ON_MESSAGE
        || x->count != 1))
        add(x, "observe: BRIDGE_ON_MESSAGE is heard alone, with one term");
    if (x->events && !x->count)
        add(x, "%s has no term, and so nothing to observe", who(x));
    if (x->events)
        return;
    if (x->idle != BRIDGE_IDLE_RUN && x->idle != BRIDGE_IDLE_SKIP)
        add(x, "%s states idle %u, which is neither BRIDGE_IDLE_RUN nor "
            "BRIDGE_IDLE_SKIP", who(x), x->idle);
    if (x->idle == BRIDGE_IDLE_SKIP && !any)
        add(x, "%s skips when idle, and no term of BRIDGE_AND, "
            "BRIDGE_CHANGED or BRIDGE_OR selects a row for it", who(x));
    if (!x->run || x->run > 4)
        add(x, "%s states run %u, which is not BRIDGE_RUN_SHARED, "
            "BRIDGE_RUN_EXCLUSIVE, BRIDGE_RUN_SPLIT or BRIDGE_RUN_PINNED",
            who(x), x->run);
}

void terms_judge(terms_t *x)
{
    x->fault_count = 0;
    judge_options(x);
    for (uint32_t i = 0; i < x->count; i++) {
        if (x->term[i].slot >= TERMS_TYPES)
            add(x, "term %u of %s names slot %u, which it never declared", i,
                who(x), x->term[i].slot);
        judge_values(x, i);
        if (x->term[i].slot < TERMS_TYPES)
            judge_type(x, i);
    }
    judge_query(x);
}
