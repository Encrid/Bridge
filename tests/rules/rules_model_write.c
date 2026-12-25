/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

typedef struct {
    uint32_t w[MODEL_EDITS][PLAYED_WORDS];
    bridge_edit_t edits[MODEL_EDITS];
    alignas(8) uint8_t values[MODEL_EDITS][PLAYED_SIZE + PLAYED_ITEMS];
    uint32_t count;
} model_write_t;

static const enum bridge_edit_kind EDITS[8] = { BRIDGE_EDIT_ATTACH,
    BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_ATTACH,
    BRIDGE_EDIT_DETACH, BRIDGE_EDIT_DETACH, BRIDGE_EDIT_DESTROY,
    BRIDGE_EDIT_TOGGLE };

/*
** The value of a seed, as the module hands it over: its items in the row, or
** at the next multiple of 8.
*/
void model_put_value(const model_t *m, const uint32_t *w, uint8_t *to)
{
    const played_layout_t *l = m->types[w[2]].l;
    const uint32_t count = played_count(l, w[3]);
    const uint32_t end = (l->size + 7u) & ~7u;
    bridge_items_t head = { 0, count };

    played_fill(to, l, w[3], m->made, m->count);
    if (!l->list)
        return;
    if (count > l->room || w[3] % 2)
        head.at = count ? end : 0;
    played_items(head.at ? to + end : to + l->list + 7, l, w[3]);
    memcpy(to + l->list - 1, &head, sizeof(head));
}

/* Draws an edit of a type that takes it, or gives false. */
static bool draw_edit(const model_t *m, rules_rng_t *r, model_write_t *s)
{
    const uint32_t i = s->count;
    const uint32_t k = rules_below(r, m->type_count);
    const enum bridge_storage kept = m->types[k].storage;
    const enum bridge_edit_kind kind = EDITS[kept == BRIDGE_TOGGLE
        && rules_below(r, 2) ? 7 : rules_below(r, 8)];
    const bool lone = kept == BRIDGE_SINGLETON && kind != BRIDGE_EDIT_DESTROY;
    const uint32_t e = lone ? 0 : 1 + rules_below(r, m->count - 1);
    static const uint32_t CALLS[5] = { 0, PLAYED_ATTACH, PLAYED_DETACH,
        PLAYED_DESTROY, PLAYED_CALLS };

    if (kept == BRIDGE_MESSAGE || (kind == BRIDGE_EDIT_TOGGLE
        && kept != BRIDGE_TOGGLE))
        return (false);
    memcpy(s->w[i], (uint32_t[PLAYED_WORDS]){ CALLS[kind], e, k,
        rules_below(r, 4) * rules_below(r, 1000) }, sizeof(s->w[i]));
    if (kind == BRIDGE_EDIT_ATTACH)
        model_put_value(m, s->w[i], s->values[i]);
    else if (kind == BRIDGE_EDIT_TOGGLE)
        s->values[i][0] = (uint8_t)rules_below(r, 3);
    s->edits[i] = (bridge_edit_t){ kind, m->types[k].type, m->made[e],
        kind == BRIDGE_EDIT_ATTACH && !m->types[k].l->size ? nullptr
        : s->values[i] };
    s->count++;
    return (true);
}

/* Follows the edits, then turns the toggles. Tells what the write answers. */
static int follow(model_t *m, const model_write_t *s)
{
    int answer;
    uint32_t e;

    model_begin(m);
    for (uint32_t i = 0; i < s->count; i++)
        if (s->w[i][0] != PLAYED_CALLS)
            model_call(m, s->w[i]);
    model_end(m);
    answer = m->strays ? BRIDGE_WRITE_SKIPPED : 0;
    for (uint32_t i = 0; i < s->count; i++) {
        e = s->w[i][1];
        if (s->w[i][0] != PLAYED_CALLS)
            continue;
        if (m->now[e].state == MODEL_DEAD
            || !(m->now[e].has >> s->w[i][2] & 1))
            answer = 1;
        else
            m->now[e].v[s->w[i][2]].on = s->values[i][0] != 0;
    }
    return (answer);
}

/*
** The host writes a list of edits as the module: they apply in 1 barrier, as
** the calls of the module do, and the toggles turn after it.
*/
bool model_write(model_t *m, const char *identity, rules_rng_t *r,
    rules_try_t *t)
{
    static model_write_t s;
    const uint32_t count = rules_below(r, MODEL_EDITS + 1);
    int want;
    int got;

    s = (model_write_t){};
    while (m->count > 1 && s.count < count)
        (void)draw_edit(m, r, &s);
    want = follow(m, &s);
    got = bridge_write(m->w.h.w, identity, s.edits, s.count);
    return (got == want || kept_fail(t, "a write of %u edits gives %d, and "
        "the model %d: %s", s.count, got, want, plan_heard.error));
}
