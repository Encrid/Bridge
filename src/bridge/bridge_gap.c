/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"
#include "say.h"

int bridge_take_gap(bridge_world_t *w, const bridge_config_t *cfg)
{
    if (!cfg->failure_gap) {
        say_error(w, "failure_gap is unset");
        return (1);
    }
    if (cfg->failure_gap < 0 && cfg->failure_gap != BRIDGE_NONE) {
        say_error(w, "failure_gap is %d, which is neither a time nor "
            "BRIDGE_NONE", (int)cfg->failure_gap);
        return (1);
    }
    w->failure_gap = cfg->failure_gap;
    return (0);
}
