/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

uint32_t test_find_type(host_t *h, const char *name)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;
    int count = bridge_count_types(h->w);
    int i = 0;

    while (i < count) {
        if (bridge_describe(h->w, nullptr, (uint32_t)i, (bridge_buffer_t){
            room, sizeof(room) }) > 0 && strlen(name)
            == d->declaration.name_len && !memcmp(name, room
                + d->declaration.name, d->declaration.name_len))
            return ((uint32_t)i);
        i++;
    }
    return (UINT32_MAX);
}

static void say_table(host_t *h, const bridge_table_row_t *t)
{
    uint32_t types[8];
    bridge_column_t pos = {};
    bridge_column_t mark = {};
    bridge_column_t lit = {};
    int n = bridge_table_types(h->w, t->table, types, 8);

    bridge_read_column(h->w, t->table, test_find_type(h, "shown:Pos"), &pos);
    printf("table rows %u ids %s types %d x %d", t->rows, !t->rows ? "none"
        : t->ids[0] ? "set" : "zero", n,
        t->rows ? ((const int32_t *)pos.base)[0] : 0);
    if (bridge_read_column(h->w, t->table, test_find_type(h, "shown:Mark"),
        &mark) == 1)
        printf(" mark base %s stride %u", mark.base ? "set" : "null",
            mark.stride);
    if (bridge_read_column(h->w, t->table, test_find_type(h, "shown:Lit"),
        &lit) == 1)
        printf(" lit bits %llu", (unsigned long long)lit.bits[0]);
    printf("\n");
}

void test_say_tables(host_t *h)
{
    bridge_table_row_t rows[8];
    int n = bridge_list_tables(h->w, rows, 8);

    printf("tables %d\n", n);
    for (int i = 0; i < n && i < 8; i++)
        say_table(h, &rows[i]);
    printf("no such table %d, no such type %d\n",
        bridge_table_types(h->w, 999, nullptr, 0),
        bridge_read_column(h->w, rows[0].table, 999, &(bridge_column_t){}));
}

void test_say_cells(host_t *h)
{
    static const char *const names[3] = { "shown:Near", "shown:Cell",
        "shown:World" };
    bridge_cell_t cells[4];
    int n;

    for (int i = 0; i < 3; i++) {
        n = bridge_read_cells(h->w, test_find_type(h, names[i]), cells, 4);
        printf("%s cells %d", names[i], n);
        if (n > 0)
            printf(" id %s value %d", cells[0].id ? "set" : "zero",
                *(const int32_t *)cells[0].value);
        printf("\n");
    }
    printf("cells of a table type %d\n",
        bridge_read_cells(h->w, test_find_type(h, "shown:Pos"), cells, 4));
}

static void say_row_text(host_t *h, uint64_t id, uint32_t type)
{
    const void *bytes = nullptr;
    int64_t n = bridge_read_list(h->w, (bridge_list_ref_t){ id, type, 0 },
        &bytes, nullptr);

    if (n > 0)
        printf("text %.*s\n", (int)n, (const char *)bytes);
}

void test_say_text(host_t *h)
{
    bridge_table_row_t rows[8];
    bridge_column_t label = {};
    const void *bytes = nullptr;
    uint32_t type = test_find_type(h, "shown:Label");
    int n = bridge_list_tables(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++) {
        if (bridge_read_column(h->w, rows[i].table, type, &label) != 1)
            continue;
        for (uint32_t r = 0; r < rows[i].rows; r++)
            say_row_text(h, rows[i].ids[r], type);
    }
    printf("text of no holder %d\n", (int)bridge_read_list(h->w,
        (bridge_list_ref_t){ 0, type, 0 }, &bytes, nullptr));
}
