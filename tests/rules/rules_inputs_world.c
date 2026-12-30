/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include <string.h>

#include "rules_inputs.h"
#include "rules_inputs_copy.h"
#include "rules_texts.h"

/* A world that lives longer than so many later ones would lose its sink. */
constexpr uint32_t WORLDS = 4096;

typedef struct {
    bridge_sink_fn_t sink;
    void *ud;
    const void *w;
    bool stopped;
} inputs_sink_t;

static inputs_sink_t sinks[WORLDS];
static uint32_t worlds;
static uint32_t heard;
static thread_local bool home;

/* Holds the text of each record against the docs, and hands it on. */
static void hear_text(void *ud, const bridge_record_t *r)
{
    inputs_sink_t *s = ud;

    texts_hear(r);
    inputs_hear_stop(r->text);
    if (!strncmp(r->text, "the world has stopped", 21))
        s->stopped = true;
    if (!strncmp(r->text, "the world runs again", 20))
        s->stopped = false;
    if (inputs_hear_again(r->text))
        return;
    heard++;
    s->sink(s->ud, r);
    heard--;
}

/* Whether a sink of the part runs. A world refuses each call from there. */
bool inputs_hears(void)
{
    return (heard != 0);
}

/*
** Whether a world can be read here. A world that stopped cannot, nor any one
** while a sink runs, nor from another thread than the one that makes the worlds. The
** world would tell each such call in a record.
*/
bool inputs_reads(const bridge_world_t *w)
{
    bool stopped = false;

    for (uint32_t i = 0; i < WORLDS; i++)
        stopped |= sinks[i].w == w && sinks[i].stopped;
    return (w && home && !heard && !stopped);
}

/* The numbers of a config, and the names of its phases. */
bridge_world_t *inputs_create(const bridge_config_t *cfg,
    bridge_sink_fn_t sink, void *ud)
{
    inputs_block_t *copies = nullptr;
    bridge_world_t *w;
    inputs_sink_t *s;

    home = true;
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
    s = sink ? &sinks[worlds++ % WORLDS] : nullptr;
    if (s)
        *s = (inputs_sink_t){ sink, ud };
    w = bridge_create(inputs_copy_config(&copies, cfg), s ? hear_text
        : nullptr, s);
    for (uint32_t i = 0; i < WORLDS; i++)
        sinks[i].w = sinks[i].w == w ? nullptr : sinks[i].w;
    if (s)
        s->w = w;
    inputs_spoil(&copies);
    inputs_start_story(w, cfg);
    inputs_track(w, cfg && cfg->track_changes == BRIDGE_TRUE);
    return (w);
}

int inputs_apply(bridge_world_t *w, const void *at, uint64_t len)
{
    inputs_leave_since(w, at, len);
    inputs_note_apply(w);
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
