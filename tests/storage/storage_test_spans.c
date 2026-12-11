/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_publish.h"
#include "storage_test.h"

typedef struct {
    uint8_t priv[64];
    uint32_t lists[2][4];
    storage_terms_t terms[2];
    bridge_system_t *systems[2];
    module_t m;
} spans_t;

static bool set_up(spans_t *s, uint32_t len)
{
    s->m = (module_t){ .priv = s->priv, .spans_len = len, .system_count = 2,
        .systems = s->systems };
    for (uint32_t i = 0; i < 2; i++) {
        s->systems[i] = calloc(1, sizeof(bridge_system_t));
        if (!s->systems[i])
            return (false);
        s->terms[i] = (storage_terms_t){ .list = s->lists[i], .matched = 2 };
        s->lists[i][0] = 1;
        s->lists[i][1] = 2;
        s->lists[i][2] = 3;
        s->systems[i]->matched = &s->terms[i];
    }
    return (true);
}

static int publish(spans_t *s)
{
    publish_t p = { .m = &s->m, .at = 16, .start = 16,
        .end = s->m.spans_len };

    return (storage_publish_spans(&p));
}

static void say_spans(const spans_t *s, int result)
{
    const bridge_query_t *q = (const bridge_query_t *)(const void *)s->priv;

    printf("system 0 at %u spans %u, system 1 at %u spans %u, end %u, "
        "result %d\n", q[0].at, q[0].spans, q[1].at, q[1].spans,
        s->m.spans_end, result);
}

enum storage_test_end storage_test_publish_one(storage_test_t *t)
{
    const char *more = t->more ? t->more : "";
    spans_t s = {};
    int result = 1;
    uint32_t len = 64;

    if (!strcmp(more, "pack"))
        len = 40;
    if (!strcmp(more, "none"))
        len = 36;
    if (set_up(&s, len) && !publish(&s)) {
        s.terms[0].matched = strcmp(more, "shrink") ? 3 : 1;
        s.terms[0].changed = true;
        result = publish(&s);
        say_spans(&s, result);
    }
    free(s.systems[0]);
    free(s.systems[1]);
    return (STORAGE_TEST_DONE);
}
