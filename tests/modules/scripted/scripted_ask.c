/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "scripted.h"

/* The entries that take a statement. */
static void ask_stated(const test_api_t *api, scripted_t *p,
    const scripted_step_t *s)
{
    const uint32_t at = scripted_state(api, p, s);

    switch (s->words[0]) {
        case SCRIPTED_CLONE:
            (void)api->clone(api, at);
            break;
        case SCRIPTED_RESIZE:
            api->resize(api, at);
            break;
        case SCRIPTED_HOLDERS:
            (void)api->holders(api, at);
            break;
        case SCRIPTED_DESCRIBE:
            (void)api->describe(api, at);
            break;
        default:
            (void)api->find(api, at);
    }
}

/* Makes 1 call of an entry that a system calls. */
void scripted_ask(const test_api_t *api, scripted_t *p,
    const scripted_step_t *s)
{
    uint64_t a;
    uint32_t b;

    if (s->words[0] > SCRIPTED_QUEUED) {
        ask_stated(api, p, s);
        return;
    }
    a = scripted_take(api, p, s->words[2]);
    b = s->count > 3 ? (uint32_t)scripted_take(api, p, s->words[3]) : 0;
    if (s->words[0] == SCRIPTED_DESTROY)
        api->destroy(api, a);
    else if (s->words[0] == SCRIPTED_DETACH)
        api->detach(api, a, b);
    else if (s->words[0] == SCRIPTED_SEND)
        api->send(api, (uint32_t)a, b);
    else
        (void)api->queued(api, (uint32_t)a, b);
}
