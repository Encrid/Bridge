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

static int64_t forge(const char *arg, uint8_t *at, int64_t len)
{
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
    put(pages + 8, arg, "pages", 1000);
    put(pages, arg, "page-past", v[2] / 64u * 64u);
    put(pages, arg, "page-extra", v[2] / 64u * 64u);
    put(pages + 8, arg, "page-extra", v[3] - 1u);
    put(pages + 20, arg, "page-pad", 1);
    put(find_share(find_section(at, 8)) + 12, arg, "share-head", 1);
    put(find_share(find_section(at, 8)) + 20, arg, "share-range", 1);
    put(find_section(at, 9) + 24, arg, "ids-kept", 100000);
    put(find_section(at, 9) + 36, arg, "ids-pad", 1);
    put(find_section(at, 7), arg, "ref-gap", 1000);
    put(find_section(at, 7) + 12, arg, "ref-form", 2);
    put(rows + 8, arg, "row-order", 0);
    put(rows + 20, arg, "row-kind", 2);
    put(rows + 8, arg, "part-table", 60);
    put(rows + 8, arg, "part-gap", v[4] - 1u);
    put(rows + 12, arg, "part-rows", v[0] + 1u);
    put(rows + 12, arg, "part-sum", v[2] + 1u);
    put(find_column(rows, arg), arg, "part-column", v[5] + 1u);
    put(find_column(rows, arg) + 8, arg, "run-past", v[0]);
    put(rows + 12, arg, "part-many", 0x7fff'ffffu);
    put(find_column(rows, arg), arg, "whole-column", 0xffff);
    put(find_column(rows, arg), arg, "whole-other", v[5] + 1u);
    put(at + 16, arg, "ticks", 0);
    put(at + 12, arg, "kind", 3);
    put(at + 44, arg, "pad", 1);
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
    bridge_world_t *server = test_join_drift(h, &since, true);
    int64_t len = 0;
    uint8_t *delta = nullptr;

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
