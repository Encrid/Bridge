/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

static uint32_t read_digits(planned_line_t *l)
{
    uint32_t v = 0;

    while (l->at < l->end && *l->at >= '0' && *l->at <= '9') {
        v = v * 10u + (uint32_t)(*l->at - '0');
        l->at++;
    }
    return (v);
}

/* Reads a number and the one mark after it. */
uint32_t planned_read_number(planned_line_t *l)
{
    uint32_t v = read_digits(l);

    if (l->at < l->end)
        l->at++;
    return (v);
}

/*
** Reads a list of numbers that a comma or a dot parts, up to a space: "-" is
** the empty list. Keeps at most most of them, and gives how many it kept.
*/
uint32_t planned_read_list(planned_line_t *l, uint32_t *out, uint32_t most)
{
    uint32_t n = 0;
    uint32_t v;
    bool more = true;

    if (l->at < l->end && *l->at == '-') {
        l->at += l->at + 1 < l->end ? 2 : 1;
        return (0);
    }
    while (more) {
        v = read_digits(l);
        if (n < most)
            out[n++] = v;
        more = l->at < l->end && (*l->at == ',' || *l->at == '.');
        if (l->at < l->end)
            l->at++;
    }
    return (n);
}

uint32_t planned_read_word(planned_line_t *l, const char **word)
{
    uint32_t len = 0;

    *word = l->at;
    while (l->at + len < l->end && l->at[len] != ' ')
        len++;
    l->at += len;
    if (l->at < l->end)
        l->at++;
    return (len);
}

/* f <name> */
void planned_find(const test_api_t *api, planned_line_t *l)
{
    const char *name;
    uint32_t len = planned_read_word(l, &name);

    (void)api->find(api, TEST_STATE(api, bridge_lookup_t,
        test_put(api, name, len), len, UINT32_MAX, 0, 0));
}

/* t <kind> <storage> <size> <align> <name> <descriptor>, 8 more to keep. */
void planned_declare(const test_api_t *api, planned_line_t *l)
{
    uint32_t v[4];
    const char *name;
    uint32_t name_len;
    uint32_t desc_len;
    uint32_t k = planned.type_count % PLANNED_MOST;

    for (uint32_t i = 0; i < 4; i++)
        v[i] = planned_read_number(l);
    name_len = planned_read_word(l, &name);
    desc_len = (uint32_t)(l->end - l->at);
    planned.sizes[k] = v[2];
    planned.types[k] = api->declare(api, TEST_STATE(api,
        bridge_declaration_t, test_put(api, name, name_len), name_len,
        (enum bridge_kind)(v[0] % 8), v[2], v[3], desc_len ? test_put(api,
            l->at, desc_len) : 0, desc_len,
        (enum bridge_on_unload)planned.policy, (enum bridge_storage)v[1],
        v[0] / 8 ? BRIDGE_ON_DESTROY_KEEP : BRIDGE_ON_DESTROY_REMOVE,
        BRIDGE_ON_CLONE_COPY));
    planned.type_count++;
}
