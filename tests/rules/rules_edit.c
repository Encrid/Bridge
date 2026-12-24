/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules.h"

static const char ME[] = "shown:shown@0.1.0";

/*
** An index change is a destroy, an attach of a type that the entity does not
** hold, or a detach of a type that it holds. A write of a value, a toggle and
** an edit of a singleton change no entry of the index.
*/
static bool holds(rules_world_t *s, uint32_t type, uint64_t id)
{
    alignas(8) uint8_t value[256];
    int got = bridge_read_value(s->h.w, id, s->types[type],
        (bridge_buffer_t){ value, sizeof(value) });

    return (got == 1 || got == BRIDGE_READ_OFF);
}

static bool moves_index(rules_world_t *s, uint32_t kind, uint32_t type,
    uint64_t id)
{
    if (kind == BRIDGE_EDIT_DESTROY)
        return (true);
    if (!id || (kind != BRIDGE_EDIT_ATTACH && kind != BRIDGE_EDIT_DETACH))
        return (false);
    return (holds(s, type, id) == (kind == BRIDGE_EDIT_DETACH));
}

static int put(rules_world_t *s, uint32_t kind, uint32_t type, uint64_t id,
    const void *value)
{
    bridge_edit_t e = { kind, s->types[type], id, type == RULES_MARK
        ? nullptr : value };
    bool moves = moves_index(s, kind, type, id);
    int got;
    bool odd;

    rules_forget();
    got = bridge_write(s->h.w, ME, &e, kind ? 1 : 0);
    odd = got && !strstr(rules_last_say(), "their entity is dead");
    s->odd += odd;
    s->changes += !got && moves;
    s->refused += got != 0;
    s->lists_refused += odd && type == RULES_LABEL;
    s->lists += !got && type == RULES_LABEL && kind == BRIDGE_EDIT_ATTACH;
    return (got);
}

static uint64_t pick(rules_world_t *s, rules_rng_t *r)
{
    uint32_t shared = s->base < RULES_SMALL ? s->base : RULES_SMALL;
    uint32_t i = rules_below(r, shared + s->count - s->base);

    return (s->ids[i < shared ? i : s->base + i - shared]);
}

void rules_spawn(rules_world_t *s, rules_rng_t *r)
{
    static const uint32_t more[] = { RULES_MARK, RULES_LIT, RULES_NEAR,
        RULES_CELL, RULES_ZONE };
    int32_t v[3] = { (int32_t)rules_below(r, 100), (int32_t)rules_below(r,
        100), (int32_t)rules_below(r, 100) };
    bridge_edit_t e[6];
    uint32_t n = 1;
    uint64_t id = 0;

    if (s->count == RULES_ROOM || bridge_spawn(s->h.w, ME, &id, 1))
        return;
    s->ids[s->count++] = id;
    e[0] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[RULES_POS], id, v };
    for (uint32_t i = 0; i < sizeof(more) / sizeof(*more); i++)
        if (rules_below(r, 3) == 0)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[more[i]],
                id, more[i] == RULES_MARK ? nullptr : v };
    s->changes++;
    rules_forget();
    if (bridge_write(s->h.w, ME, e, n)) {
        s->refused++;
        s->odd++;
    }
}

static void give_old(rules_world_t *s, const uint8_t *bytes, uint32_t len,
    uint64_t id)
{
    int64_t at = bridge_alloc(s->h.w, ME, bytes, len);
    uint32_t text[2] = { (uint32_t)at, len };

    if (at >= 0)
        (void)put(s, BRIDGE_EDIT_ATTACH, RULES_LABEL, id, text);
}

static void give_list(rules_world_t *s, rules_rng_t *r, uint64_t id)
{
    alignas(8) uint8_t value[8 + 32];
    uint32_t len = 1 + rules_below(r, 32);
    const uint32_t text[2] = { 8, len };

    memcpy(value, text, sizeof(text));
    for (uint32_t i = 0; i < len; i++)
        value[8 + i] = (uint8_t)rules_next(r);
    if (s->old_list)
        give_old(s, value + 8, len, id);
    else
        (void)put(s, BRIDGE_EDIT_ATTACH, RULES_LABEL, id, value);
}

static void edit_one(rules_world_t *s, rules_rng_t *r, uint32_t op)
{
    static const uint32_t kinds[] = { BRIDGE_EDIT_DESTROY,
        BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_DETACH, BRIDGE_EDIT_ATTACH,
        BRIDGE_EDIT_TOGGLE, BRIDGE_EDIT_ATTACH, 0 };
    static const uint32_t more[] = { RULES_MARK, RULES_LIT, RULES_NEAR,
        RULES_CELL, RULES_ZONE };
    int32_t v[3] = { (int32_t)rules_next(r), 7, 1 };
    bool on = rules_below(r, 2);
    uint32_t type = op == 1 ? more[rules_below(r, 5)] : RULES_POS;
    uint64_t id;

    if (op == 2)
        type = rules_below(r, RULES_TYPES);
    if (op == 4 || op == 5)
        type = op == 4 ? RULES_LIT : RULES_WORLD;
    id = op == 5 || type == RULES_WORLD ? 0 : pick(s, r);
    if (op != 4 || !put(s, BRIDGE_EDIT_ATTACH, RULES_LIT, id, v))
        (void)put(s, kinds[op], type, id, op == 4 ? (void *)&on : (void *)v);
}

void rules_step(rules_world_t *s, rules_rng_t *r, bool each)
{
    int32_t v[3] = { (int32_t)rules_next(r), 7, 1 };
    uint32_t op = rules_below(r, 11);

    if (op < 3)
        rules_spawn(s, r);
    else if (op == 3) {
        if (!s->list_cut)
            give_list(s, r, pick(s, r));
    } else
        edit_one(s, r, op - 4);
    for (uint32_t i = 0; each && i < s->count; i++)
        (void)put(s, BRIDGE_EDIT_ATTACH, RULES_POS, s->ids[i], v);
}
