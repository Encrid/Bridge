/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

constexpr uint32_t SPOTS = SPOIL_SPOTS;
constexpr uint32_t PAGE = 64;
constexpr uint64_t CHUNK = 64;
constexpr uint32_t ATTACH = 2;
constexpr uint32_t CLONE = 4;
constexpr uint32_t TYPES = SPOIL_TYPES;
constexpr uint32_t GROWN = 1u << 18;

typedef struct {
    uint8_t *at;
    uint64_t len;
    uint64_t spot[SPOTS];
    uint64_t owner[SPOTS];
    uint32_t count;
} spots_t;

static uint64_t min_of(uint64_t a, uint64_t b)
{
    return (a < b ? a : b);
}

static uint32_t get(const spots_t *s, uint64_t at)
{
    uint32_t v = 0;

    if (at + 4 <= s->len)
        memcpy(&v, s->at + at, 4);
    return (v);
}

static void set(const spots_t *s, uint64_t at, uint32_t v)
{
    if (at + 4 <= s->len)
        memcpy(s->at + at, &v, 4);
}

static void add_spot(spots_t *s, uint64_t at, uint64_t owner)
{
    if (s->count == SPOTS)
        return;
    s->owner[s->count] = owner;
    s->spot[s->count++] = at;
}

/*
** Finds each queued change of the section of the modules:
** docs/intern/storage/storage_image_modules.c.md. The owner is the place of
** the length of its queue.
*/
static void find_changes(spots_t *s)
{
    uint64_t at = 0;
    uint64_t queue;
    uint64_t end;

    while (at + 40 <= s->len) {
        queue = at + 32u + 8ull * get(s, at + 24);
        at = queue + 8u + 16ull * get(s, queue + 4);
        end = at + get(s, queue);
        while (at + 24 <= end && end <= s->len) {
            add_spot(s, at, queue);
            at += 24u + ((get(s, at + 16) + 7ull) & ~7ull);
        }
    }
}

/* Adds the words of a head, which are counts, places and flags. */
static uint64_t add_words(spots_t *s, uint64_t at, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++)
        add_spot(s, at + 4ull * i, 0);
    return (at + 4ull * n);
}

static void find_messages(spots_t *s)
{
    uint64_t at = 8;

    while (at + 8 <= s->len) {
        (void)add_words(s, at, 2);
        at += 8u + ((get(s, at + 4) + 7ull) & ~7ull);
    }
}

/* Counts the types in the sets of a table, and gives its next record. */
static uint64_t pass_table(const spots_t *s, uint64_t at, uint32_t words)
{
    uint32_t types = 0;

    if (!(get(s, at) & 1u))
        return (at + 36u);
    for (uint32_t w = 0; w < 2 * words; w++)
        types += (uint32_t)__builtin_popcount(get(s, at + 36u + 4ull * w));
    return (at + 36u + 8ull * words + 4ull * types);
}

/* A record of a table has no length, so only the right set width ends well. */
static uint32_t find_tables(spots_t *s)
{
    const uint32_t mark = get(s, 0);
    const uint64_t head = mark >> 31 ? 4ull + 4ull * (UINT32_MAX - mark) : 0;
    uint64_t at;

    for (uint32_t words = 1; words <= 4; words++) {
        at = head + 16;
        s->count = 0;
        while (at + 36 <= s->len) {
            add_spot(s, at, 0);
            at = pass_table(s, at, words);
        }
        if (at == s->len && s->count + 1u == get(s, head))
            return (words);
    }
    s->count = 0;
    return (0);
}

const spoil_list_t *spoil_list_tables(rules_bytes_t b)
{
    static spots_t s;
    static spoil_list_t x;

    s = (spots_t){};
    s.at = (uint8_t *)spoil_body(b, SPOIL_TABLES, &s.len);
    (void)find_tables(&s);
    x.count = s.count;
    for (uint32_t i = 0; i < x.count; i++)
        x.at[i] = (uint32_t *)(void *)(s.at + s.spot[i]);
    x.head = x.count ? x.at[0] - 4 : (uint32_t *)(void *)s.at;
    return (&x);
}

