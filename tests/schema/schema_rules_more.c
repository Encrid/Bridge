/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "schema_rules.h"

typedef struct {
    const char *name;
    enum schema_kind kind;
    uint32_t size;
    int64_t least;
    uint64_t most;
} base_t;

static const base_t BASES[] = {
    { "uint8_t", SCHEMA_U8, 1, 0, UINT8_MAX },
    { "uint16_t", SCHEMA_U16, 2, 0, UINT16_MAX },
    { "uint32_t", SCHEMA_U32, 4, 0, UINT32_MAX },
    { "uint64_t", SCHEMA_U64, 8, 0, UINT64_MAX },
    { "int8_t", SCHEMA_I8, 1, INT8_MIN, INT8_MAX },
    { "int16_t", SCHEMA_I16, 2, INT16_MIN, INT16_MAX },
    { "int32_t", SCHEMA_I32, 4, INT32_MIN, INT32_MAX },
    { "int64_t", SCHEMA_I64, 8, INT64_MIN, INT64_MAX },
    { "float", SCHEMA_F32, 4, 0, 0 },
    { "bool", SCHEMA_BOOL, 1, 0, 0 },
    { "Mode", SCHEMA_ENUM, 2, 0, 0 }
};

/* An enum has 8, 16 or 32 bits, and a bitmask no sign. 1 of 24 is wrong. */
static const base_t *draw_base(schema_draft_t *d, bool bits)
{
    static const uint8_t ENUMS[6] = { 0, 1, 2, 4, 5, 6 };
    const base_t *b = &BASES[bits ? rules_below(&d->g, 4)
        : ENUMS[rules_below(&d->g, 6)]];

    if (rules_below(&d->g, 24) == 0)
        b = &BASES[rules_below(&d->g, sizeof(BASES) / sizeof(*BASES))];
    if (b->kind == SCHEMA_I64 || b >= BASES + 8 || (!bits && b->size == 8))
        rules_say(d, "begins with '%s' and not with the integer it is",
            b->name);
    else if (bits && b->least)
        rules_say(d, "begins with '%s', and a bitmask is an unsigned "
            "integer", b->name);
    rules_put(d, b->name);
    return (b);
}

/* The least or the most of the integer, 1 past them, or a small one. */
static int64_t draw_value(schema_draft_t *d, const base_t *b)
{
    const uint32_t which = rules_below(&d->g, 24);
    bool below = false;
    uint64_t v = rules_below(&d->g, 9);
    bool fits = true;

    if (which == 0 || which == 1) {
        v = which ? b->most : (uint64_t)b->least;
        below = !which && b->least;
    } else if (which == 2 && b->most < UINT64_MAX) {
        v = b->most + 1;
        fits = false;
    } else if (which == 3) {
        v = (uint64_t)b->least - 1;
        below = true;
        fits = false;
    } else if (which < 8 && b->least) {
        v = 0 - (v + 1);
        below = true;
    }
    rules_put_number(d, v, below);
    if (which == 23) {
        d->count--;
        rules_put(d, "RED");
        fits = false;
    }
    if (!fits)
        rules_say(d, "gives a constant the value '%s', which the integer it "
            "is cannot hold", d->word[d->count - 1]);
    return ((int64_t)v);
}

/* The value of a constant, or the one after the last, from 0. */
static int64_t draw_constant(schema_draft_t *d, const base_t *b, bool bits,
    uint32_t i)
{
    const char *next = i + 1 < d->fields ? "," : "}";
    const bool stated = bits ? rules_below(&d->g, 40) != 0
        : rules_below(&d->g, 2) != 0;
    int64_t v = i ? d->value[i - 1] + 1 : 0;

    if (stated) {
        rules_put(d, "=");
        return (draw_value(d, b));
    }
    if (bits)
        rules_say(d, "says '%s' where a bit's value belongs: a bitmask "
            "states every one", next);
    if (v > 0 && (uint64_t)v > b->most)
        rules_say(d, "counts up to a constant before '%s' that the integer "
            "it is cannot hold", next);
    return (v);
}

void rules_draw_constants(schema_draft_t *d)
{
    const bool bits = d->kind == BRIDGE_BITMASK;
    const base_t *b = draw_base(d, bits);
    char name[RULES_WORD];

    d->base = b->kind;
    d->size = b->size;
    d->align = b->size;
    d->fields = rules_below(&d->g, 24) ? 1 + rules_below(&d->g, 5) : 0;
    rules_put(d, "{");
    for (uint32_t i = 0; i < d->fields; i++) {
        snprintf(d->f[i].name, sizeof(d->f[i].name), "%s",
            rules_draw_name(d, name, i));
        rules_put(d, name);
        rules_check_name(d, name, "says '%s' where a constant's name "
            "belongs");
        d->value[i] = draw_constant(d, b, bits, i);
        if (i + 1 < d->fields)
            rules_put(d, ",");
    }
    rules_put(d, "}");
    if (!d->fields)
        rules_say(d, "has no constant");
    rules_check_twice(d);
}

static schema_want_t *find_field(schema_draft_t *d, const char *name)
{
    for (uint32_t i = 0; i < d->fields; i++)
        if (!strcmp(d->f[i].name, name))
            return (&d->f[i]);
    return (nullptr);
}

/* An old name is new, or a name of a field now, or an old one of a field. */
static void draw_old(schema_draft_t *d, schema_want_t *f)
{
    const uint32_t which = rules_below(&d->g, 16);
    char name[RULES_WORD];

    snprintf(name, sizeof(name), "o%u", d->olds);
    if (which == 0)
        snprintf(name, sizeof(name), "%s", d->f[0].name);
    else if (which == 1 && d->olds)
        snprintf(name, sizeof(name), "o0");
    rules_put(d, name);
    if (which == 0)
        rules_say(d, "names '%s' as an old name, and a field has that name "
            "now", name);
    else if (which == 1 && d->olds)
        rules_say(d, "names 'o0' as the old name of two fields");
    snprintf(f->was[f->was_count++], RULES_WORD, "%s", name);
    d->olds++;
}

/* was { name old old ; ... }, for 1 struct of 3 */
void rules_draw_olds(schema_draft_t *d)
{
    schema_want_t *f;
    uint32_t n;

    if (!d->fields || rules_below(&d->g, 3))
        return;
    d->was_at = d->count;
    rules_put(d, "was");
    rules_put(d, "{");
    for (uint32_t i = 0; i < d->fields; i++) {
        f = find_field(d, d->f[i].name);
        n = rules_below(&d->g, 3);
        if (f->was_count || !n)
            continue;
        if (rules_below(&d->g, 24) == 0) {
            rules_put(d, "zz");
            rules_say(d, "renames 'zz', which is no field");
        } else
            rules_put(d, f->name);
        if (rules_below(&d->g, 24) == 0)
            rules_say(d, "says ';' where an old name belongs");
        else
            for (uint32_t k = 0; k < n; k++)
                draw_old(d, f);
        rules_put(d, ";");
    }
    rules_put(d, "}");
}
