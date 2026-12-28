/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** An entity has 2 fields of clear, and each names another entity. An image has
** 2 entries for the first of them and none for the second, as no check of the
** bytes looks at the fields. The first barrier that changes the holder must
** mend the entries. So when the second entity goes, its field becomes 0.
*/
constexpr uint32_t PAIR_ENTITIES = 3;
constexpr uint32_t PAIR_WORDS = 8;

enum pair_word {
    PAIR_TARGET = 0,
    PAIR_HOLDER = 2,
    PAIR_NEXT = 4,
    PAIR_PREV = 5
};

static const char ME[] = "pa:one@0.1.0";

static void set_room(host_t *h, void *ud)
{
    (void)ud;
    h->cfg.budget.references = 4;
}

static bool set_value(bridge_world_t *w, const char *type, uint64_t id,
    const void *value)
{
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w, type), id,
        value };

    return (!bridge_write(w, ME, &e, 1) && !bridge_run_phase(w, "update"));
}

/* The first entity names the other 2. */
static bool open_pair(plan_world_t *w, uint64_t ids[PAIR_ENTITIES])
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "t 1 1 16 8 pa:Pair { bridge_ref_clear_t a; "
        "bridge_ref_clear_t b; }");
    plan_add(&p, "t 1 1 4 4 pa:Other { uint32_t v; }");
    return (!plan_open(w) && !plan_load(w, &p, &m)
        && !bridge_spawn(w->h.w, ME, ids, PAIR_ENTITIES)
        && set_value(w->h.w, "pa:Pair", ids[0], &ids[1]));
}

/* The entry of the last entity goes to the end of the list of the one before. */
static bool join_entries(rules_bytes_t b, const uint64_t ids[PAIR_ENTITIES])
{
    uint64_t len;
    uint32_t *refs = spoil_body(b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - PAIR_WORDS;
    uint32_t *lists = refs + 4 + (size_t)PAIR_WORDS * (refs[0] - 1u);
    const uint32_t to = lists[(uint32_t)ids[1]];
    const uint32_t from = lists[(uint32_t)ids[2]];

    if (!to || !from)
        return (false);
    lists[(uint32_t)ids[2]] = 0;
    memcpy(entry + (size_t)PAIR_WORDS * from + PAIR_TARGET, &ids[1], 8);
    entry[PAIR_WORDS * from + PAIR_PREV] = to;
    entry[PAIR_WORDS * to + PAIR_PREV] = from;
    entry[PAIR_WORDS * to + PAIR_NEXT] = from;
    return (entry[PAIR_WORDS * from + PAIR_HOLDER] == (uint32_t)ids[0]);
}

bool spoil_mend_pair(rules_try_t *t)
{
    static const uint32_t OTHER = 1;
    plan_world_t w = { .set = set_room };
    uint64_t ids[PAIR_ENTITIES] = {};
    uint64_t got[2] = {};
    bool ok = open_pair(&w, ids);
    rules_bytes_t b = ok ? rules_take(w.h.w, -1) : (rules_bytes_t){};
    bridge_edit_t gone = { .kind = BRIDGE_EDIT_DESTROY, .id = ids[2] };

    ok = ok && b.len > 0 && join_entries(b, ids)
        && !bridge_apply_image(w.h.w, b.at, (uint64_t)b.len)
        && set_value(w.h.w, "pa:Other", ids[0], &OTHER)
        && !bridge_write(w.h.w, ME, &gone, 1)
        && !bridge_run_phase(w.h.w, "update")
        && bridge_read_value(w.h.w, ids[0], plan_find_type(w.h.w, "pa:Pair"),
            (bridge_buffer_t){ got, sizeof(got) }) == 1;
    free(b.at);
    if (!ok)
        (void)kept_fail(t, "no world with 2 entries for 1 target: %s",
            plan_heard.error);
    plan_close(&w);
    return (ok && ((got[0] == ids[1] && !got[1]) || kept_fail(t, "2 entries "
        "for 1 target stay, and the field of an entity that went is %llx",
        (unsigned long long)got[1])));
}
