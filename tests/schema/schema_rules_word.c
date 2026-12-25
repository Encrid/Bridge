/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "schema_rules.h"

uint32_t rules_below(schema_rng_t *g, uint32_t n)
{
    uint64_t x;

    g->state += 0x9e3779b97f4a7c15ull;
    x = g->state;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return ((uint32_t)((x ^ (x >> 31)) % n));
}

void rules_put(schema_draft_t *d, const char *word)
{
    if (d->count < RULES_WORDS)
        snprintf(d->word[d->count++], RULES_WORD, "%s", word);
}

/* Keeps the first refusal, as the reading stops there. */
void rules_say(schema_draft_t *d, const char *format, ...)
{
    va_list args;

    if (d->why[0])
        return;
    va_start(args, format);
    vsnprintf(d->why, sizeof(d->why), format, args);
    va_end(args);
}

/* A number is decimal, hexadecimal after 0x, or octal after 0. */
void rules_put_number(schema_draft_t *d, uint64_t value, bool below)
{
    static const char *const SIGN[2] = { "", "-" };
    const uint64_t size = below ? 0 - value : value;
    char word[40];

    switch (rules_below(&d->g, 4)) {
        case 0:
            snprintf(word, sizeof(word), "%s0x%" PRIx64, SIGN[below], size);
            break;
        case 1:
            snprintf(word, sizeof(word), "%s0%" PRIo64, SIGN[below], size);
            break;
        default:
            snprintf(word, sizeof(word), "%s%" PRIu64, SIGN[below], size);
            break;
    }
    rules_put(d, word);
}

/*
** Mostly f0, f1 and on. Else a word of the grammar, the name of another
** one, a name of 63 characters, one of more, or a word that is no name.
*/
const char *rules_draw_name(schema_draft_t *d, char *out, uint32_t i)
{
    static const char *const WORDS[6] = { "was", "head", "struct", "items",
        "int32_t", "_" };
    const uint32_t which = rules_below(&d->g, 48);
    uint32_t len = 0;

    snprintf(out, RULES_WORD, "f%u", i);
    if (which < 3)
        snprintf(out, RULES_WORD, "%s", WORDS[rules_below(&d->g, 6)]);
    else if (which == 3)
        snprintf(out, RULES_WORD, "f0");
    else if (which == 4)
        snprintf(out, RULES_WORD, "9x");
    else if (which < 8)
        len = which < 7 ? 63 : 64 + rules_below(&d->g, 20);
    if (len) {
        memset(out, 'n', len);
        out[len] = '\0';
        out[len - 1] = (char)('a' + i);
    }
    return (out);
}

static bool is_name(const char *name)
{
    return (strlen(name) <= 63 && (name[0] < '0' || name[0] > '9'));
}

/* A refusal at the type of a field names the field, or ? if it cannot. */
const char *rules_shown(const char *name)
{
    return (is_name(name) ? name : "?");
}

void rules_check_name(schema_draft_t *d, const char *name,
    const char *format)
{
    char word[64];

    snprintf(word, sizeof(word), "%.63s", name);
    if (!is_name(name))
        rules_say(d, format, word);
}

/* The first name in the order of the bytes that 2 items have is refused. */
void rules_check_twice(schema_draft_t *d)
{
    const char *twice = nullptr;

    for (uint32_t i = 0; i < d->fields; i++)
        for (uint32_t k = 0; k < i; k++)
            if (!strcmp(d->f[i].name, d->f[k].name)
                && (!twice || strcmp(d->f[i].name, twice) < 0))
                twice = d->f[i].name;
    if (twice)
        rules_say(d, "names '%s' twice", twice);
}

void rules_check_type(schema_draft_t *d, const schema_type_row_t *t,
    const char *field)
{
    const uint32_t a = t->align;

    if (!t->size)
        rules_say(d, "says '%s', a type of 0 bytes, at field '%s'", t->name,
            field);
    else if (a != 1 && a != 2 && a != 4 && a != 8)
        rules_say(d, "says '%s', a type whose alignment %u is no power of 2 "
            "from 1 to 8, at field '%s'", t->name, a, field);
    else if (t->size % a)
        rules_say(d, "says '%s', a type of %u bytes, which is no multiple of "
            "its alignment %u, at field '%s'", t->name, t->size, a, field);
}
