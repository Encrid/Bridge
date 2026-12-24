/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

static void say_table_bounds(host_t *h)
{
    bridge_table_row_t rows[8];
    uint32_t types[8];
    int counted = bridge_list_tables(h->w, nullptr, 0);
    int one = bridge_list_tables(h->w, rows, 1);

    printf("counted tables %d, one row %d\n", counted, one);
    printf("counted types %d, one type %d, table 0 %d\n",
        bridge_table_types(h->w, rows[0].table, nullptr, 0),
        bridge_table_types(h->w, rows[0].table, types, 1),
        bridge_table_types(h->w, 0, types, 8));
    printf("column of no such table %d\n", bridge_read_column(h->w, 999,
        test_find_type(h, "shown:Pos"), &(bridge_column_t){}));
}

static void say_cell_bounds(host_t *h)
{
    bridge_cell_t cells[1];
    uint32_t world = test_find_type(h, "shown:World");
    uint32_t near = test_find_type(h, "shown:Near");

    printf("cells of a toggle %d\n",
        bridge_read_cells(h->w, test_find_type(h, "shown:Lit"), cells, 1));
    printf("counted world %d, world into none %d\n",
        bridge_read_cells(h->w, world, nullptr, 0),
        bridge_read_cells(h->w, world, cells, 0));
    printf("counted near %d, near into none %d\n",
        bridge_read_cells(h->w, near, nullptr, 0),
        bridge_read_cells(h->w, near, cells, 0));
}

void test_say_bounds(host_t *h)
{
    say_table_bounds(h);
    say_cell_bounds(h);
}

void test_say_emptied(host_t *h)
{
    bridge_cell_t cells[1];
    int ran = bridge_run_phase(h->w, "update");

    printf("ran %d, tables %d, world cells %d\n", ran,
        bridge_list_tables(h->w, nullptr, 0), bridge_read_cells(h->w,
            test_find_type(h, "shown:World"), cells, 1));
}

static void say_kept_row(host_t *h, const bridge_table_row_t *t)
{
    bridge_column_t pos = {};
    bridge_column_t lit = {};
    int held = bridge_read_column(h->w, t->table, test_find_type(h,
        "shown:Pos"), &pos);
    int lit_held = bridge_read_column(h->w, t->table, test_find_type(h,
        "shown:Lit"), &lit);

    printf("table rows %u kept %u ids %s", t->rows, t->kept,
        t->ids ? "set" : "null");
    if (held == 1)
        printf(" pos rows %u base %s", pos.rows, pos.base ? "set" : "null");
    if (lit_held == 1 && !t->rows && lit.bits && pos.base)
        printf(" lit bits %td bytes before base, word %llu",
            (const uint8_t *)pos.base - (const uint8_t *)lit.bits,
            (unsigned long long)lit.bits[0]);
    printf("\n");
}

void test_say_kept(host_t *h)
{
    bridge_table_row_t rows[8];
    int ran = bridge_run_phase(h->w, "update");
    int n = bridge_list_tables(h->w, rows, 8);

    printf("ran %d, tables %d\n", ran, n);
    for (int i = 0; i < n && i < 8; i++)
        say_kept_row(h, &rows[i]);
}

void test_set_kept(host_t *h)
{
    test_set_shown(h);
    h->cfg.table_keep = 4;
}
