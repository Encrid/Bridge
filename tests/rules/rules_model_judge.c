/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

static bool judge_list(const model_t *m, uint32_t e, uint32_t k,
    rules_try_t *t)
{
    const model_value_t *v = &m->now[e].v[k];
    const played_layout_t *l = m->types[k].l;
    const void *items = nullptr;
    uint32_t room = 0;
    const int64_t n = l->list ? bridge_read_list(m->w.h.w,
        (bridge_list_ref_t){ m->made[e], m->types[k].type, l->list - 1u },
        &items, &room) : v->count;

    if (n == v->count && (!l->list || (items && room == v->room))
        && (!n || !memcmp(items, v->items, (size_t)n * l->item)))
        return (true);
    return (kept_fail(t, "entity %u, type %u: a list of %d items with room "
        "for %u, and the model has %u and %u", e, k, (int)n, room, v->count,
        v->room));
}

/* The answer of bridge_read_value for a type of an entity. */
static int get_answer(const model_t *m, uint32_t e, uint32_t k)
{
    if (e && m->now[e].state == MODEL_DEAD)
        return (BRIDGE_READ_DEAD);
    if (!(m->now[e].has >> k & 1))
        return (0);
    return (m->types[k].storage == BRIDGE_TOGGLE && !m->now[e].v[k].on
        ? BRIDGE_READ_OFF : 1);
}

static bool judge_value(const model_t *m, uint32_t e, uint32_t k,
    rules_try_t *t)
{
    const played_layout_t *l = m->types[k].l;
    const int want = get_answer(m, e, k);
    alignas(8) uint8_t got[PLAYED_SIZE] = {};
    const int is = bridge_read_value(m->w.h.w, m->made[e], m->types[k].type,
        (bridge_buffer_t){ got, sizeof(got) });

    if (l->size && bridge_read_value(m->w.h.w, m->made[e], m->types[k].type,
        (bridge_buffer_t){ got, l->size - 1u }) != -1)
        return (kept_fail(t, "entity %u, type %u: a read with too few bytes "
            "is taken", e, k));
    if (is != want)
        return (kept_fail(t, "entity %u, type %u: the read gives %d, and the "
            "model %d", e, k, is, want));
    if (want != 1 && want != BRIDGE_READ_OFF)
        return (true);
    if (l->list)
        memset(got + l->list - 1, 0, sizeof(bridge_items_t) + (size_t)l->room
            * l->item);
    for (uint32_t i = 0; i < l->size; i++)
        if (got[i] != m->now[e].v[k].bytes[i])
            return (kept_fail(t, "entity %u, type %u: byte %u is %u, and the "
                "model has %u", e, k, i, got[i], m->now[e].v[k].bytes[i]));
    return (judge_list(m, e, k, t));
}

/* Each message of the step is there, in the order of the sends. */
static bool judge_type(const model_t *m, uint32_t k, bool gone,
    rules_try_t *t)
{
    static uint8_t got[PLAYED_SIZE * MODEL_TOLD];
    const uint32_t size = m->types[k].l->size;
    const int n = bridge_read_messages(m->w.h.w, m->types[k].type, got,
        sizeof(got));
    int at = 0;

    for (uint32_t i = 0; !gone && i < m->sent_count; i++) {
        if (m->sent[i].arg[0] != k)
            continue;
        if (at < n && size && memcmp(got + (uint32_t)at * size,
            &m->sent[i].arg[1], size < 4 ? size : 4))
            return (kept_fail(t, "message %d of type %u has other bytes", at,
                k));
        at++;
    }
    return (at == n || kept_fail(t, "%d messages of type %u, and the model "
        "sent %d", n, k, at));
}

/* Holds each message against the model. The next call drops them all. */
bool model_judge_sent(const model_t *m, bool gone, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t k = 0; ok && k < m->type_count; k++)
        ok = m->types[k].storage != BRIDGE_MESSAGE
            || judge_type(m, k, gone, t);
    return (ok);
}

/* Holds each value and each list against the model. */
bool model_judge(const model_t *m, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t k = 0; ok && k < m->type_count; k++) {
        if (m->types[k].storage == BRIDGE_MESSAGE)
            continue;
        if (m->types[k].storage == BRIDGE_SINGLETON) {
            ok = judge_value(m, 0, k, t);
            continue;
        }
        for (uint32_t e = 1; ok && e < m->count; e++)
            ok = judge_value(m, e, k, t);
    }
    return (ok);
}
