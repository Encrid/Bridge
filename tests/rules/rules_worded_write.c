/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_worded.h"

static void add(worded_t *w, enum worded_role role, uint32_t at,
    const char *text)
{
    worded_token_t *k = &w->k[w->n++ % WORDED_TOKENS];

    *k = (worded_token_t){ .role = role, .at = at };
    snprintf(k->text, sizeof(k->text), "%s", text);
}

static void write_list(worded_t *w, uint32_t i)
{
    static const char *const BEFORE[4] = { "{", "bridge_items_t", "head",
        ";" };
    static const char *const AFTER[3] = { "]", ";", "}" };
    const worded_field_t *f = &w->f[i];

    add(w, W_TYPE, i, "struct");
    for (uint32_t k = 0; k < 4; k++)
        add(w, W_FORM, i, BEFORE[k]);
    add(w, W_ITEM, i, WORDED_TYPE[f->type].name);
    add(w, W_FORM, i, "items");
    add(w, W_FORM, i, "[");
    add(w, W_ROOM, i, f->digits);
    for (uint32_t k = 0; k < 3; k++)
        add(w, W_FORM, i, AFTER[k]);
}

static void write_field(worded_t *w, uint32_t i)
{
    const worded_field_t *f = &w->f[i];

    if (f->list)
        write_list(w, i);
    else
        add(w, W_TYPE, i, WORDED_TYPE[f->type].name);
    add(w, W_NAME, i, f->name);
    if (f->array) {
        add(w, W_ENDS, i, "[");
        add(w, W_LENGTH, i, f->digits);
        add(w, W_BRACKET, i, "]");
    }
    add(w, f->list ? W_LIST_ENDS : W_ENDS, i, ";");
}

static void write_struct(worded_t *w)
{
    add(w, W_OPEN, 0, "{");
    for (uint32_t i = 0; i < w->fields; i++)
        write_field(w, i);
    add(w, W_TYPE, 0, "}");
    if (!w->was)
        return;
    add(w, W_WAS, 0, "was");
    add(w, W_WAS_OPEN, 0, "{");
    for (uint32_t i = 0; i < w->fields; i++) {
        if (!w->f[i].old_count)
            continue;
        add(w, W_RENAMED, i, w->f[i].name);
        for (uint32_t k = 0; k < w->f[i].old_count; k++)
            add(w, k ? W_OLDER : W_OLD, i, w->f[i].olds[k]);
        add(w, W_OLDER, i, ";");
    }
    add(w, W_RENAMED, 0, "}");
}

/* A comma can follow the last constant. */
static void write_consts(worded_t *w, bool comma)
{
    add(w, W_BASE, 0, WORDED_TYPE[w->base].name);
    add(w, W_CONSTS, 0, "{");
    for (uint32_t i = 0; i < w->consts; i++) {
        add(w, W_CONSTANT, i, w->c[i].name);
        if (w->c[i].stated) {
            add(w, W_EQUALS, i, "=");
            add(w, W_VALUE, i, w->c[i].digits);
        }
        if (i + 1 < w->consts || comma)
            add(w, W_NEXT, i, ",");
    }
    add(w, comma || !w->consts ? W_CONSTANT : W_NEXT, w->consts ? w->consts
        - 1 : 0, "}");
}

void worded_write(worded_t *w, rules_rng_t *r)
{
    w->n = 0;
    if (w->kind == BRIDGE_STRUCT)
        write_struct(w);
    else
        write_consts(w, w->consts && rules_below(r, 2));
    add(w, W_AFTER, 0, "");
}

static bool is_part(char c)
{
    return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0'
        && c <= '9') || c == '_' || c == '-');
}

/* 2 words that would join into 1 have a space, a tab or a line between. */
void worded_join(worded_t *w, rules_rng_t *r)
{
    static const char *const SPACES[6] = { "", " ", "\t", "\n", "\r",
        " \n\t" };
    const char *next;
    uint32_t len = 0;
    bool joins;

    w->text[0] = '\0';
    for (uint32_t i = 0; i < w->n; i++) {
        next = w->k[i].text;
        joins = len && is_part(w->text[len - 1]) && is_part(next[0]);
        len += (uint32_t)snprintf(w->text + len, sizeof(w->text) - len,
            "%s%s", SPACES[joins ? 1 + rules_below(r, 5) : rules_below(r,
            6)], next);
        if (len >= sizeof(w->text))
            return;
    }
}