/* Finds the head of the heap of a delta and of each entry of it. */
static uint64_t find_entries(spots_t *s)
{
    uint64_t at = 0;
    uint32_t n;
    bool parted;

    for (uint32_t i = 0; i < 3; i++)
        at += 8u + 8ull * get(s, at) + 8u * (i == 1);
    n = get(s, at);
    parted = get(s, at + 8) != 0;
    at += 16;
    if (parted) {
        n = get(s, at);
        at = add_words(s, at, 2);
    }
    for (uint32_t i = 0; i < n && at < s->len; i++) {
        if (parted)
            at = add_words(s, at, 8) + (get(s, at + 24) ? get(s, at + 8) : 0);
        else
            at += 24u + get(s, at + 4);
    }
    return (at);
}

/* Finds each run of the ranges of 1 share, and gives the next share. */
static uint64_t find_runs(spots_t *s, uint64_t share)
{
    const uint32_t next = get(s, share + 4);
    uint64_t at = add_words(s, share, 4);
    uint64_t use;
    uint64_t from;
    uint32_t runs;

    for (uint32_t i = 0; i < get(s, share) && at < s->len; i++) {
        use = i + 1u < next ? get(s, at + 4) : 0;
        if (i + 1u == next)
            use = get(s, share + 8) - get(s, at);
        runs = get(s, at + 8);
        at = add_words(s, at, 4);
        for (uint32_t k = 0; k < runs && at < s->len; k++) {
            from = CHUNK * get(s, at);
            use = use < from ? from : use;
            at = add_words(s, at, 2) + ((min_of(from + CHUNK
                * get(s, at + 4), use) - from + 7u) & ~7ull);
        }
    }
    return (at);
}

/* The heap or the shares of a delta, so that each gets half of the trials. */
static void find_space(spots_t *s, bool heap)
{
    uint64_t at = find_entries(s);

    if (heap)
        return;
    s->count = 0;
    if (get(s, at) != 1u)
        return;
    at = add_words(s, at, 2);
    while (at + 16 <= s->len)
        at = find_runs(s, at);
}

/* Finds the head, the runs and the pages of the references of a delta. */
static void find_refs(spots_t *s)
{
    const uint32_t runs = get(s, 16);
    const uint32_t pages = get(s, 20);
    uint64_t at = 24;

    if (get(s, 12) != 1u)
        return;
    (void)add_words(s, 0, 6);
    for (uint32_t i = 0; i < runs && at < s->len; i++)
        at = add_words(s, at, 2) + 32ull * get(s, at + 4);
    for (uint32_t i = 0; i < pages && at < s->len; i++)
        at = add_words(s, at, 2) + 8u * PAGE;
}

/*
** Changes a word of a head, or gives the word after it as the end. The first
** words are the head of the section, which half of the trials hit. Turn 5
** states another length with no bytes for the first entry of a heap, and turn
** 6 puts that entry at the end of the heap.
*/
static bool spoil_head(const spots_t *s, spoil_t *p, rules_rng_t *r)
{
    const uint32_t most = rules_below(r, 2) ? (uint32_t)min_of(s->count, 8)
        : s->count;
    const uint32_t round = p->turn / (p->image ? 12u : 3u);
    const uint32_t k = round % 8u;
    const uint32_t any = p->image ? round / 8u % s->count
        : rules_below(r, most);
    const bool entry = p->section == SPOIL_SPACE && (k == 5 || k == 6);
    const uint64_t at = s->spot[entry && s->count > 4 ? 9u - k : any];
    const uint32_t was = get(s, at);
    const uint32_t values[7] = { 0, 1, 2, was + 1u, was - 1u, was + 1024u,
        UINT32_MAX };

    if (k < 7)
        set(s, at, values[k]);
    if (k == 5)
        set(s, at + 16, 0);
    p->word = (uint32_t)(min_of(at + 8u, s->len) / 8u) * 2u;
    return (k < 7);
}

