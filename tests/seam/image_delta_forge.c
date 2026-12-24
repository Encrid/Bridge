/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static uint8_t *find_section(uint8_t *at, uint32_t k)
{
    uint8_t *head = at + 56;
    uint64_t len;

    for (uint32_t i = 1; i < k; i++) {
        memcpy(&len, head + 8, 8);
        head += 16u + ((len + 7u) & ~7ull);
    }
    return (head + 16);
}

static uint32_t pad_value = 1;
static uint32_t forge_seed = 1;
static uint32_t forge_since;

/*
** The forged tick goes back from the since of the delta by 0, 1 or 2
** ticks, by the seed. Back by 0 is the edge: a delta taken at its since.
*/
static uint32_t forged_tick(void)
{
    uint32_t back = forge_seed % 3u;

    return (forge_since - (back < forge_since ? back : forge_since));
}

static void put(uint8_t *at, const char *arg, const char *want, uint32_t v)
{
    if (!strcmp(arg, want))
        memcpy(at, &v, 4);
}

static uint8_t *find_column(uint8_t *rows, const char *arg)
{
    uint8_t *e = rows + 8;
    uint32_t v[4];
    uint32_t runs;

    memcpy(v, e, 16);
    if (!strncmp(arg, "whole", 5))
        return (e + 16u + 8ull * v[1]);
    if (strcmp(arg, "part-column") && strcmp(arg, "run-past"))
        return (e);
    memcpy(&runs, e + 16, 4);
    e += 24;
    for (uint32_t i = 0; i < runs; i++) {
        memcpy(v, e, 8);
        e += 8u + 8ull * v[1];
    }
    return (e);
}

static uint8_t *find_share(uint8_t *space)
{
    uint8_t *p = space;
    uint32_t v[2];

    for (int i = 0; i < 2; i++) {
        memcpy(v, p, 4);
        p += 8u + 8ull * v[0];
    }
    memcpy(v, p + 8, 4);
    p += 16u + 8ull * v[0] + 8u;
    memcpy(v, p, 4);
    return (p + 8u + 8u * v[0] + 8u);
}

/*
** States parts of references to a world with none: 1 entry of 0, no run and
** no page. The section grows from 16 bytes to 24.
*/
static int64_t add_refs(uint8_t *at, int64_t len)
{
    static const uint32_t PARTS[6] = { 1, 0, 0, 1, 0, 0 };
    uint8_t *refs = find_section(at, 7);
    uint64_t more = sizeof(PARTS);
    uint64_t all = (uint64_t)len + 8u;

    memmove(refs + 24, refs + 16, (size_t)(at + len - (refs + 16)));
    memcpy(refs, PARTS, sizeof(PARTS));
    memcpy(refs - 8, &more, 8);
    memcpy(at + 24, &all, 8);
    return ((int64_t)all);
}

