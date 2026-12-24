/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "rules_inputs.h"

/* The numbers of a config, and the names of its phases. */
bridge_world_t *inputs_create(const bridge_config_t *cfg,
    bridge_sink_fn_t sink, void *ud)
{
    if (cfg) {
        inputs_note(&cfg->threads, sizeof(cfg->threads));
        inputs_note(&cfg->budget, sizeof(cfg->budget));
        inputs_note(&cfg->profile, 3);
        inputs_note(&cfg->observer_passes, 28);
        inputs_note(&cfg->range_count, 8);
        inputs_note(&cfg->phase_count, sizeof(cfg->phase_count));
    }
    for (uint32_t i = 0; cfg && cfg->phases && i < cfg->phase_count
        && i < 64; i++)
        inputs_note_text(cfg->phases[i]);
    return (bridge_create(cfg, sink, ud));
}

int inputs_order(bridge_world_t *w, const bridge_order_t *pairs,
    uint32_t count)
{
    inputs_note(&count, sizeof(count));
    for (uint32_t i = 0; pairs && i < count && i < 64; i++) {
        inputs_note_text(pairs[i].before);
        inputs_note_text(pairs[i].after);
    }
    return (bridge_set_order(w, pairs, count));
}

int inputs_apply(bridge_world_t *w, const void *at, uint64_t len)
{
    inputs_note(at, len);
    return (bridge_apply_image(w, at, len));
}

int inputs_seed(bridge_world_t *w, const void *at, uint64_t len)
{
    inputs_note(at, len);
    return (bridge_seed_image(w, at, len));
}

int64_t inputs_relay(bridge_world_t *w, const bridge_relay_t *r)
{
    if (r)
        inputs_note(r->bytes, r->len);
    for (uint32_t i = 0; r && r->was && i < r->was_count && i < 64; i++)
        inputs_note(r->was[i].at, r->was[i].len);
    return (bridge_relay(w, r));
}
