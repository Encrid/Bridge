/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "block.h"

static_assert((int)BRIDGE_LOG_ERR == (int)BRIDGE_ERR);
static_assert((int)BRIDGE_LOG_WARN == (int)BRIDGE_WARN);
static_assert((int)BRIDGE_LOG_NOTICE == (int)BRIDGE_NOTICE);
static_assert((int)BRIDGE_LOG_INFO == (int)BRIDGE_INFO);
static_assert((int)BRIDGE_LOG_DEBUG == (int)BRIDGE_DEBUG);

static const char OUTSIDE[] =
    "(a log line whose text lies outside the scratch arena)";

static const char *get_writer(const module_t *m,
    const bridge_log_record_t *rec)
{
    if (rec->observer && rec->system < m->observer_count)
        return (m->observers[rec->system]->name);
    if (!rec->observer && rec->system < m->system_count)
        return (m->systems[rec->system]->name);
    return (nullptr);
}

static bool is_in_scratch(const module_t *m, const bridge_log_record_t *rec)
{
    if (rec->text < m->scratch || rec->len > m->scratch_len)
        return (false);
    return (rec->text - m->scratch <= m->scratch_len - rec->len);
}

static void note_fault(log_fault_t *f, const bridge_log_record_t *rec,
    bool inside)
{
    if (!inside)
        f->outside++;
    if (rec->level <= BRIDGE_LEVEL_MOST)
        return;
    f->first = f->loud ? f->first : rec->level;
    f->loud++;
}

static void send_line(bridge_world_t *w, const module_t *m, uint32_t at,
    log_fault_t *f)
{
    const uint8_t *ring = m->priv + m->ring;
    bridge_log_record_t rec;
    bridge_record_t r = { .text = OUTSIDE, .len = sizeof(OUTSIDE) - 1 };

    memcpy(&rec, ring + (at % m->ring_len) * sizeof(rec), sizeof(rec));
    r.identity = m->identity;
    r.system = get_writer(m, &rec);
    if (is_in_scratch(m, &rec)) {
        r.text = (const char *)m->priv + rec.text;
        r.len = rec.len;
    }
    r.barriers = rec.barriers;
    r.place = rec.place;
    r.arg[0] = rec.arg[0];
    r.arg[1] = rec.arg[1];
    r.level = rec.level;
    if (rec.level > BRIDGE_LEVEL_MOST)
        r.level = BRIDGE_LEVEL_MOST;
    note_fault(f, &rec, is_in_scratch(m, &rec));
    say_send(w, &r);
}

void block_drain(bridge_world_t *w, module_t *m)
{
    bridge_header_t *h = (bridge_header_t *)m->priv;
    uint32_t head = h->ring_head;
    uint32_t written = head - m->ring_tail;
    uint32_t kept = written < m->ring_len ? written : m->ring_len;
    log_fault_t faults = {};

    for (uint32_t i = 0; i < kept; i++)
        send_line(w, m, m->ring_tail + i, &faults);
    if (written > kept)
        say_about(w, &(say_t){ m, nullptr, BRIDGE_WARN }, "%u log lines "
            "were dropped: its ring holds %u", written - kept, m->ring_len);
    if (faults.loud + faults.outside)
        say_about(w, &(say_t){ m, nullptr, BRIDGE_WARN }, "%u log lines had "
            "a level above 7, the first was %u, and %u had text outside the "
            "scratch arena", faults.loud, faults.first, faults.outside);
    m->ring_tail = head;
    h->ring_tail = head;
    h->scratch_used = 0;
    h->settings = 0;
    h->setting_count = 0;
}
