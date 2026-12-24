/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_read.h"

bool image_check_room(image_in_t *in, bool ok, const char *why)
{
    const char *const texts[2] = { why, "a queue is longer than its room" };

    return (image_check(in, ok, texts[BRIDGE_CUT(storage_memory_told)]));
}
