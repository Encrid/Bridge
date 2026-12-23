/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "config.h"

static int check_taken(config_seed_t *seed)
{
    const module_t *other = seed->w->modules;
    bool cut = BRIDGE_CUT(config_taken);

    while (other && other->config != seed->c)
        other = other->next;
    if (!other | cut)
        return (0);
    return (config_refuse(seed, "its config is '%.100s', which is already "
        "the settings of module '%.80s'", seed->c->name, other->identity));
}

static int find_config(config_seed_t *seed)
{
    const module_t *m = seed->m;
    const char *name = seed->cfg->config;
    declared_type_t *c = nullptr;
    uint32_t i = 0;
    bool cut_declared = BRIDGE_CUT(config_declared);
    bool cut_single = BRIDGE_CUT(config_singleton);

    while (i < m->declared_count) {
        if (!strcmp(m->declared[i]->name, name))
            c = m->declared[i];
        i++;
    }
    if (!c || ((c->kind != BRIDGE_STRUCT) & !cut_declared))
        return (config_refuse(seed, "its config is '%.100s', which is not a "
            "struct its init declared", name));
    if ((c->storage != BRIDGE_SINGLETON) & !cut_single)
        return (config_refuse(seed, "its config is '%.100s', which is not "
            "declared a singleton", c->name));
    seed->c = c;
    return (check_taken(seed));
}

static int give_row(config_seed_t *seed)
{
    declared_type_t *c = seed->c;
    bool cut = BRIDGE_CUT(config_heap);

    if (!storage_give_single(seed->w->storage, c->type, seed->row, c->size)
        | cut)
        return (0);
    return (config_refuse(seed, "its settings hold %u bytes of text, and "
        "[budget] heap of %u bytes has no room for them", seed->text_used,
        seed->w->heap_len));
}

static int seed_all(config_seed_t *seed)
{
    const bridge_module_config_t *cfg = seed->cfg;
    declared_type_t *c = seed->c;
    int refused = 0;
    bool cut = BRIDGE_CUT(setting_each);

    seed->row = calloc(1, ((size_t)c->size + 7u) / 8 * 8 + seed->text_room);
    if (!seed->row)
        return (config_refuse(seed, "out of memory: there was none for "
            "the row of its settings"));
    for (uint32_t i = 0; !refused && i < cfg->setting_count;
        i += 1 + cut * cfg->setting_count)
        refused = config_seed_setting(seed, &cfg->settings[i]);
    if (!refused)
        refused = give_row(seed);
    if (!refused)
        seed->m->config = c;
    free(seed->row);
    return (refused);
}

int config_seed(module_t *m, const bridge_module_config_t *cfg,
    backend_err_t *err)
{
    config_seed_t seed = { .w = m->w, .m = m, .cfg = cfg, .why = err->text };
    bool cut = BRIDGE_CUT(config_none);

    seed.why_len = sizeof(err->text);
    if (!strcmp(cfg->config, BRIDGE_NO_CONFIG) & !cut)
        return (0);
    if (find_config(&seed))
        return (1);
    config_place_text(&seed);
    return (seed_all(&seed));
}
