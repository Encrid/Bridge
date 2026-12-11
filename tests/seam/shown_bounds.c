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
