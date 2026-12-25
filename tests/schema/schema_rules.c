/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "schema_rules.h"
#include "sweep.h"

static const char *const WORDS[WRONGS] = { "", "packed", "limit", "word",
    "refused" };

enum reach { TAKEN, REFUSED, CUT, WRONG, ROOMLESS, REACHES };

static const char *const REACHED[REACHES] = { "a type that is taken",
    "a type past a limit", "a text that ends early", "a wrong word",
    "a refused room" };

static uint32_t reached[REACHES];

static bool is_word(char c)
{
    return (c == '_' || c == '-' || (c >= '0' && c <= '9')
        || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'));
}

/* The first count words with random white space, and extra at a place. */
static void write_text(schema_draft_t *d, uint32_t count, uint32_t extra)
{
    static const char SPACES[4] = { ' ', '\n', '\t', '\r' };
    size_t at = 0;
    uint32_t n;

    for (uint32_t i = 0; i < count + (extra <= count); i++) {
        const char *word = i == extra ? "?" : d->word[i - (i > extra)];

        n = rules_below(&d->g, 3);
        if (at && !n && is_word(d->text[at - 1]) && is_word(word[0]))
            n = 1;
        while (n--)
            d->text[at++] = SPACES[rules_below(&d->g, 4)];
        at += (size_t)snprintf(d->text + at, RULES_TEXT - at, "%s", word);
    }
    d->text[at] = '\0';
}

static int parse(const schema_draft_t *d, schema_t *s, char *why, size_t room)
{
    const schema_source_t source = { d->kind, d->text, rules_find_type,
        nullptr, why, room };

    why[0] = '\0';
    return (schema_parse(&source, s));
}

static bool fail(const schema_draft_t *d, const char *what, const char *why)
{
    printf("model: FAIL: %s: \"%.400s\" gives \"%s\", and the model "
        "\"%s\"\n", what, d->text, why, d->why);
    return (false);
}

static bool same_field(const schema_want_t *f, const schema_field_t *g)
{
    bool same = !strcmp(f->name, g->name) && f->offset == g->offset
        && f->count == g->count && f->kind == g->kind
        && f->array == g->array && f->size == g->size;

    if (f->kind == SCHEMA_LIST)
        same = same && f->room == g->room && f->item == g->item
            && f->item_size == g->item_size;
    for (uint32_t k = 0; k < f->was_count; k++)
        same = same && schema_was(g, f->was[k]);
    return (same && (f->was_count || !g->was));
}

static bool same_type(const schema_draft_t *d, const schema_t *s)
{
    const uint32_t count = d->kind == BRIDGE_STRUCT ? s->field_count
        : s->constant_count;

    if (count != d->fields || s->size != d->size || s->align != d->align
        || (d->kind != BRIDGE_STRUCT && s->base != d->base))
        return (false);
    for (uint32_t i = 0; i < count; i++)
        if (d->kind == BRIDGE_STRUCT ? !same_field(&d->f[i], &s->fields[i])
            : strcmp(d->f[i].name, s->constants[i].name)
            || d->value[i] != s->constants[i].value)
            return (false);
    return (true);
}

/* The text that ends early, or has a word of no type, is refused there. */
static bool check_wrong(schema_draft_t *d)
{
    const bool cut = rules_below(&d->g, 2) != 0;
    const uint32_t at = rules_below(&d->g, d->count + !cut);
    const char *want = cut ? "the end of it" : "'?'";
    schema_t s;
    char why[512];

    if (cut && at == d->was_at)
        return (true);
    write_text(d, cut ? at : d->count, cut ? UINT32_MAX : at);
    reached[cut ? CUT : WRONG]++;
    if (d->wrong == WRONG_WORD)
        want = "'!'";
    if (parse(d, &s, why, sizeof(why)) && strstr(why, want))
        return (true);
    schema_free(&s);
    return (fail(d, want, why));
}

/* Refuses 1 call of the memory. A text that makes fewer is taken. */
static bool check_room(schema_draft_t *d)
{
    static const char *const CALLS[3] = { "calloc", "malloc", "realloc" };
    const uint32_t makes[3] = { 1, d->fields + 1, d->olds };
    const uint32_t call = rules_below(&d->g, 3);
    const uint32_t at = 1 + rules_below(&d->g, makes[call] + 1);
    const bool want = at <= makes[call] && d->wrong != WRONG_REFUSED;
    schema_t s;
    char why[512];
    int refused;

    write_text(d, d->count, UINT32_MAX);
    sweep_refuse(CALLS[call], at);
    refused = parse(d, &s, why, sizeof(why));
    sweep_refuse(CALLS[call], 0);
    schema_free(&s);
    reached[ROOMLESS] += want;
    if (want == (refused != 0) && (!refused || strstr(why, "ran out of "
        "memory at '")))
        return (true);
    printf("model: call %u of %s was refused\n", at, CALLS[call]);
    return (fail(d, "a refused room", why));
}

bool rules_check_draft(schema_draft_t *d)
{
    schema_t s;
    char why[512];
    int refused;
    bool ok;

    write_text(d, d->count, UINT32_MAX);
    refused = parse(d, &s, why, sizeof(why));
    reached[d->why[0] ? REFUSED : TAKEN]++;
    if (d->why[0])
        ok = refused && !strcmp(why, d->why);
    else
        ok = !refused && same_type(d, &s);
    schema_free(&s);
    if (!ok)
        return (fail(d, "a type", why));
    return (d->why[0] || (check_wrong(d) && check_room(d)));
}

static bool run_seed(uint64_t seed, schema_wrong_t wrong)
{
    static schema_draft_t d;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 32; i++) {
        d.count = 0;
        d.olds = 0;
        d.size = 0;
        d.why[0] = '\0';
        d.was_at = UINT32_MAX;
        memset(d.f, 0, sizeof(d.f));
        d.g.state = seed * 0x2545f4914f6cdd1dull + i;
        d.wrong = wrong;
        d.kind = (enum bridge_kind)(BRIDGE_STRUCT + rules_below(&d.g, 5));
        if (d.kind > BRIDGE_BITMASK)
            d.kind = BRIDGE_STRUCT;
        if (d.kind == BRIDGE_STRUCT) {
            rules_draw_struct(&d);
            rules_draw_olds(&d);
        } else
            rules_draw_constants(&d);
        ok = rules_check_draft(&d);
    }
    if (!ok)
        printf("model: seed %llu: FAIL\n", (unsigned long long)seed);
    return (ok);
}

/* model --seeds <count> --from <seed> <what is wrong> */
void schema_rules(char **words, int count)
{
    uint64_t from = 1;
    uint64_t seeds = 8;
    unsigned failed = 0;
    uint32_t wrong = WRONG_NOTHING;

    for (int i = 1; i < count; i++) {
        if (!strcmp(words[i], "--seeds") && i + 1 < count)
            seeds = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--from") && i + 1 < count)
            from = strtoull(words[++i], nullptr, 10);
        else
            for (uint32_t k = 1; k < WRONGS; k++)
                wrong = strcmp(words[i], WORDS[k]) ? wrong : k;
    }
    memset(reached, 0, sizeof(reached));
    for (uint64_t s = 0; s < seeds; s++)
        failed += !run_seed(from + s, (schema_wrong_t)wrong);
    for (uint32_t k = 0; k < REACHES; k++)
        printf("model: reached %s %u\n", REACHED[k], reached[k]);
    printf("model: seeds %llu to %llu: %llu passed, %u failed\n",
        (unsigned long long)from, (unsigned long long)(from + seeds - 1),
        (unsigned long long)(seeds - failed), failed);
}
