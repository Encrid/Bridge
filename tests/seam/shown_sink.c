/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static bool heard;

static void write_all(host_t *h)
{
    uint64_t id = 0;

    printf("written: spawn %d at %d in %d alloc %lld write %d relay "
        "%lld\n", bridge_spawn(h->w, "shown:shown@0.1.0", &id, 1),
        bridge_spawn_at(h->w, &id, 1), bridge_spawn_in(h->w, 0, &id, 1),
        (long long)bridge_alloc(h->w, "shown:shown@0.1.0", "a", 1),
        bridge_write(h->w, "shown:shown@0.1.0", nullptr, 0),
        (long long)bridge_relay(h->w, &(bridge_relay_t){}));
    printf("listed: systems %d terms %d after %d trace %d match %d switch "
        "%d on %d apply %d seed %d\n",
        bridge_list_systems(h->w, nullptr, 0),
        bridge_system_terms(h->w, 0, nullptr, 0),
        bridge_system_after(h->w, 0, nullptr, 0),
        bridge_set_trace(h->w, nullptr, nullptr),
        bridge_match(h->w, nullptr, nullptr, 0),
        bridge_set_system(h->w, 0, false), bridge_system_on(h->w, 0),
        bridge_apply_image(h->w, "x", 1), bridge_seed_image(h->w, "x", 1));
}

static void read_all(void *arg)
{
    host_t *h = arg;
    const void *bytes = nullptr;
    bridge_column_t column = {};

    printf("tables %d types %d describe %lld kinds %d",
        bridge_list_tables(h->w, nullptr, 0), bridge_count_types(h->w),
        (long long)bridge_describe(h->w, nullptr, 0,
            (bridge_buffer_t){ nullptr, 0 }),
        bridge_table_types(h->w, 1, nullptr, 0));
    printf(" column %d cells %d text %d messages %d value %d",
        bridge_read_column(h->w, 1, 0, &column),
        bridge_read_cells(h->w, 0, nullptr, 0),
        (int)bridge_read_list(h->w, (bridge_list_ref_t){}, &bytes,
            nullptr), bridge_read_messages(h->w, 0, nullptr, 0),
        bridge_read_value(h->w, 0, 0, (bridge_buffer_t){}));
    printf(" tick %lld changes %d image %lld delta %lld sum %d\n",
        (long long)bridge_read_tick(h->w),
        bridge_read_changes(h->w, 0, nullptr, 0),
        (long long)bridge_take_image(h->w, (bridge_buffer_t){}),
        (long long)bridge_take_delta(h->w, 0, (bridge_buffer_t){}),
        bridge_checksum(h->w, &(uint64_t){ 0 }));
    write_all(h);
}

static void hear_and_read(void *ud, const bridge_record_t *r)
{
    host_t *h = ud;
    host_thread_t t = { read_all, h, nullptr };

    host_print_record(nullptr, r);
    if (heard)
        return;
    heard = true;
    printf("from the sink: ");
    read_all(h);
    printf("from another thread: ");
    fflush(stdout);
    host_thread_start(&t);
    host_thread_join(&t);
}

static void read_wrong(host_t *h)
{
    bridge_table_row_t rows[4];
    const void *bytes = nullptr;
    int n = bridge_list_tables(h->w, rows, 4);

    printf("null sum %d apply %d seed %d\n",
        bridge_checksum(h->w, nullptr), bridge_apply_image(h->w, nullptr, 0),
        bridge_seed_image(h->w, nullptr, 0));
    printf("null column %d, null bytes %d, no such type %d of %d\n",
        bridge_read_column(h->w, n > 0 ? rows[0].table : 1, 0, nullptr),
        (int)bridge_read_list(h->w, (bridge_list_ref_t){}, nullptr, nullptr),
        (int)bridge_read_list(h->w, (bridge_list_ref_t){ 0, UINT32_MAX, 0 },
            &bytes, nullptr), n);
}

void test_shown_sink(host_t *h)
{
    bridge_artifact_t a;

    heard = false;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.track_changes = BRIDGE_TRUE;
    h->sink = hear_and_read;
    h->ud = h;
    if (host_open(h))
        return;
    host_state_guarded(&a, "shown:shown@0.1.0", "shown");
    a.cfg.spawns = 8;
    a.cfg.persistent = 256;
    host_load(h, &a);
    read_wrong(h);
    if (bridge_run_phase(h->w, "nowhere"))
        printf("the phase is refused\n");
    host_close(h);
}