/* The next change of an operation from a random one, or that random one. */
static uint32_t pick_change(const spots_t *s, rules_rng_t *r, uint32_t op)
{
    const uint32_t from = rules_below(r, s->count);

    for (uint32_t i = 0; i < s->count; i++)
        if (get(s, s->spot[(from + i) % s->count] + 20) == op)
            return ((from + i) % s->count);
    return (from);
}

/* The attach with the longest value: that of a type with lists. */
static uint32_t pick_longest(const spots_t *s, uint32_t most)
{
    for (uint32_t i = 0; i < s->count; i++)
        if (get(s, s->spot[i] + 20) == ATTACH && get(s, s->spot[i] + 16)
            > get(s, s->spot[most] + 16))
            most = i;
    return (most);
}

/* Moves the first items of a value to a place that is not aligned. */
static void move_items(const spots_t *s, uint64_t at)
{
    for (uint64_t i = at + 24; i < at + 24 + get(s, at + 16); i += 8)
        if (get(s, i) && get(s, i) % 8u == 0 && get(s, i + 4)) {
            set(s, i, get(s, i) + 4u);
            return;
        }
}

static uint32_t find_attach(spots_t *s)
{
    uint32_t k = 0;

    find_changes(s);
    while (k < s->count && get(s, s->spot[k] + 20) != ATTACH)
        k++;
    return (k);
}

bool spoil_queued_type(uint8_t *at, uint64_t len, uint32_t type)
{
    static spots_t s;
    uint32_t k;

    s = (spots_t){ .at = at, .len = len };
    k = find_attach(&s);
    if (k < s.count)
        set(&s, s.spot[k] + 8, type);
    return (k < s.count);
}

bool spoil_queued_items(uint8_t *at, uint64_t len, bridge_items_t items)
{
    static spots_t s;
    uint64_t change;
    uint32_t k;

    s = (spots_t){ .at = at, .len = len };
    k = find_attach(&s);
    if (k == s.count)
        return (false);
    change = s.spot[pick_longest(&s, k)];
    for (uint64_t i = change + 24; i < change + 24 + get(&s, change + 16);
        i += 8)
        if (get(&s, i) && get(&s, i) % 8u == 0 && get(&s, i + 4)) {
            memcpy(at + i, &items, sizeof(items));
            return (true);
        }
    return (false);
}

uint32_t *spoil_queued(uint8_t *at, uint64_t len, uint32_t op)
{
    static spots_t s;
    uint32_t k = 0;

    s = (spots_t){ .at = at, .len = len };
    find_changes(&s);
    while (k < s.count && get(&s, s.spot[k] + 20) != op)
        k++;
    return (k < s.count ? (uint32_t *)(void *)(at + s.spot[k]) : nullptr);
}

uint32_t *spoil_queue(uint8_t *at, uint64_t len, uint32_t marks)
{
    static spots_t s;
    uint32_t k = 0;

    s = (spots_t){ .at = at, .len = len };
    find_changes(&s);
    while (k < s.count && get(&s, s.owner[k] + 4) < marks)
        k++;
    return (k < s.count ? (uint32_t *)(void *)(at + s.owner[k]) : nullptr);
}

/* A clone that waits makes an id past the entity index. */
bool spoil_queued_clone(uint8_t *at, uint64_t len)
{
    static spots_t s;
    uint32_t k = 0;

    s = (spots_t){ .at = at, .len = len };
    find_changes(&s);
    while (k < s.count && get(&s, s.spot[k] + 20) != CLONE)
        k++;
    if (k < s.count)
        set(&s, s.spot[k] + 32, UINT32_MAX - 7u);
    return (k < s.count);
}

