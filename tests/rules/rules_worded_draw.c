/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_worded.h"

/* Those of 1 to WORDED_PLAIN are numbers, and those past WORDED_ITEMS none. */
const worded_type_t WORDED_TYPE[WORDED_TYPES] = {
    { "bool", 1, 1 }, { "char", 1, 1 }, { "int8_t", 1, 1 },
    { "uint8_t", 1, 1 }, { "int16_t", 2, 2 }, { "uint16_t", 2, 2 },
    { "int32_t", 4, 4 }, { "uint32_t", 4, 4 }, { "int64_t", 8, 8 },
    { "uint64_t", 8, 8 }, { "float", 4, 4 }, { "double", 8, 8 },
    { "En", 1, 1 }, { "Bi", 2, 2 }, { "Ne", 8, 4 }, { "Big", 256, 8 },
    { "Odd", 18046081, 1 }, { "bridge_text_t", 8, 4 },
    { "bridge_ref_keep_t", 8, 8 }, { "bridge_ref_clear_t", 8, 8 },
    { "bridge_ref_cascade_t", 8, 8 }
};

/* A name is its letter and its turn, and has 63 bytes at times. */
static void draw_name(char *out, rules_rng_t *r, char letter, uint32_t turn)
{
    int len = snprintf(out, WORDED_WORD, "%s%c%u", rules_below(r, 4) ? ""
        : "_", letter, turn);

    if (rules_below(r, 16))
        return;
    while (len < (int)WORDED_NAME_MOST)
        out[len++] = "aZ_9"[rules_below(r, 4)];
    out[len] = '\0';
}

/* The text of a number: decimal, hexadecimal or octal. */
static void write_number(char *out, rules_rng_t *r, uint64_t v)
{
    static const char *const FORMS[4] = { "%llu", "%llu", "0x%llx",
        "0%llo" };

    snprintf(out, WORDED_WORD, FORMS[rules_below(r, 4)],
        (unsigned long long)v);
}

static void set_count(worded_field_t *f, rules_rng_t *r, uint64_t count)
{
    f->count = count;
    write_number(f->digits, r, count);
}

static void draw_field(worded_t *w, rules_rng_t *r, uint32_t i)
{
    worded_field_t *f = &w->f[i];
    const uint32_t shape = rules_below(r, 4);

    *f = (worded_field_t){ .type = rules_below(r, WORDED_TYPES),
        .array = shape == 1, .list = shape == 2 };
    if (f->list)
        f->type = rules_below(r, WORDED_ITEMS);
    draw_name(f->name, r, 'f', i);
    if (shape == 1 || shape == 2)
        set_count(f, r, 1 + rules_below(r, 9));
    f->old_count = w->was ? rules_below(r, WORDED_OLDS + 1) : 0;
    for (uint32_t k = 0; k < f->old_count; k++)
        snprintf(f->olds[k], WORDED_WORD, "o%u%u", i, k);
}

/* The limits of the integers of WORDED_TYPE from int8_t to uint64_t. */
static uint64_t get_most(uint32_t base)
{
    const uint32_t bits = 8 * WORDED_TYPE[base].size - (base % 2 == 0);

    return (UINT64_MAX >> (64 - bits));
}

static void draw_consts(worded_t *w, rules_rng_t *r)
{
    static const uint32_t MASKS[4] = { 3, 5, 7, 9 };
    worded_const_t *c;

    w->base = w->kind == BRIDGE_ENUM ? 2 + rules_below(r, 6)
        : MASKS[rules_below(r, 4)];
    w->consts = 1 + rules_below(r, WORDED_CONSTS);
    for (uint32_t i = 0; i < w->consts; i++) {
        c = &w->c[i];
        draw_name(c->name, r, 'c', i);
        c->stated = w->kind == BRIDGE_BITMASK || rules_below(r, 2);
        c->value = rules_below(r, 8) ? rules_next(r) & 63
            : get_most(w->base);
        c->low = c->stated && w->base % 2 == 0 && c->value
            && !rules_below(r, 3);
        c->value += c->low && c->value > 63;
        write_number(c->digits + c->low, r, c->value);
        if (c->low)
            c->digits[0] = '-';
    }
}

