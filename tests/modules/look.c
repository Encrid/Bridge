/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "look.h"
#include "note.h"

TEST(init)
{
    bridge_term_t none[1] = {};

    TEST_COMPONENT(api, "look:note_t", note_t, BRIDGE_DELETE, BRIDGE_TABLE);
    look_bad(api);
    look_walk(api);
    look_name(api, "kind:body_t", 11);
    look_name(api, "kind:team_t", 11);
    look_name(api, "kind:flags_t", 12);
    look_name(api, "kind:Mark", 9);
    look_edges(api);
    TEST_ADD_SYSTEM(api, "again", "update", none, 0, nullptr, 0, nullptr, 0);
    return (0);
}

TEST(again)
{
    look_t q = { "kind:body_t", 11 };
    const bridge_description_t *d;
    char line[96];

    if (!look_find(api, &q)) {
        look_say(api, "again kind:body_t 0");
        return (0);
    }
    d = (const bridge_description_t *)(api->private_base + q.out);
    snprintf(line, sizeof(line), "again kind:body_t size %u fields %u",
        d->declaration.size, d->field_count);
    look_say(api, line);
    return (0);
}

TEST(reload)
{
    return (0);
}

TEST(shutdown)
{
    return (0);
}
