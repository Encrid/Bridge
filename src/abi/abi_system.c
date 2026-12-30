/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_entry.h"
#include "abi_subscribe.h"
#include "bridge_cut.h"

static bool is_deaf(const bridge_system_t *s)
{
    return ((s->off && !BRIDGE_CUT(off_hears)) || s->m->deaf);
}

void abi_hear(void *ctx, uint64_t id, enum bridge_event event,
    const uint32_t *olds)
{
    bridge_system_t *s = ctx;
    uint32_t n = s->pending_count;

    if (n > s->pending_room || is_deaf(s))
        return;
    if (n && s->pending[n - 1].id == id && !BRIDGE_CUT(told_apart)) {
        s->pending[n - 1].events |= event;
        abi_keep_removed(s, n - 1, olds, false);
        return;
    }
    if (n < s->pending_room) {
        s->pending[n].id = id;
        s->pending[n].events = event;
        abi_keep_removed(s, n, olds, true);
    }
    if (!n) {
        schedule_trigger(s);
        block_note_work(s->m->w, s->m);
    }
    s->pending_count++;
}

int abi_add_system(void *ud, const uint64_t *at, uint64_t *r)
{
    module_t *m = ud;
    bridge_system_statement_t st;
    const void *stated = abi_get_stated(m, at[0], sizeof(st), "add_system");
    bool late = BRIDGE_CUT(abi_add_system_in_init);
    bool unlisted = BRIDGE_CUT(abi_add_system_registered);
    uint32_t phase;
    subscribing_t g;

    if (!stated)
        return (1);
    memcpy(&st, stated, sizeof(st));
    if (((!m->in_init) & !late) | unlisted)
        return (abi_refuse(m, "add_system is called outside init"));
    if (abi_read_phase(m, &st, &phase))
        return (1);
    g = (subscribing_t){ m, st.name, st.name_len, st.terms, st.term_count,
        st.changes, st.change_count, st.before, st.before_count, phase, 0 };
    g.idle = st.idle;
    g.run = st.run;
    return (abi_subscribe(&g, r));
}

int abi_observe(void *ud, const uint64_t *at, uint64_t *r)
{
    module_t *m = ud;
    bridge_observer_statement_t o;
    const void *stated = abi_get_stated(m, at[0], sizeof(o), "observe");
    bool late = BRIDGE_CUT(abi_observe_in_init);
    subscribing_t g;

    if (!stated)
        return (1);
    memcpy(&o, stated, sizeof(o));
    if ((!m->in_init) & !late)
        return (abi_refuse(m, "observe is called outside init"));
    if (abi_check_events(m, &o))
        return (1);
    g = (subscribing_t){ m, o.name, o.name_len, o.terms, o.term_count,
        o.changes, o.change_count, o.before, o.before_count,
        m->w->phase_count, o.events };
    return (abi_subscribe(&g, r));
}
