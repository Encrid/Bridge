/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "storage_test.h"

enum storage_test_end storage_test_host_fat(storage_test_t *t)
{
    static const uint8_t value[4096];
    bridge_artifact_t a = storage_test_state(STOREFAT4K_PATH, 6, 1 << 20,
        1 << 20);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, 0, 0, value };
    int count;

    a.cfg.scratch = 2048;
    if (storage_test_load(t, &a))
        return (STORAGE_TEST_FAILED);
    if (bridge_spawn(t->w, "st:store@0.1.0", &e.id, 1))
        return (STORAGE_TEST_FAILED);
    count = bridge_count_types(t->w);
    for (e.type = 0; e.type < (uint32_t)count; e.type++)
        printf("type %u written %d\n", e.type,
            bridge_write(t->w, "st:store@0.1.0", &e, 1));
    return (STORAGE_TEST_DONE);
}
