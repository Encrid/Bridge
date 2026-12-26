/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_worded.h"

/*
** The first limit that the numbers and the names of a text break, in the
** order of its words, or else the size that the text gives.
*/

typedef struct {
    uint64_t size;
    uint32_t align;
} worded_laid_t;

static uint64_t round_up(uint64_t at, uint32_t align)
{
    return ((at + align - 1) / align * align);
}

static bool judge_list(worded_t *w, const worded_field_t *f,
    uint64_t *size, uint32_t *align)
{
    if (f->count > 1 << 24)
        worded_say(w, "gives '$w' as the room of field '$f', and a list "
            "holds at most 16777216 items", f->digits, f->name);
    else if (8 + f->count * *size > INT32_MAX)
        worded_say(w, "is more bytes than can be counted, at field '$f': a "
            "list holds at most 2147483647 bytes", "", f->name);
    *align = *align > 4 ? *align : 4;
    *size = round_up(8 + f->count * *size, *align);
    return (!w->want[0]);
}

static bool judge_field(worded_t *w, const worded_field_t *f,
    worded_laid_t *l)
{
    uint32_t align = WORDED_TYPE[f->type].align;
    uint64_t size = WORDED_TYPE[f->type].size;

    if (f->list && !judge_list(w, f, &size, &align))
        return (false);
    l->size = round_up(l->size, align);
    l->align = align > l->align ? align : l->align;
    if (f->array && (l->size > WORDED_MOST || f->count > (WORDED_MOST
        - l->size) / size)) {
        worded_say(w, "is more bytes than can be counted, at field '$f' of "
            "'$w' items: a struct holds at most 4294967287 bytes",
            f->digits, f->name);
        return (false);
    }
    l->size += size * (f->array ? f->count : 1);
    if (l->size > WORDED_MOST)
        worded_say(w, "is more bytes than can be counted, at field '$f': a "
            "struct holds at most 4294967287 bytes", "", f->name);
    return (!w->want[0]);
}

/* The old names of 1 field come before those of the next one. */
static bool judge_olds(worded_t *w)
{
    const char *seen[WORDED_FIELDS * WORDED_OLDS];
    const char *old;
    uint32_t count = 0;

    for (uint32_t i = 0; w->was && i < w->fields * WORDED_OLDS; i++) {
        if (i % WORDED_OLDS >= w->f[i / WORDED_OLDS].old_count)
            continue;
        old = w->f[i / WORDED_OLDS].olds[i % WORDED_OLDS];
        for (uint32_t k = 0; !w->want[0] && k < w->fields; k++)
            if (!strcmp(w->f[k].name, old))
                worded_say(w, "names '$w' as an old name, and a field has "
                    "that name now", old, "");
        for (uint32_t k = 0; !w->want[0] && k < count; k++)
            if (!strcmp(seen[k], old))
                worded_say(w, "names '$w' as the old name of two fields",
                    old, "");
        seen[count++] = old;
    }
    return (!w->want[0]);
}

/* No trial has 2 pairs of names that are equal. */
static bool judge_names(worded_t *w)
{
    const bool body = w->kind == BRIDGE_STRUCT;
    const uint32_t count = body ? w->fields : w->consts;
    const char *a;

    for (uint32_t i = 0; i < count; i++)
        for (uint32_t k = 0; k < i; k++) {
            a = body ? w->f[i].name : w->c[i].name;
            if (!strcmp(a, body ? w->f[k].name : w->c[k].name))
                worded_say(w, "names '$w' twice", a, "");
        }
    return (!w->want[0]);
}

static bool judge_struct(worded_t *w, worded_laid_t *l)
{
    for (uint32_t i = 0; i < w->fields; i++)
        if (!judge_field(w, &w->f[i], l))
            return (false);
    l->size = round_up(l->size, l->align);
    if (!w->fields)
        worded_say(w, "has no field", "", "");
    else if (l->size > WORDED_MOST)
        worded_say(w, "is more bytes than can be counted, with the padding "
            "at its end: a struct holds at most 4294967287 bytes", "", "");
    return (!w->want[0] && judge_names(w) && judge_olds(w));
}

/* The word after the name of a constant that states no value. */
static const char *get_next(const worded_t *w, uint32_t i)
{
    uint32_t k = 0;

    while (k + 1 < w->n && (w->k[k].role != W_CONSTANT || w->k[k].at != i))
        k++;
    return (w->k[k + 1].text);
}

static bool judge_consts(worded_t *w, worded_laid_t *l)
{
    const uint32_t bits = 8 * WORDED_TYPE[w->base].size - (w->base % 2 == 0);
    const uint64_t most = UINT64_MAX >> (64 - bits);
    worded_const_t *c;
    uint64_t next = 0;

    for (uint32_t i = 0; !w->want[0] && i < w->consts; i++) {
        c = &w->c[i];
        if (c->stated && (c->over || c->value > most + (c->low
            && w->base % 2 == 0) || (c->low && w->base % 2)))
            worded_say(w, "gives a constant the value '$w', which the "
                "integer it is cannot hold", c->digits, "");
        else if (!c->stated && next == most + 1)
            worded_say(w, "counts up to a constant before '$w' that the "
                "integer it is cannot hold", get_next(w, i), "");
        if (c->stated)
            next = c->low ? 0 - c->value : c->value;
        c->last = next == most;
        next++;
    }
    if (!w->consts)
        worded_say(w, "has no constant", "", "");
    *l = (worded_laid_t){ WORDED_TYPE[w->base].size,
        WORDED_TYPE[w->base].size };
    return (!w->want[0] && judge_names(w));
}

/* Gives whether the text is good but for its size. */
bool worded_judge(worded_t *w)
{
    worded_laid_t l = { 0, 1 };
    bool good;

    w->want[0] = '\0';
    good = w->kind == BRIDGE_STRUCT ? judge_struct(w, &l)
        : judge_consts(w, &l);
    if (good)
        snprintf(w->want, sizeof(w->want), "module 'pl:worded@0.1.0' did "
            "not load: type 'pl:C' is 3 bytes aligned to 8 in the module "
            "and %llu aligned to %u by its descriptor",
            (unsigned long long)l.size, l.align);
    return (good);
}