/* The list of a queued attach starts 4 bytes later, and is empty. */
bool spoil_queued_step(uint8_t *at, uint64_t len)
{
    const spots_t s = { .at = at, .len = len };
    uint8_t *was = calloc(1, (size_t)len + 1u);
    bool done = was;

    if (was)
        memcpy(was, at, (size_t)len);
    done = done && spoil_queued_items(at, len, (bridge_items_t){});
    for (uint64_t i = 0; done && i < len; i += 8)
        if (memcmp(was + i, at + i, 8)) {
            memcpy(at + i, was + i, 4);
            set(&s, i, get(&s, i) + 4u);
        }
    free(was);
    return (done);
}

/* A queued attach names no entity, or a singleton names one. */
bool spoil_queued_id(uint8_t *at, uint64_t len)
{
    static spots_t s;
    uint32_t k;

    s = (spots_t){ .at = at, .len = len };
    k = find_attach(&s);
    if (k == s.count)
        return (false);
    set(&s, s.spot[k], !get(&s, s.spot[k]));
    set(&s, s.spot[k] + 4, 0);
    return (true);
}

/* Spoils the value of a change. For a clone it is the id that it makes. */
static void spoil_value(const spots_t *s, uint64_t at, uint32_t turn)
{
    static const uint32_t VALUES[4] = { 0, 4, 8, UINT32_MAX };
    const uint32_t words = get(s, at + 16) / 4u;

    if (get(s, at + 20) == CLONE && words > 2)
        set(s, at + 32, VALUES[turn % 4]);
    else if (words)
        set(s, at + 24 + 4ull * (turn % words), VALUES[turn / 2 % 4]);
}

/* Changes 1 field of a queued change, or makes its queue and it longer. */
static void spoil_change(const spots_t *s, rules_rng_t *r, uint32_t turn)
{
    static const uint32_t HOWS[15] = { 0, 4, 1, 0, 4, 1, 2, 4, 1, 0, 4, 1, 3,
        0, 5 };
    const uint32_t round = turn / 15u;
    const uint32_t how = HOWS[turn % 15];
    const bool clone = how == 2 && round % 2;
    uint32_t k = pick_change(s, r, how == 4 ? 1 + (round * 4u + turn % 15
        / 3) % 7 : clone ? CLONE : rules_below(r, 8));
    const bool items = how == 4 && round % 2 && get(s, s->spot[k] + 20)
        == ATTACH;
    uint64_t at;
    uint32_t size;

    k = items ? pick_longest(s, k) : k;
    at = s->spot[k];
    size = get(s, at + 16);
    if (how == 0)
        set(s, at + 20, 1 + rules_below(r, 7));
    if (how == 1)
        set(s, at + 8, (round * 4u + turn % 15 / 3) % TYPES);
    if (how == 2)
        set(s, at + 16, 8 * (round / 2 % 5));
    if (how == 3)
        memset(s->at + at, 0, 8);
    if (items)
        move_items(s, at);
    else if (how == 4)
        spoil_value(s, at, round);
    if (how < 5)
        return;
    set(s, s->owner[k], get(s, s->owner[k]) + GROWN);
    set(s, at + 16, size + GROWN);
}

/*
** Gives a table other flags, or gives its set to a table with no row and as
** many types. So 2 tables hold 1 set, and the first can lose its name.
*/
static void spoil_table(const spots_t *s, rules_rng_t *r, uint32_t words)
{
    const uint32_t from = rules_below(r, s->count);
    const uint64_t at = s->spot[from];
    const uint64_t len = pass_table(s, at, words) - at;
    uint64_t to;

    if (rules_below(r, 2) || !(get(s, at) & 1u)) {
        set(s, at, rules_below(r, 9));
        return;
    }
    for (uint32_t i = 1; i < s->count; i++) {
        to = s->spot[(from + i) % s->count];
        if (!(get(s, to) & 1u) || get(s, to + 4) != 0
            || pass_table(s, to, words) - to != len)
            continue;
        memcpy(s->at + to + 36, s->at + at + 36, 8ull * words);
        if (rules_below(r, 2))
            set(s, at, get(s, at) & ~2u);
        return;
    }
}

