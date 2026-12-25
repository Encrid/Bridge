/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "scripted.h"

/* The number after the first letter of a key, or UINT32_MAX. */
static uint32_t read_index(const char *key, uint32_t len)
{
    uint32_t n = 0;

    if (len < 2 || len > 3)
        return (UINT32_MAX);
    for (uint32_t i = 1; i < len; i++) {
        if (key[i] < '0' || key[i] > '9')
            return (UINT32_MAX);
        n = n * 10 + (uint32_t)(key[i] - '0');
    }
    return (n);
}

static void read_step(const test_api_t *api, scripted_t *p, uint32_t n,
    const bridge_given_t *g)
{
    const bridge_given_value_t *items = (const bridge_given_value_t *)
        (api->private_base + g->v.list.at);
    scripted_step_t *s = &p->steps[n];

    s->count = g->v.list.count < SCRIPTED_WORDS ? g->v.list.count
        : SCRIPTED_WORDS;
    for (uint32_t i = 0; i < s->count; i++)
        s->words[i] = (uint32_t)items[i].i;
    if (n + 1 > p->step_count)
        p->step_count = n + 1;
}

static void read_blob(const test_api_t *api, scripted_t *p, uint32_t n,
    const bridge_given_t *g)
{
    const bridge_given_value_t *items = (const bridge_given_value_t *)
        (api->private_base + g->v.list.at);
    scripted_blob_t *b = &p->blobs[n];

    b->len = g->v.list.count < SCRIPTED_BYTES ? g->v.list.count
        : SCRIPTED_BYTES;
    for (uint32_t i = 0; i < b->len; i++)
        b->bytes[i] = (uint8_t)items[i].i;
}

/* Reads the steps s<n> and the blobs b<n>, each a list of integers. */
void scripted_read(const test_api_t *api, scripted_t *p)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_given_t *list = (const bridge_given_t *)
        (api->private_base + h->settings);
    const char *key;
    uint32_t n;

    for (uint32_t i = 0; i < h->setting_count; i++) {
        key = (const char *)api->private_base + list[i].key;
        n = read_index(key, list[i].key_len);
        if (list[i].kind != BRIDGE_GIVEN_LIST)
            continue;
        if (key[0] == 's' && n < SCRIPTED_STEPS)
            read_step(api, p, n, &list[i]);
        if (key[0] == 'b' && n < SCRIPTED_BLOBS)
            read_blob(api, p, n, &list[i]);
    }
}
