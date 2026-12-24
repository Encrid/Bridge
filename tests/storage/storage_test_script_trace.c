/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

static const char *script_name;
static char script_copy[64];

static void hear_trace([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    if (t->step != BRIDGE_TRACE_BEGIN)
        return;
    printf("trace: %s %.*s\n", t->observer ? "observer" : "system",
        (int)t->name_len, t->name);
    if (script_name || !strstr(t->name, ":see")
        || t->name_len >= sizeof(script_copy))
        return;
    script_name = t->name;
    memcpy(script_copy, t->name, t->name_len);
    script_copy[t->name_len] = '\0';
}

static void hear_names(void *ud, const bridge_trace_t *t)
{
    bool *kept = ud;

    if (t->step == BRIDGE_TRACE_BEGIN && strstr(t->name, ":see")
        && strlen(script_copy) == t->name_len)
        *kept = t->name == script_name
            && !memcmp(t->name, script_copy, t->name_len);
}

void storage_test_script_trace(storage_test_t *t)
{
    script_name = nullptr;
    printf("trace: set %d\n", bridge_set_trace(t->w, hear_trace, nullptr));
}

void storage_test_script_names(storage_test_t *t)
{
    bool kept = false;

    (void)bridge_set_trace(t->w, hear_names, &kept);
    storage_test_run(t, "see");
    printf("names: %s kept %d\n", script_copy, kept);
}
