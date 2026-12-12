/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

static const storage_test_edit_t EDITS[] = {
    { "spawn", BRIDGE_EDIT_ATTACH, "mark:A", 0 },
    { "spawn", BRIDGE_EDIT_ATTACH, "mark:T", 0 },
    { "spawn", BRIDGE_EDIT_ATTACH, "mark:A", 1 },
    { "spawn", BRIDGE_EDIT_ATTACH, "mark:B", 1 },
    { "spawn", BRIDGE_EDIT_ATTACH, "mark:T", 1 },
    { "poke1", BRIDGE_EDIT_ATTACH, "mark:A", 1 },
    { "give0", BRIDGE_EDIT_ATTACH, "mark:B", 0 },
    { "drop1", BRIDGE_EDIT_DETACH, "mark:B", 1 },
    { "kill1", BRIDGE_EDIT_DESTROY, nullptr, 1 },
    { "kill0", BRIDGE_EDIT_DESTROY, nullptr, 0 },
    { "tagz", BRIDGE_EDIT_ATTACH, "mark:Z", 1 },
    { "killall", BRIDGE_EDIT_DESTROY, nullptr, 0 },
    { "killall", BRIDGE_EDIT_DESTROY, nullptr, 1 },
    { "dropt", BRIDGE_EDIT_DETACH, "mark:T", 0 },
    { "dropt", BRIDGE_EDIT_DETACH, "mark:T", 1 },
    { "hostoff", BRIDGE_EDIT_TOGGLE, "mark:T", 0 },
    { "hostnone", BRIDGE_EDIT_TOGGLE, "mark:T", 2 }
};

static uint64_t script_ids[3];

static uint32_t find_type(bridge_world_t *w, const char *name)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;
    int count = bridge_count_types(w);

    for (int i = 0; name && i < count; i++) {
        if (bridge_describe(w, nullptr, (uint32_t)i, (bridge_buffer_t){
            room, sizeof(room) }) > 0 && strlen(name)
            == d->declaration.name_len && !memcmp(name, room
                + d->declaration.name, d->declaration.name_len))
            return ((uint32_t)i);
    }
    return (0);
}

static uint32_t gather(bridge_world_t *w, const char *step,
    bridge_edit_t *out)
{
    static const bool off = false;
    uint32_t n = 0;

    for (size_t i = 0; i < sizeof(EDITS) / sizeof(*EDITS); i++) {
        if (strcmp(EDITS[i].step, step))
            continue;
        out[n] = (bridge_edit_t){ EDITS[i].kind, find_type(w, EDITS[i].type),
            script_ids[EDITS[i].entity], nullptr };
        if (EDITS[i].kind == BRIDGE_EDIT_TOGGLE)
            out[n].value = &off;
        n++;
    }
    return (n);
}

bool storage_test_script_host(storage_test_t *t, const char *step)
{
    bridge_edit_t edits[8];
    uint32_t n = gather(t->w, step, edits);

    if (!n)
        return (false);
    if (!strcmp(step, "spawn") && bridge_spawn(t->w, STORAGE_TEST_MARKS,
        script_ids, 3))
        printf("%s: no ids\n", step);
    n = gather(t->w, step, edits);
    printf("%s: wrote %d\n", step,
        bridge_write(t->w, STORAGE_TEST_MARKS, edits, n));
    return (true);
}
