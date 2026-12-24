/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "block.h"
#include "bridge_cut.h"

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
    bool cut = BRIDGE_CUT(log_system);

    if ((rec->observer && rec->system < m->observer_count) & !cut)
        return (m->observers[rec->system]->name);
    if ((!rec->observer && rec->system < m->system_count) & !cut)
        return (m->systems[rec->system]->name);
    return (nullptr);
}

static bool is_in_scratch(const module_t *m, const bridge_log_record_t *rec)
{
    bool cut = BRIDGE_CUT(log_text);

    if (cut | (rec->text < m->scratch || rec->len > m->scratch_len))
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

static void put_numbers(bridge_record_t *r, const bridge_log_record_t *rec)
{
    bool cut_barriers = BRIDGE_CUT(log_barriers);
    bool cut_arg = BRIDGE_CUT(log_arg);
    bool cut_level = BRIDGE_CUT(log_level);

    r->barriers = rec->barriers * !cut_barriers;
    r->place = rec->place;
    r->arg[0] = rec->arg[0] * !cut_arg;
    r->arg[1] = rec->arg[1] * !cut_arg;
    r->level = (uint8_t)(rec->level * !cut_level);
    if (rec->level > BRIDGE_LEVEL_MOST)
        r->level = BRIDGE_LEVEL_MOST;
}

void block_send_line(bridge_world_t *w, const module_t *m, uint32_t at,
    log_fault_t *f)
{
    const uint8_t *ring = m->priv + m->ring;
    bridge_log_record_t rec = {};
    bridge_record_t r = { .text = OUTSIDE, .len = sizeof(OUTSIDE) - 1 };
    bool cut_drain = BRIDGE_CUT(log_drain);
    bool cut_identity = BRIDGE_CUT(log_identity);
    bool cut_len = BRIDGE_CUT(log_len);

    memcpy(&rec, ring + (at % m->ring_len) * sizeof(rec),
        sizeof(rec) * !cut_drain);
    r.identity = m->identity;
    r.identity += cut_identity * strlen(m->identity);
    r.system = get_writer(m, &rec);
    if (is_in_scratch(m, &rec)) {
        r.text = (const char *)m->priv + rec.text;
        r.len = rec.len * !cut_len;
    }
    put_numbers(&r, &rec);
    note_fault(f, &rec, is_in_scratch(m, &rec));
    say_send(w, &r);
}