static int64_t forge(const char *arg, uint8_t *at, int64_t len)
{
    if (!strcmp(arg, "no-refs"))
        return (add_refs(at, len));
    uint8_t *pages = find_section(at, 3);
    uint8_t *rows = find_section(at, 5);
    uint32_t v[6];

    memcpy(&v[4], rows + 8, 4);
    memcpy(&v[5], find_column(rows, arg), 4);
    memcpy(v, rows + 12, 4);
    memcpy(&v[2], pages, 4);
    memcpy(&v[3], pages + 8, 4);
    put(pages, arg, "high", 4096);
    put(pages + 8, arg, "high", 0);
    put(pages + 8, arg, "pages", 1000u + forge_seed);
    put(pages, arg, "page-past", v[2] / 64u * 64u);
    put(pages, arg, "page-extra", v[2] / 64u * 64u);
    put(pages + 8, arg, "page-extra", v[3] - 1u);
    put(pages + 20, arg, "page-pad", pad_value);
    put(find_share(find_section(at, 8)) + 12, arg, "share-head", 1);
    put(find_share(find_section(at, 8)) + 20, arg, "share-range", 1);
    put(find_section(at, 9) + 24, arg, "ids-kept", 100000u + 7919u * forge_seed);
    put(find_section(at, 9) + 36, arg, "ids-pad", pad_value);
    put(find_section(at, 7), arg, "ref-gap", 1000u + forge_seed);
    put(find_section(at, 7) + 12, arg, "ref-form", 2);
    put(rows + 8, arg, "row-order", 0);
    put(rows + 20, arg, "row-kind", 2);
    put(rows + 8, arg, "part-table", 60);
    put(rows + 8, arg, "part-gap", v[4] - 1u);
    put(rows + 12, arg, "part-rows", v[0] + 1u);
    put(rows + 12, arg, "part-sum", v[2] + 1u);
    put(find_column(rows, arg), arg, "part-column", v[5] + 1u);
    put(find_column(rows, arg) + 8, arg, "run-past", v[0]);
    put(rows + 12, arg, "part-many", 0x7fff'ffffu - forge_seed);
    put(find_column(rows, arg), arg, "whole-column", 0xffffu - forge_seed);
    put(find_column(rows, arg), arg, "whole-other", v[5] + 1u);
    put(at + 16, arg, "ticks", forged_tick());
    put(at + 12, arg, "kind", 3);
    put(at + 44, arg, "pad", pad_value);
    put(at + 56, arg, "section-order", 3);
    put(at + 24, arg, "trailing", (uint32_t)len + 8u);
    return (len + 8 * !strcmp(arg, "trailing") - 8 * !strcmp(arg, "truncated")
        - (len - 44) * !strcmp(arg, "short"));
}

static void try_forged(host_t *h, bridge_world_t *server, uint8_t *delta,
    int64_t len)
{
    uint8_t *copy = calloc(1, (size_t)len + 8u);
    int64_t forged;
    uint64_t sum[3] = { 0, 1, 2 };

    if (!copy)
        return;
    memcpy(copy, delta, (size_t)len);
    forged = forge(h->arg, copy, len);
    (void)bridge_checksum(h->w, &sum[0]);
    printf("applied %d\n", bridge_apply_image(h->w, copy, (uint64_t)forged));
    (void)bridge_checksum(h->w, &sum[1]);
    printf("unchanged %s\n", sum[0] == sum[1] ? "yes" : "no");
    printf("then applied %d\n", bridge_apply_image(h->w, delta,
        (uint64_t)len));
    (void)bridge_checksum(h->w, &sum[1]);
    (void)bridge_checksum(server, &sum[2]);
    printf("same sum %s\n", sum[1] == sum[2] ? "yes" : "no");
    free(copy);
}

void test_forge_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since, true, nullptr);
    int64_t len = 0;
    uint8_t *delta = nullptr;

    pad_value = 1;
    forge_seed = 1;
    forge_since = since;
    if (server) {
        if (strncmp(h->arg, "ids-", 4))
            host_run_frames_unsaid(server, 1);
        else
            printf("moved %d\n", test_move_one(h, server));
        if (!strncmp(h->arg, "whole", 5))
            test_apply_own(server);
        delta = test_take_delta(server, since, &len);
    }
    if (delta)
        try_forged(h, server, delta, len);
    free(delta);
    host_close(h);
    h->w = server;
    host_close(h);
}

static const struct {
    const char *arg;
    const char *text;
} FORGES[] = {
    { "ids-kept", "a module of the delta keeps ids that its image does not "
        "hold" },
    { "ids-pad", "a pad byte is not 0" },
    { "ref-gap", "the delta leaves out a reference that its image does not "
        "hold" },
    { "ref-form", "the references of the delta are neither whole nor in "
        "parts" },
    { "no-refs", "the references of the delta are neither whole nor in "
        "parts" },
    { "part-sum", "the tables of the delta hold more rows than its index" },
    { "share-head", "a share of the delta differs from its image" },
    { "share-range", "a share of the delta differs from its image" },
    { "high", "the delta leaves out a page that its image does not hold" },
    { "pages", "the delta holds more pages than its entity index" },
    { "page-extra", "a section holds bytes past its content" },
    { "page-past", "a page of the delta is out of its order or past its "
        "index" },
    { "page-pad", "a pad byte is not 0" },
    { "row-order", "a table of the delta is out of its order" },
    { "row-kind", "a table of the delta is neither whole nor a part" },
    { "part-table", "a part of the delta differs from the table of its "
        "image" },
    { "part-rows", "the join differs from the state that the delta states" },
    { "part-column", "a column of the delta is not a column of its table" },
    { "run-past", "a run of the delta is out of its order or past the rows "
        "of its table" },
    { "part-many", "the tables of the delta hold more rows than its index" },
    { "whole-column", "a column of the delta names no type" },
    { "whole-other", "the join differs from the state that the delta "
        "states" },
    { "ticks", "the delta was not taken after the tick that it starts "
        "from" },
    { "part-gap", "a part of the delta differs from the table of its image" },
    { "kind", "it is another kind of image" },
    { "pad", "a pad byte is not 0" },
    { "section-order", "a section is out of its order" },
    { "trailing", "bytes follow its last section" },
    { "truncated", "its length differs from the length it states" },
    { "short", "it is shorter than its header" }
};

constexpr uint32_t FORGE_KINDS = sizeof(FORGES) / sizeof(*FORGES);
constexpr uint32_t FORGE_SEEDS = 8;