/*
** A value past a limit of the integer, or past 64 bits, or 1 past them all. One
** below zero can be so low that its opposite in 64 bits is a good value.
*/
static void break_number(worded_t *w, rules_rng_t *r)
{
    worded_const_t *c = &w->c[rules_below(r, w->consts)];
    const uint64_t most = get_most(w->base);
    const uint32_t how = rules_below(r, 3);

    c->stated = true;
    c->low = how == 1;
    c->value = c->low ? (w->base % 2 ? 0 : most + 1) + 1 : most + 1;
    if (c->low && rules_below(r, 2))
        c->value = UINT64_MAX - rules_below(r, 100);
    c->over = how == 2 || (!c->low && !c->value);
    write_number(c->digits + c->low, r, c->value);
    if (c->low)
        c->digits[0] = '-';
    if (c->over)
        snprintf(c->digits, WORDED_WORD, "18446744073709551616");
}

/* The constant after the most counts up past it. */
static void break_counts(worded_t *w, rules_rng_t *r)
{
    w->kind = BRIDGE_ENUM;
    draw_consts(w, r);
    w->consts = 2;
    w->c[0].stated = true;
    w->c[0].low = false;
    w->c[0].value = get_most(w->base);
    write_number(w->c[0].digits, r, w->c[0].value);
    draw_name(w->c[1].name, r, 'c', 1);
    w->c[1].stated = false;
}

/*
** The number of a field is 1 more than 64 bits hold, or it has 70 digits. A
** long name would not fit in a reason with so many.
*/
static void fill_digits(worded_field_t *f, uint32_t how)
{
    if (how)
        f->count = UINT64_MAX;
    if (how == 1)
        snprintf(f->digits, WORDED_WORD, "18446744073709551616");
    if (how < 2)
        return;
    snprintf(f->digits, WORDED_WORD, "%070u", 9);
    f->digits[0] = '1';
    f->name[2] = '\0';
}

/*
** The length of a field takes all the room of the struct that is left, or 1
** item more, or more than 64 bits hold. A field can follow it, and one after
** a struct that is full has a length too. With types of 1 byte alone, the
** struct has the most bytes.
*/
static void break_length(worded_t *w, rules_rng_t *r, uint32_t i,
    uint32_t how)
{
    const bool full = w->breaks == B_LENGTH && w->turn % 8 == 4;
    const bool bytes = full || (!how && rules_below(r, 2));
    worded_field_t *f = &w->f[i];
    const worded_type_t *t;
    uint64_t at = 0;

    for (uint32_t k = 0; bytes && k <= i; k++)
        w->f[k].type = rules_below(r, 4);
    t = &WORDED_TYPE[f->type];
    for (uint32_t k = 0; k < i; k++) {
        w->f[k].array = w->f[k].list = false;
        at = (at + WORDED_TYPE[w->f[k].type].align - 1)
            & ~(uint64_t)(WORDED_TYPE[w->f[k].type].align - 1);
        at += WORDED_TYPE[w->f[k].type].size;
    }
    at = (at + t->align - 1) & ~(uint64_t)(t->align - 1);
    f->array = true;
    f->list = false;
    set_count(f, r, (WORDED_MOST - at) / t->size + (how == 1));
    if (how > 1)
        fill_digits(f, how - 1);
    if (!how && !full && i + 1 < w->fields && rules_below(r, 2)) {
        f[1].array = true;
        f[1].list = false;
        set_count(&f[1], r, 1 + rules_below(r, 9));
    }
}

/*
** The turn gives the length. 1 in 8 fills the struct, and a field follows that
** has no room: one with no length, or one with a length that starts past the
** most bytes.
*/
static void break_turn(worded_t *w, rules_rng_t *r)
{
    const bool full = w->turn % 8 == 4;
    const bool array = w->turn % 16 == 12;
    worded_field_t *next;
    uint32_t i;

    if (full)
        w->fields = 2 + rules_below(r, WORDED_FIELDS - 1);
    i = w->fields - 1 - (full ? 1 : rules_below(r, 2) % w->fields);
    next = &w->f[i + full];
    if (full) {
        next->list = false;
        next->array = array;
        next->type = array ? 4 + rules_below(r, 8) : next->type;
        set_count(next, r, 1 + rules_below(r, 9));
    }
    break_length(w, r, i, w->turn % 4);
}

