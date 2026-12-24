/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "os.h"
#include "schedule.h"

static void call_system(module_t *m, const bridge_system_t *s, slice_t *out)
{
    backend_err_t err = {};
    int32_t status = 0;
    uint64_t limit = (uint64_t)m->work_limit;

    if (m->work_limit > 0)
        m->on->api.instance_set_work_limit(m->instance, limit);
    m->refused = 0;
    if (m->on->api.call(out->fn, &status, &err) || m->refused) {
        snprintf(out->why, sizeof(out->why), "%s",
            m->refused ? m->why : err.text);
        out->failed = 1;
        return;
    }
    out->ended = status == BRIDGE_END;
    out->again = status == BRIDGE_AGAIN && !s->observer;
    if (!status || out->ended || out->again)
        return;
    snprintf(out->why, sizeof(out->why), "it answered %d", status);
    out->failed = 1;
}

static void after_call(module_t *m, bridge_system_t *s, slice_t *out,
    uint64_t start)
{
    bridge_header_t *h = (bridge_header_t *)m->priv;

    if (m->w->profile) {
        out->nanos += bridge_now(m->w) - start;
        out->calls++;
    }
    if (m->w->validate)
        schedule_validate_system(s);
    h->system = UINT32_MAX;
    h->observer = 0;
    h->access = 0;
    m->running = nullptr;
}

static void write_call(const module_t *m, const bridge_system_t *s)
{
    bridge_header_t *h = (bridge_header_t *)m->priv;
    uint32_t index = s->observer ? m->system_count + s->slot : s->slot;

    h->barriers = m->w->barriers;
    h->place = s->place;
    h->system = s->slot;
    h->observer = s->observer ? 1 : 0;
    h->access = m->access_at + index * m->declared_count;
    if (m->split > 1)
        ((bridge_slice_t *)(m->priv + BRIDGE_SLICE_AT))->slices =
            s->slices ? m->split : 1;
}

static void run_system(module_t *m, bridge_system_t *s)
{
    slice_t *out = s->slices ? &s->slices[m->slice] : &s->one;
    uint64_t start = 0;

    write_call(m, s);
    m->running = s;
    m->turn = s->turn;
    if (m->w->profile)
        start = bridge_now(m->w);
    if (m->w->trace)
        schedule_trace(s, BRIDGE_TRACE_BEGIN);
    call_system(m, s, out);
    if (m->w->trace)
        schedule_trace(s, BRIDGE_TRACE_END);
    after_call(m, s, out, start);
}

void schedule_run_job(void *arg)
{
    const schedule_job_t *job = arg;
    bridge_system_t *s;
    uint32_t i = 0;
    bool due;

    while (i < job->count) {
        s = job->list[i];
        due = schedule_is_due(s);
        if (!job->m->main)
            s->called = due;
        if (due && (!job->m->main || s->slices))
            run_system(job->m, s);
        i++;
    }
}
