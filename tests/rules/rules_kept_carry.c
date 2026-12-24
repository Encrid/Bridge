/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept.h"

/* The peer takes an image, or what changed since a tick, and is the same. */
bool kept_carry(plan_world_t *w, plan_world_t *peer, int64_t since,
    rules_try_t *t)
{
    rules_bytes_t b = rules_take(w->h.w, since);
    rules_bytes_t own;
    rules_bytes_t other;
    bool ok = b.len > 0 && !bridge_apply_image(peer->h.w, b.at,
        (uint64_t)b.len);

    if (!ok)
        ok = kept_fail(t, "the peer took no %s: %s", since < 0 ? "image"
            : "delta", plan_heard.error);
    own = rules_take(w->h.w, -1);
    other = rules_take(peer->h.w, -1);
    ok = ok && rules_same(own, other, t, "the peer after a delta");
    free(b.at);
    free(own.at);
    free(other.at);
    return (ok);
}
