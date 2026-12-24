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

int64_t test_section_len(const uint8_t *at, int64_t len, uint32_t head,
    uint32_t k)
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

bool test_same_image(bridge_world_t *a, bridge_world_t *b)
{
    int64_t len[2] = {};
    uint8_t *at[2] = { test_take_whole(a, &len[0]), test_take_whole(b,
        &len[1]) };
    bool same = at[0] && at[1] && len[0] == len[1]
        && !memcmp(at[0], at[1], (size_t)len[0]);

    free(at[0]);
    free(at[1]);
    return (same);
}

int test_move_one(host_t *h, bridge_world_t *server)
{
    static const int32_t far = 1000000;
    uint32_t pos = test_find_type(h, "drift:Pos");
    bridge_table_row_t t = test_find_table(server, pos, 0);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, pos, t.ids ? t.ids[0] : 0,
        &far };

    return (t.ids && !bridge_write(server, DRIFT, &e, 1));
}

static int edit_refs(host_t *h, bridge_world_t *server, int count)
{
    uint32_t link = test_find_type(h, strstr(h->arg, "keep")
        ? "drift:Keep" : "drift:Link");
    bridge_table_row_t t = test_find_table(server, link, 0);
    uint64_t to = 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, link, 0, &to };
    int done = 0;

    for (int i = 0; i < count && t.ids && (uint32_t)i < t.rows; i++) {
        e.id = t.ids[i];
        to = t.ids[((uint32_t)i + 2u) % t.rows];
        done += !bridge_write(server, DRIFT, &e, 1);
    }
    return (done);
}

/*
** Ties a holder to one target by both fields of Tie, so that it has one entry
** for 2 fields, and joins the client to that world. Then writes its Keep.
*/
static int tie_then_keep(host_t *h, bridge_world_t *server, uint32_t *since)
{
    bridge_table_row_t t = test_find_table(server, test_find_type(h,
        "drift:Link"), 0);
    uint64_t id = t.ids && t.rows > 2 ? t.ids[0] : 0;
    uint64_t two[2] = { id ? t.ids[2] : 0, id ? t.ids[2] : 0 };
    uint64_t to = id ? t.ids[1] : 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, test_find_type(h, "drift:Tie"),
        id, two };
    int64_t len = 0;
    uint8_t *at;
    int joined;

    if (!id || bridge_write(server, DRIFT, &e, 1))
        return (0);
    host_run_frames_unsaid(server, 1);
    at = test_take_delta(server, *since, &len);
    joined = at && !bridge_apply_image(h->w, at, (uint64_t)len);
    free(at);
    *since = (uint32_t)bridge_read_tick(server);
    e = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, test_find_type(h, "drift:Keep"),
        id, &to };
    return (joined && !bridge_write(server, DRIFT, &e, 1));
}

void test_ref_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since, true, nullptr);
    uint64_t sum[2] = { 0, 1 };
    int64_t len[2] = {};
    uint8_t *at[2] = {};
    int edited = 0;

    if (server) {
        if (!strcmp(h->arg, "ref-tie"))
            edited = tie_then_keep(h, server, &since);
        else if (strcmp(h->arg, "refs"))
            edited = edit_refs(h, server, strstr(h->arg, "all") ? 750
                : 1);
        host_run_frames_unsaid(server, 1);
        at[0] = test_take_delta(server, since, &len[0]);
        at[1] = test_take_whole(server, &len[1]);
        printf("edited %d, applied %d, ", edited, at[0]
            ? bridge_apply_image(h->w, at[0], (uint64_t)len[0]) : -1);
        (void)bridge_checksum(server, &sum[0]);
        (void)bridge_checksum(h->w, &sum[1]);
        printf("same sum %s, same image %s, the rows hold %lld bytes, the "
            "references hold %lld bytes, %lld in an image\n", sum[0] == sum[1]
            ? "yes" : "no", test_same_image(server, h->w) ? "yes" : "no",
            (long long)test_section_len(at[0], len[0], 56, 5),
            (long long)test_section_len(at[0], len[0], 56, 7),
            (long long)test_section_len(at[1], len[1], 40, 7));
    }
    free(at[0]);
    free(at[1]);
    host_close(h);
    h->w = server;
    host_close(h);
}