static uint32_t find_spots(spots_t *s, const spoil_t *p)
{
    if (!p->image && p->section == SPOIL_REFS)
        find_refs(s);
    if (!p->image && p->section == SPOIL_SPACE)
        find_space(s, p->turn / 24u % 2);
    if (p->image && p->section == SPOIL_REFS)
        (void)add_words(s, 0, 3);
    if (p->section == SPOIL_CHANGES)
        find_changes(s);
    if (p->section == SPOIL_MESSAGES)
        find_messages(s);
    return (p->section == SPOIL_TABLES ? find_tables(s) : 0);
}

/*
** Spoils 1 record by its layout. Gives false if the section has none, or if
** the section must end at the word that the fault names.
*/
bool spoil_record(uint8_t *at, uint64_t len, spoil_t *p, rules_rng_t *r)
{
    static spots_t s;
    uint32_t words;

    s = (spots_t){ .at = at, .len = len };
    words = find_spots(&s, p);
    if (!s.count)
        return (false);
    if (!p->image || p->section == SPOIL_REFS)
        return (spoil_head(&s, p, r));
    if (p->section == SPOIL_TABLES)
        spoil_table(&s, r, words);
    else if (p->section == SPOIL_CHANGES)
        spoil_change(&s, r, p->turn / 12u * 5u + p->turn % 12u);
    else
        set(&s, s.spot[rules_below(r, s.count)], rules_below(r, TYPES));
    return (true);
}

/* The state of an entry of the index: free, held, empty or in a table. */
static uint32_t find_state(const uint32_t *p)
{
    if (p[0] == UINT32_MAX)
        return (0);
    if (p[0])
        return (3);
    return (p[1] == UINT32_MAX ? 1 : 2);
}

/*
** The first entity of each state from a random one on, and the first free one
** from the end of the index on, which no range holds.
*/
static uint32_t find_entries_of(rules_bytes_t b, rules_rng_t *r,
    spoil_place_t *heads)
{
    uint64_t len;
    const uint32_t *index = spoil_body(b, SPOIL_INDEX, &len);
    const uint32_t from = rules_below(r, index[0]);
    uint32_t n = 0;
    uint32_t e;
    uint32_t i;

    for (uint32_t state = 0; state < 5; state++) {
        for (i = 0; i < index[0]; i++) {
            e = state < 4 ? (from + i) % index[0] : index[0] - 1u - i;
            if (e && find_state(index + 2 + 3ull * e) == state % 4)
                break;
        }
        for (uint32_t k = 0; i < index[0] && k < 3; k++)
            heads[n++] = (spoil_place_t){ SPOIL_INDEX, 2u + 3u * e + k };
    }
    heads[n++] = (spoil_place_t){ SPOIL_INDEX, 0 };
    heads[n++] = (spoil_place_t){ SPOIL_INDEX, 1 };
    return (n);
}

/* The next module of an image after its head, its ids and its queue. */
static uint64_t pass_module(const spots_t *s, uint64_t at)
{
    const uint64_t queue = at + 32u + 8ull * get(s, at + 24);

    return (queue + 8u + 16ull * get(s, queue + 4) + get(s, queue));
}

uint32_t spoil_find_heads(rules_bytes_t b, rules_rng_t *r,
    spoil_place_t *heads)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };
    uint32_t n = find_entries_of(b, r, heads);
    uint64_t at = 0;
    uint64_t queue;
    uint64_t len;

    (void)spoil_body(b, SPOIL_WORLD, &len);
    for (uint32_t i = 0; i < len / 4u; i++)
        heads[n++] = (spoil_place_t){ SPOIL_WORLD, i };
    while (at + 40 <= s.len && n + 10 <= SPOIL_HEADS) {
        for (uint32_t i = 0; i < 8; i++)
            heads[n++] = (spoil_place_t){ SPOIL_CHANGES, (uint32_t)(at / 4u)
                + i };
        queue = at + 32u + 8ull * get(&s, at + 24);
        heads[n++] = (spoil_place_t){ SPOIL_CHANGES, (uint32_t)(queue / 4u) };
        heads[n++] = (spoil_place_t){ SPOIL_CHANGES, (uint32_t)(queue / 4u)
            + 1u };
        at = pass_module(&s, at);
    }
    return (n);
}

