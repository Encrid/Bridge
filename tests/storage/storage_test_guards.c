/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "abi.h"
#include "abi_entry.h"
#include "block.h"
#include "schema.h"
#include "storage_test.h"

/* A size and an alignment that no declared type has. */
static bool find_bad(void *ctx, [[maybe_unused]] const char *bare,
    schema_named_t *named)
{
    const uint32_t *laid = ctx;

    *named = (schema_named_t){ .kind = BRIDGE_STRUCT, .size = laid[0],
        .align = laid[1] };
    return (true);
}

/* The reader of a descriptor refuses such a type for a field and for items. */
static void read_bad_types(void)
{
    static const char *const TEXTS[2] = { "{ T f; }",
        "{ struct { bridge_items_t head; T items[2]; } f; }" };
    uint32_t laid[5][2] = { { 0, 1 }, { 16, 16 }, { 6, 4 }, { 8, 0 },
        { 6, 3 } };
    char why[200] = {};
    schema_t out = {};

    for (uint32_t i = 0; i < 10; i++) {
        const schema_source_t source = { BRIDGE_STRUCT, TEXTS[i % 2],
            find_bad, laid[i / 2], why, sizeof(why), false };

        printf("read %d: %s\n", !schema_parse(&source, &out), why);
    }
}

/*
** A backend gives room for the results, and it can hold another value before the
** call: docs/extern/bridge_backend.h.md. The world has no type of this number.
*/
static void describe_none(bridge_world_t *w)
{
    alignas(8) uint8_t priv[64] = {};
    const bridge_lookup_t l = { .struct_size = sizeof(l), .index = UINT32_MAX,
        .out = 8 };
    module_t m = { .w = w, .priv = priv, .scratch = 8, .scratch_len = 56 };
    const uint64_t at[1] = { 8 };
    uint64_t r[1] = { 7 };
    int refused;

    memcpy(priv + at[0], &l, sizeof(l));
    refused = abi_describe(&m, at, r);
    printf("described %d: %llu bytes\n", !refused, (unsigned long long)r[0]);
}

/*
** Checks that no call of a host reaches: the room of the marks, the bounds of
** the block, the entity index in the block, and the size of a type that a
** field names. Each one guards memory, so this case calls it in a direct way.
*/
enum storage_test_end storage_test_call_guards(storage_test_t *t)
{
    uint8_t buf[256] = {};
    bridge_world_t w = { .shared = buf + 100, .shared_len = 100 };
    module_t m = { .queue = buf, .queue_room = sizeof(buf) };
    const change_t ch = {};
    bridge_artifact_t a = storage_test_state(ONE_MORE_PATH, 6, 1 << 20,
        1 << 20);
    const size_t kept = t->w->shared_len;

    printf("offset null %u below %u above %u inside %u\n",
        block_get_offset(&w, nullptr), block_get_offset(&w, buf + 50),
        block_get_offset(&w, buf + 250), block_get_offset(&w, buf + 150));
    printf("queued %d: %s\n", !queue_change(&m, &ch, nullptr), m.why);
    t->w->shared_len = 0;
    printf("loaded %d\n", !bridge_load(t->w, &a));
    t->w->shared_len = kept;
    read_bad_types();
    describe_none(t->w);
    return (STORAGE_TEST_DONE);
}
