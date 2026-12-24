/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

planned_t planned;

/*
** Follows one line of the plan: t declares a type, f finds one, p states the
** policy of an unload, s and x register a system, and o an observer. tests/rules/rules_plan.h tells each line.
*/
static void follow_line(const test_api_t *api, const char *at, uint32_t len)
{
    planned_line_t l = { at + 2, at + len };

    if (len < 2)
        return;
    if (at[0] == 't')
        planned_declare(api, &l);
    else if (at[0] == 's')
        planned_add_system(api, &l);
    else if (at[0] == 'x')
        planned_add_alone(api, &l);
    else if (at[0] == 'f')
        planned_find(api, &l);
    else if (at[0] == 'p')
        planned.policy = planned_read_number(&l);
    else if (at[0] == 'o')
        planned_observe(api, &l);
}

/* Follows each text of each list of the settings, in order. */
static void follow_plan(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_given_t *g = (const bridge_given_t *)(api->private_base
        + h->settings);
    const bridge_given_value_t *items;
    uint32_t count = h->setting_count;

    planned = (planned_t){ .policy = BRIDGE_STRIP };
    for (uint32_t i = 0; i < count; i++) {
        if (g[i].kind != BRIDGE_GIVEN_LIST || g[i].item != BRIDGE_GIVEN_TEXT)
            continue;
        items = (const bridge_given_value_t *)(api->private_base
            + g[i].v.list.at);
        for (uint32_t k = 0; k < g[i].v.list.count; k++)
            follow_line(api, (const char *)api->private_base
                + items[k].text.at, items[k].text.len);
    }
}

TEST(init)
{
    follow_plan(api);
    return (0);
}

TEST(reload)
{
    follow_plan(api);
    return (0);
}

TEST(shutdown)
{
    return (0);
}
