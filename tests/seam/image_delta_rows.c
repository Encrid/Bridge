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

static bool has_type(const uint32_t *types, int count, uint32_t type)
{
    for (int i = 0; i < count && i < 8; i++)
        if (types[i] == type)
            return (true);
    return (false);
}

bridge_table_row_t test_find_table(bridge_world_t *w, uint32_t type,
    int count)
{
    bridge_table_row_t rows[16];
    uint32_t types[8];
    int tables = bridge_list_tables(w, rows, 16);
    int n;

    for (int i = 0; i < tables && i < 16; i++) {
        n = bridge_table_types(w, rows[i].table, types, 8);
        if ((count == n || (!count && n > 1)) && has_type(types, n, type))
            return (rows[i]);
    }
    return ((bridge_table_row_t){});
}

static int64_t get_rows_len(const uint8_t *at, int64_t len, uint32_t want)
{
    const uint8_t *head = at + 56;
    uint64_t n = 0;

    for (uint32_t k = 1; at && k <= want && head + 16 <= at + len; k++) {
        memcpy(&n, head + 8, 8);
        if (k < want)
            head += 16u + ((n + 7u) & ~7ull);
    }
    return (at ? (int64_t)n : 0);
}

static int edit_rows(host_t *h, bridge_world_t *server, int count)
{
    static const int32_t far = 1000000;
    bool toggle = !strcmp(h->arg, "toggle");
    uint32_t lit = test_find_type(h, "drift:Lit");
    uint32_t pos = test_find_type(h, "drift:Pos");
    bridge_table_row_t t = test_find_table(server, toggle ? lit : pos,
        toggle ? 0 : 1);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, pos, 0, &far };
    int done = 0;

    if (toggle)
        e = (bridge_edit_t){ BRIDGE_EDIT_TOGGLE, lit, 0, nullptr };
    if (!strncmp(h->arg, "destroy", 7))
        e.kind = BRIDGE_EDIT_DESTROY;
    for (int i = 0; i < count && t.ids && (uint32_t)i < t.rows; i++) {
        e.id = t.ids[(t.rows / 2u + (uint32_t)i) % t.rows];
        done += !bridge_write(server, DRIFT, &e, 1);
    }
    return (done);
}

static void say_rows(host_t *h, bridge_world_t *server, uint32_t since,
    const int64_t *v)
{
    int64_t len = 0;
    uint8_t *delta = test_take_delta(server, since, &len);
    uint64_t sum[2] = { 0, 1 };
    int applied = -1;
    int64_t index = get_rows_len(delta, len, 3);

    if (delta)
        applied = bridge_apply_image(h->w, delta, (uint64_t)len);
    len = get_rows_len(delta, len, 5);
    (void)bridge_checksum(server, &sum[0]);
    (void)bridge_checksum(h->w, &sum[1]);
    printf("edited %d, applied %d, same sum %s, the edit adds %lld bytes "
        "to the rows, the index holds %lld bytes\n",
        (int)v[1], applied, sum[0] == sum[1] ? "yes" : "no",
        (long long)(len - v[0]), (long long)index);
    free(delta);
}

void test_apply_own(bridge_world_t *w)
{
    int64_t len = 0;
    uint8_t *image = test_take_whole(w, &len);

    if (image)
        (void)bridge_apply_image(w, image, (uint64_t)len);
    free(image);
}

void test_row_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since, true, nullptr);
    int64_t v[2] = {};
    uint8_t *empty;

    if (server) {
        empty = test_take_delta(server, since, &v[0]);
        v[0] = get_rows_len(empty, v[0], 5);
        free(empty);
        v[1] = edit_rows(h, server, strstr(h->arg, "all") ? 750 : 1);
        say_rows(h, server, since, v);
    }
    host_close(h);
    h->w = server;
    host_close(h);
}
