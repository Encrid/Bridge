/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_inputs_copy.h"

/* A list with more items stays as it is: a rule can state a false count. */
constexpr uint64_t MOST = 64;
constexpr uint64_t MOST_BYTES = 1 << 16;

struct inputs_block {
    inputs_block_t *next;
    size_t size;
    alignas(8) uint8_t at[];
};

static void *take(inputs_block_t **c, const void *from, size_t size)
{
    inputs_block_t *b = malloc(sizeof(*b) + size);

    if (!b)
        abort();
    *b = (inputs_block_t){ *c, size };
    *c = b;
    memcpy(b->at, from, size);
    return (b->at);
}

static void *take_list(inputs_block_t **c, const void *from, size_t size,
    uint64_t count)
{
    return (from && count && count <= MOST ? take(c, from, size * count)
        : nullptr);
}

static const char *take_text(inputs_block_t **c, const char *text)
{
    return (text ? take(c, text, strlen(text) + 1) : nullptr);
}

static const char *const *take_names(inputs_block_t **c,
    const char *const *names, int64_t count)
{
    const char **to = take_list(c, names, sizeof(*names), (uint64_t)count);

    for (int64_t i = 0; to && i < count; i++)
        to[i] = take_text(c, to[i]);
    return (to ? (const char *const *)to : names);
}

static void take_value(inputs_block_t **c, enum bridge_setting_kind kind,
    bridge_value_t *v)
{
    bridge_setting_list_t *l;
    bridge_value_t *items;

    if (kind == BRIDGE_STRING)
        v->s = take_text(c, v->s);
    if (kind != BRIDGE_LIST || !v->l)
        return;
    l = take(c, v->l, sizeof(*v->l));
    v->l = l;
    items = take_list(c, l->items, sizeof(*items), l->count);
    for (uint32_t i = 0; items && i < l->count; i++)
        if (l->item == BRIDGE_STRING)
            items[i].s = take_text(c, items[i].s);
    l->items = items ? items : l->items;
}

static const bridge_setting_t *take_settings(inputs_block_t **c,
    const bridge_setting_t *list, uint32_t count)
{
    bridge_setting_t *to = take_list(c, list, sizeof(*list), count);

    for (uint32_t i = 0; to && i < count; i++) {
        to[i].key = take_text(c, to[i].key);
        take_value(c, to[i].kind, &to[i].v);
    }
    return (to ? to : list);
}

/* The 2 names of each pair of a list of phases or of orders. */
static const void *take_pairs(inputs_block_t **c, const void *list,
    uint64_t count)
{
    const char **to = take_list(c, list, 2 * sizeof(char *), count);

    for (uint64_t i = 0; to && i < 2 * count; i++)
        to[i] = take_text(c, to[i]);
    return (to ? to : list);
}

const bridge_order_t *inputs_copy_order(inputs_block_t **c,
    const bridge_order_t *pairs, uint32_t count)
{
    static_assert(sizeof(bridge_order_t) == 2 * sizeof(char *));
    static_assert(sizeof(bridge_phase_name_t) == 2 * sizeof(char *));
    return (take_pairs(c, pairs, count));
}

static void take_module(inputs_block_t **c, bridge_module_config_t *cfg)
{
    cfg->identity = take_text(c, cfg->identity);
    cfg->config = take_text(c, cfg->config);
    cfg->read = take_names(c, cfg->read, cfg->read_count);
    cfg->write = take_names(c, cfg->write, cfg->write_count);
    cfg->losses = take_names(c, cfg->losses, cfg->loss_count);
    cfg->settings = take_settings(c, cfg->settings, cfg->setting_count);
    cfg->phases = take_pairs(c, cfg->phases, cfg->phase_count);
}

const bridge_artifact_t *inputs_copy_artifacts(inputs_block_t **c,
    const bridge_artifact_t *a, uint32_t count)
{
    bridge_artifact_t *to = take_list(c, a, sizeof(*a), count);

    for (uint32_t i = 0; to && i < count; i++) {
        take_module(c, &to[i].cfg);
        to[i].backend = take_text(c, to[i].backend);
        to[i].path = take_text(c, to[i].path);
        if (to[i].bytes && to[i].len <= MOST_BYTES)
            to[i].bytes = take(c, to[i].bytes, to[i].len);
    }
    return (to ? to : a);
}

const bridge_config_t *inputs_copy_config(inputs_block_t **c,
    const bridge_config_t *cfg)
{
    bridge_config_t *to = cfg ? take(c, cfg, sizeof(*cfg)) : nullptr;
    bridge_backend_t *b;
    bridge_range_t *g;

    if (!to)
        return (cfg);
    b = take_list(c, to->backends, sizeof(*b), to->backend_count);
    g = take_list(c, to->ranges, sizeof(*g), to->range_count);
    for (uint32_t i = 0; b && i < to->backend_count; i++) {
        b[i].name = take_text(c, b[i].name);
        b[i].library = take_text(c, b[i].library);
        b[i].settings = take_settings(c, b[i].settings, b[i].setting_count);
    }
    for (uint32_t i = 0; g && i < to->range_count; i++)
        g[i].module = take_text(c, g[i].module);
    to->backends = b ? b : to->backends;
    to->ranges = g ? g : to->ranges;
    to->phases = take_names(c, to->phases, to->phase_count);
    to->order = take_pairs(c, to->order, to->order_count);
    return (to);
}

void inputs_spoil(inputs_block_t **c)
{
    inputs_block_t *b = *c;

    while (b) {
        *c = b->next;
        memset(b->at, 'x', b->size);
        free(b);
        b = *c;
    }
}
