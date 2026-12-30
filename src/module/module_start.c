/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "module.h"

static int call_first(module_t *m, const module_start_t *st,
    backend_err_t *err)
{
    const bridge_module_config_t *cfg = &st->a->cfg;
    const backend_api_t *api = &m->on->api;
    module_call_t call = { nullptr, st->entry, cfg->init_timeout };
    int failed;

    if (!strcmp(st->entry, "reload"))
        call.timeout = cfg->reload_timeout;
    call.f = api->instance_get_func(m->instance, st->entry, err);
    if (!call.f)
        return (1);
    m->in_init = 1;
    failed = module_call(m, &call, err);
    m->in_init = 0;
    return (failed);
}

static int check_losses(const module_t *m, backend_err_t *err)
{
    uint32_t i = 0;

    while (i < m->loss_count && m->loss_rows[i].rows)
        i++;
    if (i == m->loss_count)
        return (0);
    return (module_fail(err, "it accepts the loss of '%.100s', and loses "
        "nothing of that name", m->losses[i]));
}

static int find_exports(module_t *m, backend_err_t *err)
{
    const backend_api_t *api = &m->on->api;
    bridge_system_t *s;
    uint32_t i = 0;

    m->shutdown = api->instance_get_func(m->instance, "shutdown", err);
    if (!m->shutdown)
        return (1);
    while (i < m->system_count + m->observer_count) {
        s = i < m->system_count ? m->systems[i]
            : m->observers[i - m->system_count];
        s->one.fn = api->instance_get_func(m->instance, s->name, err);
        if (!s->one.fn)
            return (1);
        i++;
    }
    return (!api->instance_get_func(m->instance, "reload", err));
}

int module_start(module_t *m, const module_start_t *st, backend_err_t *err)
{
    if (module_make_instance(m, st, err))
        return (1);
    if (abi_check_spans(m, 0, 0, 0) && !BRIDGE_CUT(spans_bare))
        return (module_fail(err, "%s", m->why));
    module_give_settings(m, &st->a->cfg);
    if (call_first(m, st, err) || find_exports(m, err))
        return (1);
    if (module_make_workers(m, &st->a->cfg, err))
        return (1);
    return (check_losses(m, err));
}
