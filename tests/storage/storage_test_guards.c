/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "abi_entry.h"
#include "block.h"
#include "storage_test.h"

/*
** Checks that no call of a host reaches: the room of the marks, the bounds of
** the block, and the entity index in the block. Each one guards memory, so
** this case calls it in a direct way.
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
    return (STORAGE_TEST_DONE);
}
