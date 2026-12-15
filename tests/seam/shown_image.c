/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static void write_one(host_t *h, bool gone)
{
    static const int32_t pos[2] = { 5, 6 };
    uint64_t id = 0;
    bridge_edit_t e[2] = {
        { BRIDGE_EDIT_ATTACH, test_find_type(h, gone ? "shown:Near"
            : "shown:Pos"), 0, pos },
        { BRIDGE_EDIT_DESTROY, 0, 0, nullptr } };

    (void)bridge_spawn(h->w, ME, &id, 1);
    e[0].id = id;
    e[1].id = id;
    (void)bridge_write(h->w, ME, e, 1);
    if (gone)
        (void)bridge_write(h->w, ME, &e[1], 1);
}

void test_fill_image(host_t *h, int spawns)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.track_changes = BRIDGE_TRUE;
    h->cfg.table_keep = 4;
    if (host_open(h))
        return;
    host_state_guarded(&a, ME, "shown");
    a.cfg.spawns = 8;
    a.cfg.persistent = 256;
    host_load(h, &a);
    test_state_guarded(&a, "chat:first@0.1.0", "chat");
    host_load(h, &a);
    for (int i = 0; i <= spawns; i++)
        write_one(h, i == spawns);
    host_run_frames(h, 1);
}

static void say_two(host_t *h, uint8_t *first, int64_t len, uint64_t sum)
{
    bridge_world_t *was = h->w;
    int64_t other_len = 0;
    uint8_t *other;
    uint64_t other_sum = 0;

    test_fill_image(h, strcmp(h->arg, "other") ? 2 : 3);
    other = test_take_whole(h->w, &other_len);
    (void)bridge_checksum(h->w, &other_sum);
    printf("same bytes %s\n", other && len == other_len && !memcmp(first,
        other, (size_t)len) ? "yes" : "no");
    printf("same sum %s\n", sum == other_sum ? "yes" : "no");
    free(other);
    host_close(h);
    h->w = was;
}

static void say_size(host_t *h, uint8_t *whole, int64_t len)
{
    uint8_t *room = malloc((size_t)len);
    uint64_t room_len = strcmp(h->arg, "short") ? (uint64_t)len
        : (uint64_t)len - 1u;
    int64_t got;
    uint64_t head[5];

    memset(room, 0xab, (size_t)len);
    got = bridge_take_image(h->w, (bridge_buffer_t){ room, room_len });
    printf("asked %s\n", got == len ? "yes" : "no");
    printf("wrote %s\n", room[0] != 0xab ? "yes" : "no");
    memcpy(head, room, sizeof(head));
    if (room[0] != 0xab)
        printf("magic %.8s length %s same %s\n", (const char *)room,
            head[3] == (uint64_t)len ? "yes" : "no",
            !memcmp(room, whole, (size_t)len) ? "yes" : "no");
    free(room);
}

void test_shown_image(host_t *h)
{
    int64_t len = 0;
    uint8_t *whole;
    uint64_t sum = 0;
    uint64_t hash = 1'469'598'103'934'665'603ull;

    test_fill_image(h, 2);
    whole = test_take_whole(h->w, &len);
    if (!strcmp(h->arg, "sum-after-write"))
        (void)bridge_spawn(h->w, ME, &(uint64_t){ 0 }, 1);
    printf("checksum %d\n", bridge_checksum(h->w, &sum));
    for (int64_t i = 40; whole && i < len; i++)
        hash = (hash ^ whole[i]) * 1'099'511'628'211ull;
    printf("sum is the hash of the sections %s\n", hash == sum ? "yes"
        : "no");
    if (!strcmp(h->arg, "same") || !strcmp(h->arg, "other"))
        say_two(h, whole, len, sum);
    if (!strcmp(h->arg, "short") || !strcmp(h->arg, "whole"))
        say_size(h, whole, len);
    free(whole);
    host_close(h);
}
