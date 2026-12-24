/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "scripted.h"

static scripted_t held[SCRIPTED_HELD];

/*
** The plan of each instance, found by its api. The instances of 1 library
** share its statics, so each one keeps its own plan here.
*/
scripted_t *scripted_find(const test_api_t *api, bool make)
{
    static uint32_t next;
    uint32_t i = 0;

    while (i < SCRIPTED_HELD && held[i].api != api)
        i++;
    if (i < SCRIPTED_HELD && !make)
        return (&held[i]);
    if (!make)
        return (nullptr);
    if (i == SCRIPTED_HELD)
        i = next++ % SCRIPTED_HELD;
    memset(&held[i], 0, sizeof(held[i]));
    held[i].api = api;
    return (&held[i]);
}

TEST(reload)
{
    return (0);
}

TEST(shutdown)
{
    scripted_t *p = scripted_find(api, false);

    if (p)
        p->api = nullptr;
    return (0);
}
