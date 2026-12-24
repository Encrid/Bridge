/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "scripted.h"

/*
** A word of a step: a blob put in the scratch, the last id, its high half,
** where a copy of it is in the scratch, or the word as it is.
*/
uint64_t scripted_take(const test_api_t *api, scripted_t *p, uint32_t w)
{
    const scripted_blob_t *b;

    if ((w & SCRIPTED_MARK) == SCRIPTED_LAST_ID)
        return (p->last_id);
    if ((w & SCRIPTED_MARK) == SCRIPTED_LAST_HIGH)
        return (p->last_id >> 32);
    if ((w & SCRIPTED_MARK) == SCRIPTED_LAST_AT)
        return (test_put(api, &p->last_id, sizeof(p->last_id)));
    if ((w & SCRIPTED_MARK) != SCRIPTED_BLOB || (w & 0xFFFFu) >= SCRIPTED_BLOBS)
        return (w);
    b = &p->blobs[w & 0xFFFFu];
    return (test_put(api, b->bytes, b->len));
}

uint32_t scripted_state(const test_api_t *api, scripted_t *p,
    const scripted_step_t *s)
{
    uint32_t words[SCRIPTED_WORDS];
    uint32_t n = s->count - 2;

    for (uint32_t i = 0; i < n; i++)
        words[i] = (uint32_t)scripted_take(api, p, s->words[i + 2]);
    return (test_put(api, words, n * (uint32_t)sizeof(uint32_t)));
}

/* Writes the size of a raw statement at its place, if the scratch holds it. */
static uint32_t put_size(const test_api_t *api, const scripted_step_t *s)
{
    const bridge_header_t *h = test_get_header(api);
    uint32_t at = s->words[2];

    if (s->count > 3 && at >= h->scratch
        && at + sizeof(uint32_t) <= h->scratch + h->scratch_len)
        memcpy(api->private_base + at, &s->words[3], sizeof(uint32_t));
    return (at);
}

static void call_stated(const test_api_t *api, scripted_t *p,
    const scripted_step_t *s)
{
    uint32_t entry = s->words[0];
    uint32_t at = entry < SCRIPTED_RAW_DECLARE ? scripted_state(api, p, s)
        : put_size(api, s);

    if (entry == SCRIPTED_DECLARE || entry == SCRIPTED_RAW_DECLARE)
        (void)api->declare(api, at);
    else if (entry == SCRIPTED_ADD_SYSTEM || entry == SCRIPTED_RAW_ADD_SYSTEM)
        (void)api->add_system(api, at);
    else
        (void)api->observe(api, at);
}

static void call(const test_api_t *api, scripted_t *p, const scripted_step_t *s)
{
    uint64_t a = s->count > 2 ? scripted_take(api, p, s->words[2]) : 0;

    switch (s->words[0]) {
        case SCRIPTED_ALLOC:
            scripted_alloc(api, p, (uint32_t)a);
            break;
        case SCRIPTED_ATTACH:
            api->attach(api, a, s->words[3], (uint32_t)scripted_take(api, p,
                s->words[4]));
            break;
        case SCRIPTED_SPAWN:
            for (uint64_t i = 0; i < a; i++)
                p->last_id = api->spawn(api);
            if (s->words[3] && p->last_id)
                say(api, "went on", 0, 0);
            break;
        case SCRIPTED_CHECK:
            scripted_check(api, p);
            break;
        default:
            if (s->words[0] > SCRIPTED_RAW_OBSERVE)
                scripted_ask(api, p, s);
            else
                call_stated(api, p, s);
    }
}

/* Runs the steps of 1 time: 0 is init, n is the n-th run of act. */
void scripted_do(const test_api_t *api, scripted_t *p, uint32_t when)
{
    const scripted_step_t *s;

    for (uint32_t i = 0; i < p->step_count; i++) {
        s = &p->steps[i];
        if (s->count < 2 || s->words[1] != when || s->words[0]
            >= SCRIPTED_ENTRIES)
            continue;
        if (s->words[0] == SCRIPTED_ATTACH && s->count < 5)
            continue;
        call(api, p, s);
    }
}
