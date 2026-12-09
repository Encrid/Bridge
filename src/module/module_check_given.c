/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "module.h"

static int check_list(const module_check_t *k, const bridge_setting_t *s)
{
    const bridge_setting_list_t *l = s->v.l;
    uint32_t i = 0;

    if (!l)
        return (module_refuse(k->w, k->id, "its setting '%.80s' is a list, "
            "and its list is null", s->key));
    if (l->item > BRIDGE_STRING || (!l->item && l->count))
        return (module_refuse(k->w, k->id, "its setting '%.80s' is a list "
            "of the kind %u, which is no kind of an item", s->key,
            (unsigned)l->item));
    if (l->count && !l->items)
        return (module_refuse(k->w, k->id, "its setting '%.80s' is a list "
            "of %u items, and its items are null", s->key, l->count));
    while (l->item == BRIDGE_STRING && i < l->count && l->items[i].s)
        i++;
    if (l->item == BRIDGE_STRING && i < l->count)
        return (module_refuse(k->w, k->id, "its setting '%.80s' is a list "
            "of text, and its item %u is null", s->key, i));
    return (0);
}

static bool is_repeated(const bridge_setting_t *s, uint32_t i)
{
    for (uint32_t j = 0; j < i; j++) {
        if (!strcmp(s[j].key, s[i].key))
            return (true);
    }
    return (false);
}

static int check_one(const module_check_t *k, const bridge_setting_t *s,
    uint32_t i)
{
    if (!s[i].key)
        return (module_refuse(k->w, k->id, "its setting %u has no key", i));
    if (s[i].kind < BRIDGE_BOOL || s[i].kind > BRIDGE_LIST)
        return (module_refuse(k->w, k->id, "its setting '%.80s' has the kind "
            "%u, which is no kind of a setting", s[i].key,
            (unsigned)s[i].kind));
    if (s[i].kind == BRIDGE_STRING && !s[i].v.s)
        return (module_refuse(k->w, k->id, "its setting '%.80s' is text, "
            "and its text is null", s[i].key));
    if (is_repeated(s, i))
        return (module_refuse(k->w, k->id, "its setting '%.80s' is handed "
            "more than once", s[i].key));
    if (s[i].kind == BRIDGE_LIST)
        return (check_list(k, &s[i]));
    return (0);
}

int module_check_settings(const module_check_t *k)
{
    const bridge_module_config_t *cfg = k->cfg;
    uint64_t size;

    if (cfg->setting_count && !cfg->settings)
        return (module_refuse(k->w, k->id, "it states %u settings, and "
            "settings is unset", cfg->setting_count));
    for (uint32_t i = 0; i < cfg->setting_count; i++) {
        if (check_one(k, cfg->settings, i))
            return (1);
    }
    size = module_size_settings(cfg);
    if (size <= cfg->scratch)
        return (0);
    return (module_refuse(k->w, k->id, "its settings take %llu bytes, and "
        "its scratch arena has %u", (unsigned long long)size, cfg->scratch));
}