/* The last field takes all the room, and the struct ends on a multiple of 8. */
static void break_pads(worded_t *w, rules_rng_t *r)
{
    w->fields = 2;
    w->f[0].type = 8 + rules_below(r, 2);
    w->f[1].type = rules_below(r, 8);
    break_length(w, r, 1, 0);
}

/*
** A list has the most items or 1 more, or about the most bytes: 119 items of
** the type Odd take all of them.
*/
static void break_list(worded_t *w, rules_rng_t *r, bool bytes)
{
    worded_field_t *f = &w->f[rules_below(r, w->fields)];
    const bool past = rules_below(r, 2);
    const bool odd = bytes && rules_below(r, 2);

    f->list = true;
    f->array = false;
    f->type = odd ? WORDED_ODD : bytes ? WORDED_BIG : rules_below(r, WORDED_PLAIN);
    set_count(f, r, (odd ? 119 : bytes ? 8388607 : 1 << 24) + past);
    if (!bytes && past)
        fill_digits(f, rules_below(r, 3));
}

static void break_names(worded_t *w, rules_rng_t *r)
{
    uint32_t i;
    uint32_t k;

    if (w->kind != BRIDGE_STRUCT) {
        w->consts = 2 + rules_below(r, 2);
        for (i = 1; i < w->consts; i++)
            w->c[i] = w->c[0];
        snprintf(w->c[w->consts - 1].name, WORDED_WORD, "a");
        snprintf(w->c[0].name, WORDED_WORD, w->consts == 2 ? "a" : "b");
        if (w->consts == 3)
            snprintf(w->c[1].name, WORDED_WORD, "b");
        return;
    }
    w->fields = WORDED_FIELDS;
    i = rules_below(r, WORDED_FIELDS);
    k = (i + 1 + rules_below(r, WORDED_FIELDS - 1)) % WORDED_FIELDS;
    snprintf(w->f[i].name, WORDED_WORD, "%s", w->f[k].name);
}

/*
** An old name is that of a field, or that of another old name. In 1 turn of 2 the
** name of the field is the first one, so the words after it are a good rename.
*/
static void break_old(worded_t *w, rules_rng_t *r, bool now)
{
    worded_field_t *f = &w->f[rules_below(r, w->fields)];
    const uint32_t at = w->turn % 2;

    f->old_count = WORDED_OLDS;
    snprintf(f->olds[!at], WORDED_WORD, "ox");
    snprintf(f->olds[at], WORDED_WORD, "%s", now
        ? w->f[rules_below(r, w->fields)].name : "ox");
}

void worded_draw(worded_t *w, rules_rng_t *r, uint32_t turn)
{
    const uint32_t breaks = turn % B_KINDS;
    const bool old = breaks == B_OLD_NOW || breaks == B_OLD_TWICE;
    const bool body = old || (breaks >= B_LENGTH && breaks <= B_BYTES);

    *w = (worded_t){ .breaks = breaks, .turn = turn / B_KINDS,
        .kind = body ? BRIDGE_STRUCT
        : breaks == B_NUMBER ? BRIDGE_ENUM + rules_below(r, 2)
        : BRIDGE_STRUCT + rules_below(r, 3) };
    w->was = old || rules_below(r, 2);
    w->fields = 1 + rules_below(r, WORDED_FIELDS);
    for (uint32_t i = 0; i < WORDED_FIELDS; i++)
        draw_field(w, r, i);
    draw_consts(w, r);
    if (breaks == B_EMPTY)
        w->fields = w->consts = 0;
    else if (breaks == B_TWICE)
        break_names(w, r);
    else if (breaks == B_LENGTH)
        break_turn(w, r);
    else if (breaks == B_PADS)
        break_pads(w, r);
    else if (breaks == B_ROOM || breaks == B_BYTES)
        break_list(w, r, breaks == B_BYTES);
    else if (breaks == B_NUMBER)
        break_number(w, r);
    else if (breaks == B_COUNTS)
        break_counts(w, r);
    else if (old)
        break_old(w, r, breaks == B_OLD_NOW);
}
