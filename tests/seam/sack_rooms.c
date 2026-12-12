/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

/* In tests/modules/sack.c, points follows items: a head and 2 items. */
constexpr uint32_t SACK_POINTS = 16;
constexpr uint32_t SACK_NO_LIST = 4;

static void say_room(host_t *h, uint64_t id, uint32_t type)
{
    const void *items = nullptr;
    uint32_t room = UINT32_MAX;
    int64_t n = bridge_read_list(h->w, (bridge_list_ref_t){ id, type, 0 },
        &items, &room);

    printf("host list %lld in a room of %u, ", (long long)n, room);
    printf("without the room %lld\n", (long long)bridge_read_list(h->w,
        (bridge_list_ref_t){ id, type, 0 }, &items, nullptr));
}

static void say_others(host_t *h, uint64_t id, uint32_t type)
{
    const void *items = nullptr;
    uint32_t room = 0;
    int64_t pack = bridge_read_list(h->w, (bridge_list_ref_t){ 0,
        test_find_type(h, "sack:Pack"), 0 }, &items, &room);

    printf("pack list %lld in a room of %u, ", (long long)pack, room);
    printf("points %lld, ", (long long)bridge_read_list(h->w,
        (bridge_list_ref_t){ id, type, SACK_POINTS }, &items, nullptr));
    printf("a field of no list %lld\n", (long long)bridge_read_list(h->w,
        (bridge_list_ref_t){ id, type, SACK_NO_LIST }, &items, nullptr));
}

void test_say_rooms(host_t *h)
{
    bridge_table_row_t rows[8];
    bridge_column_t column = {};
    uint32_t type = test_find_type(h, "sack:Sack");
    int n = bridge_list_tables(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++) {
        if (bridge_read_column(h->w, rows[i].table, type, &column) != 1)
            continue;
        for (uint32_t r = 0; r < rows[i].rows; r++)
            say_room(h, rows[i].ids[r], type);
        if (rows[i].rows)
            say_others(h, rows[i].ids[0], type);
    }
}
