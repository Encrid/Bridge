/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char DRIFT[] = "drift:drift@0.1.0";

static int64_t get_section_len(const uint8_t *at, int64_t len,
    uint32_t head, uint32_t k)
{
    const uint8_t *p = at + head;
    uint64_t n = 0;

    for (uint32_t i = 1; at && i <= k && p + 16 <= at + len; i++) {
        memcpy(&n, p + 8, 8);
        if (i < k)
            p += 16u + ((n + 7u) & ~7ull);
    }
    return (at ? (int64_t)n : 0);
}

static int edit_cells(host_t *h, bridge_world_t *server, int count)
{
    alignas(8) uint8_t v[24] = {};
    const uint32_t head[2] = { 16, 2 };
    bool spot = !strncmp(h->arg, "spot", 4);
    bool bag = !strcmp(h->arg, "bag");
    const int32_t items[2] = { 4, bag ? 8 : 5 };
    bridge_table_row_t t = test_find_table(server, test_find_type(h,
        "drift:Load"), 0);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, test_find_type(h, spot
        ? "drift:Spot" : bag ? "drift:Bag" : "drift:Load"), 0, v };
    bridge_edit_t off = { BRIDGE_EDIT_DETACH, e.type, 0, nullptr };
    int done = 0;

    memcpy(v, spot ? (const void *)items : (const void *)head, spot ? 4
        : sizeof(head));
    memcpy(v + 16, items, spot ? 0 : sizeof(items));
    if (bag)
        return (!bridge_write(server, DRIFT, &off, 1)
            && !bridge_write(server, DRIFT, &e, 1));
    for (int i = 0; i < count && t.ids && (uint32_t)i < t.rows; i++) {
        e.id = t.ids[(t.rows / 2u + (uint32_t)i) % t.rows];
        done += !bridge_write(server, DRIFT, &e, 1);
    }
    return (done);
}

static void say_cells(host_t *h, bridge_world_t *server, uint32_t since,
    const int64_t *v)
{
    int64_t len[5] = {};
    uint8_t *delta = test_take_delta(server, since, &len[0]);
    uint8_t *whole = test_take_whole(server, &len[4]);
    uint64_t sum[2] = { 0, 1 };
    int applied = -1;

    if (delta)
        applied = bridge_apply_image(h->w, delta, (uint64_t)len[0]);
    len[1] = get_section_len(delta, len[0], 56, 8);
    len[0] = get_section_len(delta, len[0], 56, 6);
    len[2] = get_section_len(whole, len[4], 40, 6);
    len[3] = get_section_len(whole, len[4], 40, 8);
    (void)bridge_checksum(server, &sum[0]);
    (void)bridge_checksum(h->w, &sum[1]);
    printf("edited %d, applied %d, same sum %s, the cells hold %lld bytes, "
        "%lld before, %lld in an image; the section 8 %lld, %lld in an "
        "image\n", (int)v[1], applied, sum[0] == sum[1] ? "yes" : "no",
        (long long)len[0], (long long)v[0], (long long)len[2],
        (long long)len[1], (long long)len[3]);
    free(delta);
    free(whole);
}

void test_cell_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since, true);
    int64_t v[2] = {};
    uint8_t *empty;

    if (server) {
        empty = test_take_delta(server, since, &v[0]);
        v[0] = get_section_len(empty, v[0], 56, 6);
        free(empty);
        if (strncmp(h->arg, "stir", 4) && strcmp(h->arg, "shake"))
            v[1] = edit_cells(h, server, strstr(h->arg, "all") ? 750 : 1);
        else
            v[1] = strstr(h->arg, "all") ? 750 : 1;
        if (!strncmp(h->arg, "stir", 4) || !strcmp(h->arg, "shake"))
            host_run_frames_unsaid(server, 1);
        say_cells(h, server, since, v);
    }
    host_close(h);
    h->w = server;
    host_close(h);
}