static uint64_t find_module(const spots_t *s, uint32_t place)
{
    uint64_t at = 0;

    for (uint32_t i = 0; i < place; i++)
        at = pass_module(s, at);
    return (at);
}

/* The first entity in a table, from this one on. */
static uint32_t find_placed(const uint32_t *index, uint32_t e)
{
    while (e < index[0] && find_state(index + 2 + 3ull * e) != 3)
        e++;
    return (e);
}

bool spoil_queue_slice(rules_bytes_t *b, uint32_t main)
{
    spots_t s = { .at = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &s.len) };
    uint64_t len;
    const uint32_t *index = spoil_body(*b, SPOIL_INDEX, &len);
    const uint32_t e = find_placed(index, REFUSED_SLICED);
    const uint64_t slice = find_module(&s, main + 1);
    const uint64_t queue = slice + 32u + 8ull * get(&s, slice + 24);
    const uint32_t queued[12] = { BRIDGE_CHANGE_HEAD, 1, 0, 0, 0, 0, e,
        index[2 + 3ull * e + 2], UINT32_MAX, 0, 0, BRIDGE_CHANGE_DESTROY };

    if (e >= index[0] || queue + 8 > s.len || get(&s, queue))
        return (false);
    set(&s, find_module(&s, main) + 16, 2);
    set(&s, find_module(&s, main) + 20, 0);
    len = s.len;
    spoil_end(b, (uint32_t *)(void *)s.at, len, (len + SPOIL_QUEUED) / 4u);
    memmove(s.at + queue + sizeof(queued), s.at + queue + 8, (size_t)(len
        - queue - 8));
    memcpy(s.at + queue, queued, sizeof(queued));
    return (true);
}

void spoil_note_slice(rules_bytes_t b, uint32_t main, uint32_t works)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };

    for (uint32_t i = 0; i < 2; i++) {
        const uint64_t at = find_module(&s, main + i);

        set(&s, at, (get(&s, at) & ~17u) | (works >> i & 1u));
    }
}

bool spoil_give_slice(rules_bytes_t b, uint32_t main)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };
    const uint64_t at = find_module(&s, main + 1);

    if (!get(&s, at + 24))
        return (false);
    set(&s, at + 28, 1);
    return (true);
}

uint32_t spoil_get_failures(rules_bytes_t b, uint32_t main)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };

    return (get(&s, find_module(&s, main) + 16));
}

void spoil_note_work(rules_bytes_t b)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };

    for (uint64_t at = 0; at + 40 <= s.len; at = pass_module(&s, at))
        set(&s, at, get(&s, at) | 1u);
}

void spoil_note_rest(rules_bytes_t b)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };

    for (uint64_t at = 0; at + 40 <= s.len; at = pass_module(&s, at))
        set(&s, at, get(&s, at) & ~1u);
}

void spoil_note_change(rules_bytes_t b, bool works)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };

    for (uint64_t at = 0; at + 40 <= s.len; at = pass_module(&s, at)) {
        set(&s, at, (get(&s, at) & ~1u) | 16u | works);
        set(&s, at + 16, 2);
        set(&s, at + 20, 0);
    }
}

bool spoil_has_failures(rules_bytes_t b, uint32_t due)
{
    spots_t s = { .at = (uint8_t *)spoil_body(b, SPOIL_CHANGES, &s.len) };
    uint64_t at = 0;

    while (at + 40 <= s.len && get(&s, at + 16) == due)
        at = pass_module(&s, at);
    return (at && at + 40 > s.len);
}
