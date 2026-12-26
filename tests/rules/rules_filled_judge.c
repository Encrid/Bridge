/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_filled.h"

/*
** What a setting does to its field, by the table of docs/extern/bridge.h.md,
** *config*. The first refusal in the order of the settings is the reason.
*/

typedef struct {
    filled_t *x;
    const char *key;
    enum filled_kind kind;
    uint32_t at;
} filled_place_t;

static bool refuse(filled_t *x, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsnprintf(x->why, sizeof(x->why), format, args);
    va_end(args);
    return (false);
}

static bool misfit(const filled_place_t *p, enum bridge_setting_kind is,
    const char *takes)
{
    static const char *const SAID[6] = { "", "a bool", "an integer",
        "a float", "text", "a list" };

    return (refuse(p->x, "its setting '%s' is %s, and the field it names is "
        "%s", p->key, SAID[is], takes));
}

static bool misplaced(const filled_place_t *p, int64_t v, const char *why)
{
    return (refuse(p->x, "its setting '%s' is %lld, which %s", p->key,
        (long long)v, why));
}

static bool put(const filled_place_t *p, const void *bytes, uint32_t size)
{
    memcpy(p->x->row + p->at, bytes, size);
    return (true);
}

static bool judge_integer(const filled_place_t *p, enum filled_kind base,
    int64_t v, const char *beyond)
{
    const filled_is_t *is = &FILLED_IS[base];

    if (v < is->least || v > is->most)
        return (misplaced(p, v, beyond));
    return (put(p, &v, is->size));
}

static bool judge_enum(const filled_place_t *p, enum bridge_setting_kind is,
    bridge_value_t v)
{
    const filled_names_t *e = &p->x->e;
    const filled_is_t *base = &FILLED_IS[e->base];

    if (is != BRIDGE_INT && is != BRIDGE_STRING)
        return (misfit(p, is, "an enum"));
    for (uint32_t i = 0; i < e->count; i++)
        if (is == BRIDGE_INT ? e->values[i] == v.i
            : !strcmp(e->names[i], v.s))
            return (put(p, &e->values[i], base->size));
    if (is == BRIDGE_STRING)
        return (refuse(p->x, "its setting '%s' is '%s', which the enum of "
            "the field it names has no constant for", p->key, v.s));
    return (misplaced(p, v.i, v.i < base->least || v.i > base->most
        ? "the enum of the field it names cannot hold"
        : "is no constant of the enum of the field it names"));
}

static bool judge_mask(const filled_place_t *p, enum bridge_setting_kind is,
    int64_t v)
{
    const filled_names_t *b = &p->x->b;
    uint64_t bits = 0;

    if (is != BRIDGE_INT)
        return (misfit(p, is, "a bitmask"));
    for (uint32_t i = 0; i < b->count; i++)
        bits |= (uint64_t)b->values[i];
    if (v >= 0 && v <= FILLED_IS[b->base].most && ((uint64_t)v & ~bits))
        return (misplaced(p, v, "has a bit that no constant of the bitmask "
            "of the field it names has"));
    return (judge_integer(p, b->base, v,
        "the bitmask of the field it names cannot hold"));
}

static bool judge_float(const filled_place_t *p, enum bridge_setting_kind is,
    bridge_value_t v)
{
    const double wide = is == BRIDGE_INT ? (double)v.i : v.f;
    const float narrow = (float)wide;

    if (is != BRIDGE_INT && is != BRIDGE_FLOAT)
        return (misfit(p, is, "a float"));
    return (p->kind == FILLED_F32 ? put(p, &narrow, sizeof(narrow))
        : put(p, &wide, sizeof(wide)));
}

/* The value of 1 item, or of a field that is no array. */
static bool judge_one(const filled_place_t *p, enum bridge_setting_kind is,
    bridge_value_t v)
{
    if (p->kind == FILLED_BOOL)
        return (is == BRIDGE_BOOL ? put(p, &v.b, 1)
            : misfit(p, is, "a bool"));
    if (p->kind == FILLED_ENUM)
        return (judge_enum(p, is, v));
    if (p->kind == FILLED_MASK)
        return (judge_mask(p, is, v.i));
    if (p->kind == FILLED_F32 || p->kind == FILLED_F64)
        return (judge_float(p, is, v));
    if (p->kind > FILLED_STRUCT)
        return (misfit(p, is, "of a type no setting fills"));
    if (p->kind == FILLED_STRUCT || (p->kind == FILLED_TEXT
        && is != BRIDGE_STRING))
        return (misfit(p, is, "a struct, which only text into a "
            "bridge_text_t fills"));
    if (p->kind == FILLED_TEXT) {
        p->x->texts[p->x->text_count++] = (filled_text_t){ p->at, v.s };
        return (true);
    }
    return (is == BRIDGE_INT ? judge_integer(p, p->kind, v.i,
        "the field it names cannot hold") : misfit(p, is, "an integer"));
}

static bool judge_list(filled_place_t *p, const filled_field_t *f,
    const bridge_setting_list_t *l)
{
    uint32_t align;
    const uint32_t size = filled_size(p->x, f->kind, &align);

    if (!f->items)
        return (misfit(p, BRIDGE_LIST, "no array"));
    if (f->kind == FILLED_CHAR)
        return (misfit(p, BRIDGE_LIST, "an array of char, which only text "
            "fills"));
    if (l->count != f->items)
        return (refuse(p->x, "its setting '%s' is a list of %u items, and "
            "the field it names is an array of %u", p->key, l->count,
            f->items));
    for (uint32_t i = 0; i < l->count; i++, p->at += size)
        if (!judge_one(p, l->item, l->items[i]))
            return (false);
    return (true);
}

static bool judge_setting(filled_t *x, const bridge_setting_t *s)
{
    const filled_field_t *f = x->f;
    filled_place_t p = { x, s->key, FILLED_BOOL, 0 };
    uint32_t len;

    while (f < x->f + x->count && strcmp(f->name, s->key))
        f++;
    if (f == x->f + x->count)
        return (refuse(x, "its settings have a key '%s', and 'pl:C' has no "
            "field of that name", s->key));
    p.kind = f->kind;
    p.at = f->at;
    if (s->kind == BRIDGE_LIST)
        return (judge_list(&p, f, s->v.l));
    if (!f->items)
        return (judge_one(&p, s->kind, s->v));
    if (f->kind != FILLED_CHAR || s->kind != BRIDGE_STRING)
        return (misfit(&p, s->kind, "an array, which only a list, or text "
            "into a char array, fills"));
    len = (uint32_t)strlen(s->v.s);
    if (len >= f->items)
        return (refuse(x, "its setting '%s' is %u bytes of text, and the "
            "field it names holds %u with the zero that ends it", s->key,
            len, f->items));
    return (put(&p, s->v.s, len));
}

void filled_judge(filled_t *x)
{
    bool ok = true;

    memset(x->row, 0, sizeof(x->row));
    x->text_count = 0;
    x->why[0] = '\0';
    for (uint32_t i = 0; ok && i < x->setting_count; i++)
        ok = judge_setting(x, &x->s[i]);
}
