/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "say.h"
#include "say_rules.h"

/*
** The rule of the records of the library's own: each call hands the sink 1
** record with the text that printf writes, cut to 511 bytes, and with whose
** it is, its level and its barrier. bridge_lacks says what had no memory, and
** nothing for a block. copy_text gives the first bytes of a text and a zero:
** docs/intern/say/say.c.md.
*/
constexpr uint32_t SAY_SEEDS = 64;
constexpr uint32_t SAY_TRIES = 200;
constexpr uint32_t SAY_MOST = 511;
constexpr uint32_t SAY_LONG = 700;

typedef struct {
    bridge_record_t r;
    char text[SAY_LONG + 1];
    uint32_t count;
} say_heard_t;

typedef struct {
    bridge_world_t w;
    say_heard_t heard;
    uint64_t state;
    uint64_t inputs;
    bool lie;
} say_model_t;

static void hear(void *ud, const bridge_record_t *r)
{
    say_heard_t *h = ud;

    h->count++;
    h->r = *r;
    snprintf(h->text, sizeof(h->text), "%.*s", (int)r->len, r->text);
}

static uint32_t draw(say_model_t *x, uint32_t most)
{
    x->state ^= x->state << 13;
    x->state ^= x->state >> 7;
    x->state ^= x->state << 17;
    return ((uint32_t)(x->state % most));
}

/* A text of 0 to 600 bytes, near the cut in 1 of 2. */
static void draw_text(say_model_t *x, char *text)
{
    const uint32_t len = draw(x, 2) ? SAY_MOST - 20 + draw(x, 40)
        : draw(x, 600);

    for (uint32_t i = 0; i < len; i++)
        text[i] = (char)('!' + draw(x, 90));
    text[len] = '\0';
}

/* The digest holds the numbers and the texts that say.c takes. */
static void note(say_model_t *x, uint64_t number, const char *text)
{
    x->inputs = (x->inputs ^ number) * 0x100000001b3ull;
    for (size_t i = 0; text[i]; i++)
        x->inputs = (x->inputs ^ (uint8_t)text[i]) * 0x100000001b3ull;
}

/* The sink got 1 record, with this text, level and names. */
static bool is_told(const say_model_t *x, const char *text, uint8_t level,
    const char *identity, const char *system)
{
    const say_heard_t *h = &x->heard;
    const size_t len = strlen(text) < SAY_MOST ? strlen(text) : SAY_MOST;

    return (h->count == 1 && h->r.len == len && !memcmp(h->text, text, len)
        && h->r.level == level && h->r.identity == identity
        && h->r.system == system && h->r.place == 0
        && h->r.barriers == x->w.barriers + x->lie);
}

static bool try_said(say_model_t *x)
{
    static char identity[] = "game:mod@1.0.0";
    static char name[] = "tick";
    static const uint8_t LEVELS[4] = { BRIDGE_ERR, BRIDGE_WARN, BRIDGE_INFO,
        BRIDGE_DEBUG };
    module_t m = { .identity = identity };
    bridge_system_t s = { .name = name };
    const say_t about = { draw(x, 2) ? &m : nullptr, draw(x, 2) ? &s
        : nullptr, LEVELS[draw(x, 4)] };
    const int number = (int)draw(x, 1 << 20) - (1 << 19);
    char text[SAY_LONG];
    char full[SAY_LONG + 32];

    draw_text(x, text);
    snprintf(full, sizeof(full), "%d is %s", number, text);
    x->heard = (say_heard_t){};
    note(x, x->w.barriers, full);
    if (draw(x, 2)) {
        say_error(&x->w, "%d is %s", number, text);
        return (is_told(x, full, BRIDGE_ERR, nullptr, nullptr));
    }
    note(x, about.level + 256u * (!about.m + 2u * !about.s), "");
    say_about(&x->w, &about, "%d is %s", number, text);
    return (is_told(x, full, about.level, about.m ? identity : nullptr,
        about.s ? name : nullptr));
}

static bool try_lacks(say_model_t *x)
{
    const void *got = draw(x, 2) ? x : nullptr;
    char what[SAY_LONG];
    char full[SAY_LONG + 48];
    int result;

    draw_text(x, what);
    snprintf(full, sizeof(full), "out of memory: there was none for %s",
        what);
    x->heard = (say_heard_t){};
    note(x, got != nullptr, what);
    result = bridge_lacks(&x->w, got, what);
    if (got)
        return (!result && !x->heard.count);
    return (result == 1 && is_told(x, full, BRIDGE_ERR, nullptr, nullptr));
}

static bool try_copy(say_model_t *x)
{
    char text[SAY_LONG];
    char kept[SAY_LONG];
    char *copy;
    size_t n;
    bool ok;

    draw_text(x, text);
    memcpy(kept, text, strlen(text) + 1);
    n = draw(x, (uint32_t)strlen(text) + 1);
    note(x, n, text);
    copy = copy_text(text, n);
    ok = copy && copy != text && !memcmp(copy, kept, n) && !copy[n]
        && !strcmp(text, kept);
    free(copy);
    return (ok);
}

static bool run_seed(say_model_t *x, uint64_t seed)
{
    static bool (*const TRIES[3])(say_model_t *x) = { try_said, try_lacks,
        try_copy };

    for (uint32_t i = 0; i < SAY_TRIES; i++) {
        const uint32_t kind = draw(x, 3);

        x->w.barriers = draw(x, UINT32_MAX);
        if (!TRIES[kind](x)) {
            printf("told: seed %llu: FAIL: try %u of kind %u: %u records, "
                "the last one of level %u: %s\n", (unsigned long long)seed, i,
                kind, x->heard.count, x->heard.r.level, x->heard.text);
            return (false);
        }
    }
    return (true);
}

void say_rules(uint32_t seeds, bool lie)
{
    static uint64_t inputs[SAY_SEEDS];
    static say_model_t x;
    uint32_t failed = 0;

    for (uint32_t i = 0; i < seeds; i++) {
        memset(&x, 0, sizeof(x));
        x.state = (i + 1) * 0x9e3779b97f4a7c15ull;
        x.inputs = 0xcbf29ce484222325ull;
        x.lie = lie;
        x.w.sink = hear;
        x.w.ud = &x.heard;
        failed += !run_seed(&x, i + 1);
        inputs[i % SAY_SEEDS] = x.inputs;
    }
    printf("inputs:");
    for (uint32_t i = 0; i < seeds && i < SAY_SEEDS; i++)
        printf(" %016llx", (unsigned long long)inputs[i]);
    printf("\ntold: seeds 1 to %u: %u passed, %u failed\n", seeds,
        seeds - failed, failed);
}
