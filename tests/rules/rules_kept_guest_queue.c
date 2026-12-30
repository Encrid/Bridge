/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** Two worlds have the same history but for 1 value: a system attaches it and
** then attaches the same value in both, before a barrier. An observer then
** attaches a list, and this change waits, so the section of the modules has it.
** It lies in the queue where the value was that differs. So these sections are
** equal only if no byte after the items is one of before. This does not hang on
** the bytes that the heap gives, and not on an address. The section of the heap
** can differ: the block of the value that went stays there for 1 barrier more.
*/
constexpr uint32_t QUEUE_LAYOUT = 4;
constexpr uint32_t QUEUE_ITEMS = 8;
constexpr uint32_t QUEUE_LEFT = 5;
constexpr uint32_t QUEUE_GAP = 2 * QUEUE_LEFT;

/* The section 9 of the page: rules_section counts from 0. */
constexpr uint32_t QUEUE_MODULES = 8;

/* The first seed from one on whose value has so many items. */
static uint32_t find_seed(uint32_t from, uint32_t items)
{
    while (played_count(&PLAYED[QUEUE_LAYOUT], from) != items)
        from++;
    return (from);
}

/* The next one that has another item in each byte of the gap. */
static uint32_t find_other(uint32_t seed)
{
    uint8_t a[PLAYED_ITEMS];
    uint8_t b[PLAYED_ITEMS];
    uint32_t other = seed;
    uint32_t same;

    played_items(a, &PLAYED[QUEUE_LAYOUT], seed);
    do {
        other = find_seed(other + 1, QUEUE_ITEMS);
        played_items(b, &PLAYED[QUEUE_LAYOUT], other);
        same = 0;
        for (uint32_t i = QUEUE_GAP; i < 2 * QUEUE_ITEMS; i++)
            same += a[i] == b[i];
    } while (same);
    return (other);
}

/* Gives the image after the frame in which the change of the list waits. */
static rules_bytes_t run_world(uint32_t first, uint32_t kept,
    rules_try_t *t)
{
    const plan_module_t m = { .identity = "pa:one@0.1.0",
        .file = "planned" };
    const played_layout_t *l = &PLAYED[QUEUE_LAYOUT];
    plan_world_t w = { .wide = true, .roomy = true };
    rules_bytes_t image = {};
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p, "t %u 1 %u %u pa:L %s", 1 + 128 * QUEUE_LAYOUT, l->size,
        l->align, l->desc);
    plan_add(&p, "o %u 0.1.1 - 0,1 -", (uint32_t)BRIDGE_ON_ENTER);
    plan_add(&p, "a 1 0,1");
    plan_add(&p, "c 0 1 %u,0,0,0,%u,0,0,0", (uint32_t)PLAYED_SPAWN,
        (uint32_t)PLAYED_SPAWN);
    plan_add(&p, "c 0 2 %u,1,1,%u,%u,1,1,%u,%u,1,0,0",
        (uint32_t)PLAYED_ATTACH, first, (uint32_t)PLAYED_ATTACH, kept,
        (uint32_t)PLAYED_ATTACH);
    plan_add(&p, "c 2 1 %u,2,1,%u", (uint32_t)PLAYED_ATTACH,
        find_seed(1, QUEUE_LEFT));
    plan_forget();
    if (!plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_run_phase(w.h.w, "update")
        && !bridge_run_phase(w.h.w, "update"))
        image = rules_take(w.h.w, -1);
    if (image.len <= 0)
        (void)kept_fail(t, "no image of a queue: %s", plan_heard.error);
    plan_close(&w);
    return (image);
}

bool kept_guest_queue(rules_try_t *t)
{
    const uint32_t kept = find_seed(1, QUEUE_ITEMS);
    const rules_bytes_t a = run_world(kept, kept, t);
    const rules_bytes_t b = run_world(find_other(kept), kept, t);
    const bool ok = a.len > 0 && b.len > 0 && (rules_same_section(a, b,
        QUEUE_MODULES) || kept_fail(t, "a list in a queue has bytes of the "
        "value that was there before"));

    free(a.at);
    free(b.at);
    return (ok);
}
