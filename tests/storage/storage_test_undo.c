/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "storage_inside.h"
#include "storage_test.h"
#include "sweep.h"

constexpr uint32_t UNDO_BODIES = 3;
constexpr uint32_t UNDO_CALLS = 12;

/* What storage counts, and what is free. */
typedef struct {
    bridge_budget_t used;
    uint32_t tags;
    uint32_t apart;
    uint32_t list_types;
    uint32_t types;
    uint32_t sets;
    uint32_t direct;
    uint32_t gaps;
    uint32_t held;
    uint64_t in_table;
    int64_t len;
    uint8_t image[1 << 16];
} undo_state_t;

typedef struct {
    const char *desc;
    uint32_t size;
    uint32_t align;
} undo_body_t;

static const undo_body_t BODIES[UNDO_BODIES] = { { "", 0, 1 },
    { "{ uint32_t v; }", 4, 4 },
    { "{ bridge_text_t name; uint32_t v; }", 12, 4 } };

static void look(bridge_world_t *w, undo_state_t *s)
{
    const storage_t *r = w->storage;

    memset(s, 0, sizeof(*s));
    (void)bridge_usage(w, &s->used, nullptr);
    s->tags = r->tags;
    s->apart = r->apart;
    s->list_types = r->list_types;
    s->types = w->type_count;
    s->sets = storage_count_free_sets(r);
    s->direct = storage_count_free_direct(r);
    s->gaps = w->column_space.count;
    s->held = region_get_held(&w->column_space);
    s->in_table = r->in_table[0];
    s->len = bridge_take_image(w, (bridge_buffer_t){ s->image,
        sizeof(s->image) });
}

/* Makes a type of the layout, as a declare of a module does. */
static int make(module_t *m, uint32_t kept, const undo_body_t *body)
{
    declaring_t g = { .m = m, .desc = body->desc };

    snprintf(g.name, sizeof(g.name), "pa:T%u%u", kept, body->size);
    g.bare = g.name + 2;
    g.d = (bridge_declaration_t){ .struct_size = sizeof(g.d),
        .kind = body->size ? BRIDGE_STRUCT : BRIDGE_TAG, .size = body->size,
        .align = body->align, .storage = kept,
        .desc_len = (uint32_t)strlen(body->desc),
        .on_destroy = BRIDGE_ON_DESTROY_REMOVE };
    m->refused = 0;
    return (abi_make_type(&g));
}

/*
** A refusal for memory leaves each count and each free byte as it was, and the
** text names the memory. With all the memory, the type comes.
*/
static uint32_t undo(module_t *m, uint32_t kept, const undo_body_t *body)
{
    static undo_state_t s[2];
    char turn[64];
    uint32_t refusals = 0;
    bool same = true;
    int refused = 1;

    for (unsigned at = 1; refused && same && at < UNDO_CALLS; at++) {
        look(m->w, &s[0]);
        sweep_refuse("calloc", at);
        refused = make(m, kept, body);
        sweep_refuse("calloc", 0);
        look(m->w, &s[1]);
        same = !refused || (!memcmp(&s[0], &s[1], sizeof(s[0]))
            && s[0].len > 0 && strstr(m->why, "out of memory"));
        refusals += refused != 0;
        snprintf(turn, sizeof(turn), "storage %u, %u bytes, calloc %u", kept,
            body->size, at);
        printf(" %016llx", (unsigned long long)abi_hash_text(turn,
            strlen(turn)));
    }
    if (!same || refused || s[1].types != s[0].types + 1)
        printf("\nFAIL: storage %u of %u bytes, after %u refusals: %s\n", kept,
            body->size, refusals, m->why);
    return (refusals);
}

/*
** Storage has the type before Bridge asks for the memory of its zero value:
** docs/intern/abi/abi_make.c.md. So a refusal of that memory takes the type
** back out of storage, for each storage layout, with bytes, without bytes and
** with lists. No message has a list.
*/
enum storage_test_end storage_test_undo(storage_test_t *t)
{
    uint32_t refusals[BRIDGE_MESSAGE + 1][UNDO_BODIES] = {};
    bridge_config_t cfg = t->cfg;
    module_t m = {};

    cfg.budget = (bridge_budget_t){ .entities = 64, .tables = 8, .types = 32,
        .systems = 1, .terms = 1, .modules = 1, .persistent = 4096,
        .columns = 1 << 16, .sparse_sets = UNDO_BODIES,
        .direct_indexed = UNDO_BODIES, .references = BRIDGE_NONE,
        .heap = 4096, .messages = 4096 };
    m.w = bridge_create(&cfg, storage_test_hear, t);
    if (!m.w)
        return (STORAGE_TEST_FAILED);
    printf("inputs:");
    for (uint32_t kept = BRIDGE_TABLE; kept <= BRIDGE_MESSAGE; kept++)
        for (uint32_t i = 0; i < UNDO_BODIES - (kept == BRIDGE_MESSAGE); i++)
            refusals[kept][i] = undo(&m, kept, &BODIES[i]);
    printf("\n");
    for (uint32_t kept = BRIDGE_TABLE; kept <= BRIDGE_MESSAGE; kept++)
        printf("storage %u refused %u %u %u\n", kept, refusals[kept][0],
            refusals[kept][1], refusals[kept][2]);
    (void)bridge_destroy(m.w);
    return (STORAGE_TEST_DONE);
}
