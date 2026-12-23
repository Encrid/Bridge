/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"
#include "bridge_cut.h"

void block_drain(bridge_world_t *w, module_t *m)
{
    bridge_header_t *h = (bridge_header_t *)m->priv;
    uint32_t written = h->ring_head - m->ring_tail;
    uint32_t kept = written < m->ring_len ? written : m->ring_len;
    log_fault_t faults = {};
    bool tells = !BRIDGE_CUT(ring_dropped);

    for (uint32_t i = 0; i < kept; i++)
        block_send_line(w, m, m->ring_tail + i, &faults);
    if ((written > kept) & tells)
        say_about(w, &(say_t){ m, nullptr, BRIDGE_WARN }, "%u log lines "
            "were dropped: its ring holds %u", written - kept, m->ring_len);
    if (faults.loud + faults.outside)
        say_about(w, &(say_t){ m, nullptr, BRIDGE_WARN }, "%u log lines had "
            "a level above 7, the first was %u, and %u had text outside the "
            "scratch arena", faults.loud, faults.first, faults.outside);
    m->ring_tail += written;
    h->ring_tail = m->ring_tail;
    h->scratch_used = 0;
    h->settings = 0;
    h->setting_count = 0;
}
