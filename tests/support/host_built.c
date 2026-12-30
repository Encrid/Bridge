/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

/* An artifact keeps the place of its path, so each path stays, at 1 place. */
static const char *keep_path(const char *file)
{
    static char paths[256][512];
    static uint32_t count;
    char path[512];
    uint32_t i = 0;

    snprintf(path, sizeof(path), "%s/%s%s", BUILT_DIR, file, BUILT_SUFFIX);
    while (i < count && strcmp(paths[i], path))
        i++;
    if (i == 256)
        abort();
    if (i == count)
        strcpy(paths[count++], path);
    return (paths[i]);
}

void host_name_module(bridge_artifact_t *a, const char *file)
{
    a->path = nullptr;
    a->bytes = keep_path(file);
    a->len = strlen(a->bytes);
}

void host_state_guarded(bridge_artifact_t *a, const char *identity,
    const char *file)
{
    host_state_plain(a, identity, nullptr);
    host_name_module(a, file);
    a->backend = "guarded";
    a->cfg.work_limit = 10'000'000;
    a->cfg.memory_limit = 16 << 20;
    a->cfg.element_limit = 1 << 16;
    a->cfg.init_timeout = 2000 * HOST_MS;
    a->cfg.reload_timeout = 2000 * HOST_MS;
    a->cfg.shutdown_timeout = 2000 * HOST_MS;
}
