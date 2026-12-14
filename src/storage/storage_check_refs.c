/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"
#include "storage_ref.h"

static bool walk_holder(const storage_t *r, uint32_t e, uint64_t *seen)
{
    uint32_t at = r->by_holder[e];

    while (at && *seen < r->ref_high) {
        if (r->refs[at].type == REF_FREE || r->refs[at].holder != e)
            return (false);
        at = r->refs[at].h_next;
        (*seen)++;
    }
    return (!at);
}

static bool walk_target(const storage_t *r, uint32_t e, uint64_t *seen)
{
    uint32_t at = r->by_target[e];
    uint32_t last = 0;

    while (at && *seen < r->ref_high) {
        if (r->refs[at].type == REF_FREE || (uint32_t)r->refs[at].target != e
            || (last && r->refs[at].t_prev != last))
            return (false);
        last = at;
        at = r->refs[at].t_next;
        (*seen)++;
    }
    return (!at && (!last || r->refs[r->by_target[e]].t_prev == last));
}

static bool walk_free(const storage_t *r, uint64_t *seen)
{
    uint32_t at = r->ref_free;

    while (at && *seen < r->ref_high) {
        if (r->refs[at].type != REF_FREE)
            return (false);
        at = r->refs[at].h_next;
        (*seen)++;
    }
    return (!at);
}

bool storage_check_refs(const storage_t *r, image_in_t *in)
{
    uint64_t idle = 0;
    uint64_t held = 0;
    uint64_t aimed = 0;
    bool fit = !r->refs || walk_free(r, &idle);

    for (uint32_t e = 0; fit && r->refs && e < r->high; e++)
        fit = walk_holder(r, e, &held) && walk_target(r, e, &aimed);
    return (image_check(in, fit && (!r->refs || (held == aimed
        && idle + held + 1u == r->ref_high)), "the references do not form "
        "their lists"));
}
