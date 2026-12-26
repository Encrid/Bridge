/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_filled.h"

const filled_is_t FILLED_IS[FILLED_KINDS] = {
    { "bool", 1, 1, 0, 0 },
    { "char", 1, 1, INT8_MIN, INT8_MAX },
    { "int8_t", 1, 1, INT8_MIN, INT8_MAX },
    { "uint8_t", 1, 1, 0, UINT8_MAX },
    { "int16_t", 2, 2, INT16_MIN, INT16_MAX },
    { "uint16_t", 2, 2, 0, UINT16_MAX },
    { "int32_t", 4, 4, INT32_MIN, INT32_MAX },
    { "uint32_t", 4, 4, 0, UINT32_MAX },
    { "int64_t", 8, 8, INT64_MIN, INT64_MAX },
    { "uint64_t", 8, 8, 0, INT64_MAX },
    { "float", 4, 4, 0, 0 },
    { "double", 8, 8, 0, 0 },
    { "bridge_text_t", 8, 4, 0, 0 },
    { "E", 0, 0, 0, 0 },
    { "B", 0, 0, 0, 0 },
    { "S", 4, 2, 0, 0 },
    { "bridge_ref_keep_t", 8, 8, 0, 0 },
    { "bridge_ref_clear_t", 8, 8, 0, 0 }
};

uint32_t filled_size(const filled_t *x, enum filled_kind k, uint32_t *align)
{
    if (k == FILLED_ENUM || k == FILLED_MASK)
        k = k == FILLED_ENUM ? x->e.base : x->b.base;
    *align = FILLED_IS[k].align;
    return (FILLED_IS[k].size);
}

/* An enum has values that rise from the least one or near 0. */
static void draw_enum(filled_names_t *e, rules_rng_t *r)
{
    const filled_is_t *is;
    int64_t v;

    e->base = FILLED_I8 + rules_below(r, 6);
    is = &FILLED_IS[e->base];
    v = rules_below(r, 2) ? is->least : (int64_t)rules_below(r, 3);
    e->count = 1 + rules_below(r, FILLED_NAMES);
    for (uint32_t i = 0; i < e->count; i++) {
        snprintf(e->names[i], sizeof(e->names[i]), "K%u", i);
        e->values[i] = i + 1 == e->count && rules_below(r, 2) ? is->most : v;
        v += 1 + rules_below(r, 3);
    }
}

/* A bitmask has constants of 1 bit or more, the highest bit too. */
static void draw_mask(filled_names_t *b, rules_rng_t *r)
{
    static const enum filled_kind BASES[4] = { FILLED_U8, FILLED_U16,
        FILLED_U32, FILLED_U64 };
    const uint32_t bits = 8u << rules_below(r, 4);

    for (uint32_t i = 0; i < 4; i++)
        if (FILLED_IS[BASES[i]].size * 8 == bits)
            b->base = BASES[i];
    b->count = 1 + rules_below(r, FILLED_NAMES);
    for (uint32_t i = 0; i < b->count; i++) {
        snprintf(b->names[i], sizeof(b->names[i]), "M%u", i);
        b->values[i] = (int64_t)(1ull << rules_below(r, bits)
            & (uint64_t)INT64_MAX);
        b->values[i] |= rules_below(r, 3) ? 0 : 1;
    }
}

static void plan_names(plan_t *p, const char *name, uint32_t kind,
    const filled_names_t *n)
{
    const filled_is_t *is = &FILLED_IS[n->base];
    char text[PLAN_LINE];
    int at = snprintf(text, sizeof(text), "%s {", is->name);

    for (uint32_t i = 0; i < n->count; i++)
        at += snprintf(text + at, sizeof(text) - (size_t)at, "%s %s = %lld",
            i ? "," : "", n->names[i], (long long)n->values[i]);
    plan_add(p, "t %u %u %u %u pl:%s %s }", kind, BRIDGE_TABLE, is->size,
        is->align, name, text);
}

/* Lays the fields as C does, and writes the component as the last line. */
static void plan_component(filled_t *x)
{
    char text[PLAN_LINE];
    uint32_t align;
    uint32_t size;
    int at = snprintf(text, sizeof(text), "{ ");

    x->size = 0;
    x->align = 1;
    for (uint32_t i = 0; i < x->count; i++) {
        filled_field_t *f = &x->f[i];

        size = filled_size(x, f->kind, &align);
        f->at = (x->size + align - 1) / align * align;
        x->size = f->at + size * (f->items ? f->items : 1);
        x->align = align > x->align ? align : x->align;
        at += snprintf(text + at, sizeof(text) - (size_t)at, "%s %s",
            FILLED_IS[f->kind].name, f->name);
        if (f->items)
            at += snprintf(text + at, sizeof(text) - (size_t)at, "[%u]",
                f->items);
        at += snprintf(text + at, sizeof(text) - (size_t)at, "; ");
    }
    x->size = (x->size + x->align - 1) / x->align * x->align;
    plan_add(&x->plan, "t %u %u %u %u pl:C %s}", BRIDGE_STRUCT,
        BRIDGE_SINGLETON, x->size, x->align, text);
}

/* The settings of the plan itself fill a field too, at a random place. */
void filled_draw(filled_t *x, rules_rng_t *r)
{
    const uint32_t count = 1 + rules_below(r, FILLED_FIELDS);
    const uint32_t plan = rules_below(r, count + 1);

    *x = (filled_t){};
    draw_enum(&x->e, r);
    draw_mask(&x->b, r);
    plan_names(&x->plan, "E", BRIDGE_ENUM, &x->e);
    plan_names(&x->plan, "B", BRIDGE_BITMASK, &x->b);
    plan_add(&x->plan, "t %u %u 4 2 pl:S { int16_t a; char b; }",
        BRIDGE_STRUCT, BRIDGE_TABLE);
    for (uint32_t i = 0; i <= count; i++) {
        filled_field_t *f = &x->f[x->count++];

        *f = (filled_field_t){ .kind = rules_below(r, FILLED_KINDS) };
        snprintf(f->name, sizeof(f->name), "f%u", i);
        if (rules_below(r, 3) == 0)
            f->items = 1 + rules_below(r, f->kind == FILLED_CHAR
                ? FILLED_LONG - 4 : FILLED_ITEMS);
        if (i == plan)
            *f = (filled_field_t){ .name = "plan", .kind = FILLED_TEXT,
                .items = 4 };
    }
    plan_component(x);
}