static char heard[512];

static void hear(void *ud, const bridge_record_t *r)
{
    (void)ud;
    if (r->level == BRIDGE_ERR && r->text)
        snprintf(heard, sizeof(heard), "%.*s", (int)r->len, r->text);
}

static const char *judged(host_t *k, bridge_world_t *server, uint8_t *delta,
    int64_t len, bool plain)
{
    uint8_t *copy = calloc(1, (size_t)len + 8u);
    int64_t forged = len;
    uint64_t sum[3] = { 0, 1, 2 };
    const char *wrong = nullptr;

    if (!copy)
        return ("no room for the forged copy");
    memcpy(copy, delta, (size_t)len);
    if (!plain)
        forged = forge(k->arg, copy, len);
    heard[0] = 0;
    (void)bridge_checksum(k->w, &sum[0]);
    if (bridge_apply_image(k->w, copy, (uint64_t)forged) != 1)
        wrong = "the forged delta is not refused";
    (void)bridge_checksum(k->w, &sum[1]);
    if (!wrong && sum[0] != sum[1])
        wrong = "the sum is not kept after a refusal";
    if (!wrong && !heard[0])
        wrong = "the refusal says no text";
    if (!wrong && bridge_apply_image(k->w, delta, (uint64_t)len))
        wrong = "the good delta is refused after a forged one";
    (void)bridge_checksum(k->w, &sum[1]);
    (void)bridge_checksum(server, &sum[2]);
    if (!wrong && sum[1] != sum[2])
        wrong = "the good delta does not give the sum of the server";
    free(copy);
    return (wrong);
}

static uint32_t at_since;

static const char *forged_kind(host_t *h, uint32_t kind, bool plain)
{
    host_t k;
    uint32_t since = 0;
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *delta = nullptr;
    const char *wrong = "no server world";

    host_init(&k, 0, nullptr);
    k.kept = h->kept;
    k.arg = FORGES[kind].arg;
    test_set_shown(&k);
    k.sink = hear;
    server = test_join_drift(&k, &since, true, nullptr);
    if (server) {
        if (strncmp(k.arg, "ids-", 4))
            host_run_frames_unsaid(server, 1);
        else
            (void)test_move_one(&k, server);
        if (!strncmp(k.arg, "whole", 5))
            test_apply_own(server);
        delta = test_take_delta(server, since, &len);
        forge_since = since;
        wrong = delta ? judged(&k, server, delta, len, plain)
            : "no delta";
    }
    if (!wrong && !strstr(heard, FORGES[kind].text))
        wrong = "the refusal does not say the text of its forge";
    at_since += !wrong && !strcmp(k.arg, "ticks")
        && forged_tick() == forge_since;
    free(delta);
    if (k.w)
        (void)bridge_destroy(k.w);
    if (server)
        (void)bridge_destroy(server);
    return (wrong);
}

/*
** Each forge of a delta is refused with the text of its check, the client
** keeps its sum, and the good delta then gives the sum of the server. Each
** seed runs each forge with values of its own: a pad, a count of ids,
** pages, rows and a type, and a tick from the since of the delta back by
** 0 to 2. The run counts the ticks forge at the since itself. The false
** variant applies the good delta in place of the forged one.
*/
void test_forge_table(host_t *h)
{
    bool plain = h->arg && !strcmp(h->arg, "plain");
    uint32_t reached[FORGE_KINDS] = {};
    uint32_t failed = 0;
    uint32_t order[FORGE_KINDS];
    const char *wrong;

    at_since = 0;
    for (uint32_t seed = 1; seed <= FORGE_SEEDS; seed++) {
        for (uint32_t i = 0; i < FORGE_KINDS; i++)
            order[i] = (i * (2u * seed + 1u) + seed) % FORGE_KINDS;
        pad_value = 1u + (seed * 37u) % 255u;
        forge_seed = seed;
        for (uint32_t i = 0; i < FORGE_KINDS; i++) {
            wrong = forged_kind(h, order[i], plain);
            reached[order[i]] += !wrong;
            failed += wrong != nullptr;
            if (wrong)
                printf("forge: seed %u: FAIL: %s, in the forge %s\n", seed,
                    wrong, FORGES[order[i]].arg);
        }
    }
    for (uint32_t i = 0; i < FORGE_KINDS; i++)
        printf("forge: reached %s %u\n", FORGES[i].arg, reached[i]);
    printf("forge: reached ticks at its since %u\n", at_since);
    printf("forge: seeds 1 to %u: %u kinds, %u failed\n", FORGE_SEEDS,
        FORGE_KINDS, failed);
}
