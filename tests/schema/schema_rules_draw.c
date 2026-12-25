/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "schema_rules.h"

/*
** A number at a limit, 1 past it, or a small one: 0 is no length. The word
** is a number, or 1 time in 40 a word that is none.
*/
static uint64_t draw_length(schema_draft_t *d, uint64_t most, bool *number)
{
    static const char *const NONE[4] = { "WORDS", "4u", "-1", "0x" };
    const uint32_t which = rules_below(&d->g, 40);
    uint64_t n = 1 + rules_below(&d->g, 5);

    *number = which != 0;
    if (!*number) {
        rules_put(d, NONE[rules_below(&d->g, 4)]);
        return (0);
    }
    if (which == 1)
        n = 0;
    else if (which < 4)
        n = most;
    else if (which == 4)
        n = most + 1;
    else if (which == 5)
        n = UINT64_MAX;
    rules_put_number(d, n, false);
    return (n);
}

static void refuse_length(schema_draft_t *d, const char *what,
    const char *field)
{
    const char *word = d->word[d->count - 1];

    rules_say(d, "gives '%s' as the %s of field '%s', where a number from 1 "
        "belongs%s", word, what, field, word[0] >= 'A'
        ? ": a constexpr name is no macro" : "");
}

/* struct { bridge_items_t head; T items[N]; } */
static void draw_list(schema_draft_t *d, schema_want_t *f, uint32_t *align)
{
    static const char *const HEAD[6] = { "struct", "{", "bridge_items_t",
        "head", ";", nullptr };
    const schema_type_row_t *t = rules_draw_type(d);
    uint64_t n;
    uint64_t size;
    bool number;

    for (uint32_t i = 0; HEAD[i]; i++)
        rules_put(d, HEAD[i]);
    rules_put(d, t->name);
    if (!t->size && !t->kind)
        rules_say(d, "says '%s' as the type of the items of a list, which is "
            "none of its types", t->name);
    rules_check_type(d, t, rules_shown(f->name));
    if (t->as == SCHEMA_TEXT || t->as >= SCHEMA_REF_KEEP)
        rules_say(d, "says '%s' as the type of the items of a list, which "
            "holds no string, list or reference", t->name);
    rules_put(d, "items");
    rules_put(d, "[");
    n = draw_length(d, RULES_ROOM, &number);
    if (!number || !n)
        refuse_length(d, "room", rules_shown(f->name));
    else if (n > RULES_ROOM)
        rules_say(d, "gives '%s' as the room of field '%s', and a list holds "
            "at most 16777216 items", d->word[d->count - 1],
            rules_shown(f->name));
    rules_put(d, "]");
    rules_put(d, ";");
    rules_put(d, "}");
    size = 8 + (n > RULES_ROOM ? 0 : n) * t->size;
    if (size > RULES_LIST)
        rules_say(d, "is more bytes than can be counted, at field '%s': a "
            "list holds at most 2147483647 bytes", rules_shown(f->name));
    *align = t->align > 4 ? t->align : 4;
    *f = (schema_want_t){ .kind = SCHEMA_LIST, .count = 1, .item = t->as,
        .size = (uint32_t)((size + *align - 1) / *align * *align),
        .room = (uint32_t)n, .item_size = t->size };
}

/* The array of a field after its name, from the place of the field. */
static uint64_t draw_array(schema_draft_t *d, schema_want_t *f, uint64_t at)
{
    const uint64_t most = at > RULES_STRUCT || !f->size ? 0
        : (RULES_STRUCT - at) / f->size;
    uint64_t n;
    bool number;

    rules_put(d, "[");
    if (f->kind == SCHEMA_LIST)
        rules_say(d, "says '[' after a list, which is no array");
    n = draw_length(d, most, &number);
    if (!number || !n)
        refuse_length(d, "length", f->name);
    else if (n > most)
        rules_say(d, "is more bytes than can be counted, at field '%s' of "
            "'%s' items: a struct holds at most 4294967287 bytes", f->name,
            d->word[d->count - 1]);
    rules_put(d, "]");
    f->array = true;
    f->count = (uint32_t)n;
    return (n > most ? 0 : n);
}

static void draw_field(schema_draft_t *d, uint32_t i)
{
    schema_want_t *f = &d->f[i];
    char name[RULES_WORD];
    const schema_type_row_t *t;
    uint32_t align;
    uint64_t at;
    uint64_t n = 1;

    snprintf(f->name, sizeof(f->name), "%s", rules_draw_name(d, name, i));
    if (rules_below(&d->g, 5) == 0) {
        draw_list(d, f, &align);
    } else {
        t = rules_draw_type(d);
        rules_put(d, t->name);
        if (!t->size && !t->kind)
            rules_say(d, "says '%s', which is neither a type a field can be "
                "nor one its namespace has declared", t->name);
        rules_check_type(d, t, rules_shown(name));
        align = t->align ? t->align : 1;
        *f = (schema_want_t){ .kind = t->as, .count = 1, .size = t->size };
    }
    snprintf(f->name, sizeof(f->name), "%s", name);
    rules_put(d, name);
    rules_check_name(d, name, "says '%s' where a field's name belongs");
    if (d->wrong == WRONG_PACKED && f->kind == SCHEMA_STRUCT)
        align = 1;
    at = (d->size + align - 1) / align * align;
    if (rules_below(&d->g, 4) == 0)
        n = draw_array(d, f, at);
    rules_put(d, ";");
    if (at + n * f->size > RULES_STRUCT)
        rules_say(d, "is more bytes than can be counted, at field '%s': a "
            "struct holds at most 4294967287 bytes", name);
    f->offset = (uint32_t)at;
    d->size = at + n * f->size;
    d->align = align > d->align ? align : d->align;
}

void rules_draw_struct(schema_draft_t *d)
{
    d->fields = rules_below(&d->g, 24) ? 1 + rules_below(&d->g, 6) : 0;
    d->align = 1;
    rules_put(d, "{");
    for (uint32_t i = 0; i < d->fields; i++)
        draw_field(d, i);
    rules_put(d, "}");
    if (!d->fields)
        rules_say(d, "has no field");
    d->size = (d->size + d->align - 1) / d->align * d->align;
    if (d->size > RULES_STRUCT + (d->wrong == WRONG_LIMIT ? 8 : 0))
        rules_say(d, "is more bytes than can be counted, with the padding at "
            "its end: a struct holds at most 4294967287 bytes");
    rules_check_twice(d);
}
