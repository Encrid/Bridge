/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "region.h"
#include "region_rules.h"
#include "sweep.h"

/*
** Model rule: a seed draws takes, gives, grows and rooms of a region. The
** model has a mark for each byte: taken, a byte of a gap, or lost, when its
** gap had no place in a full list. It says what each call gives, and each
** gap, the used length, the peak and the longest free piece after it. The
** words first, leak, peak and room each make a false model. A run with no
** word also tries each false model, and counts those that a seed refutes.
*/

constexpr uint32_t LEN = 192;
constexpr uint32_t BLOCKS = 64;
constexpr int STEPS = 300;
constexpr uint64_t SEEDS = 64;

enum mark : uint8_t { UNUSED, TAKEN, FREE, LOST };

enum wrong { NOTHING, FIRST, LEAK, PEAK, ROOM, WRONGS };

enum reach {
    TIE, REST, END, NONE, JOIN_BEFORE, JOIN_AFTER, JOIN_BOTH, DROP_USED,
    FULL, GROW_GAP, GROW_WHOLE, GROW_END, GROW_NONE, ROOMLESS, REACHES
};

static const char *const WORDS[WRONGS] = { "", "first", "leak", "peak",
    "room" };

static const char *const REACHED[REACHES] = { "2 gaps of 1 length",
    "a gap of exactly the length", "a take at the end",
    "a take that fits nowhere", "a give after a gap", "a give before a gap",
    "a give between 2 gaps", "a give at the end", "a give with a full list",
    "a grow into a part of a gap", "a grow into a whole gap",
    "a grow at the end", "a grow that does not fit", "a refused room" };

typedef struct {
    uint64_t state;
    uint64_t inputs;
} rng_t;

typedef struct {
    region_t r;
    rng_t g;
    enum wrong wrong;
    enum mark mark[LEN];
    uint32_t used;
    uint32_t peak;
    uint32_t room;
    uint32_t at[BLOCKS];
    uint32_t len[BLOCKS];
    uint32_t count;
    char what[96];
} model_t;

typedef struct {
    uint32_t at;
    uint32_t len;
} piece_t;

static uint32_t reached[REACHES];
static uint64_t inputs[SEEDS];
static bool quiet;

static uint32_t below(rng_t *g, uint32_t n)
{
    uint64_t x;

    g->state += 0x9e3779b97f4a7c15ull;
    x = g->state;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    x = (x ^ (x >> 31)) % n;
    return ((uint32_t)x);
}

/* The digest holds what the region takes, and not what the generator drew. */
static void note(model_t *m, uint32_t a, uint32_t b)
{
    m->g.inputs = (m->g.inputs ^ a) * 0x100000001b3ull;
    m->g.inputs = (m->g.inputs ^ b) * 0x100000001b3ull;
}

static void put(model_t *m, uint32_t at, uint32_t len, enum mark mark)
{
    for (uint32_t i = at; i < at + len; i++)
        m->mark[i] = mark;
}

/* Lists the gaps: each run of free bytes. */
static uint32_t list(const model_t *m, piece_t *gaps)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < LEN; i++) {
        if (m->mark[i] != FREE)
            continue;
        if (i && m->mark[i - 1] == FREE)
            gaps[n - 1].len++;
        else
            gaps[n++] = (piece_t){ i, 1 };
    }
    return (n);
}

static void use(model_t *m, uint32_t used)
{
    m->used = used;
    if (used > m->peak && (m->wrong != PEAK || used < LEN))
        m->peak = used;
}

/* The smallest gap that holds the length, the first of them, else the end. */
static uint32_t choose(const model_t *m, uint32_t len)
{
    piece_t gaps[LEN];
    const uint32_t n = list(m, gaps);
    uint32_t best = n;

    for (uint32_t i = 0; i < n; i++) {
        if (gaps[i].len < len)
            continue;
        if (best < n && gaps[i].len == gaps[best].len)
            reached[TIE]++;
        if (best == n || (gaps[i].len < gaps[best].len && m->wrong != FIRST))
            best = i;
    }
    if (best < n) {
        reached[REST] += gaps[best].len == len;
        return (gaps[best].at);
    }
    reached[len > LEN - m->used ? NONE : END]++;
    return (len > LEN - m->used ? LEN : m->used);
}

/* A length of a gap, of the unused rest, 1 past it, or a random one. */
static uint32_t draw_length(model_t *m)
{
    piece_t gaps[LEN];
    const uint32_t n = list(m, gaps);
    const uint32_t which = below(&m->g, 8);

    if (which < 3 && n)
        return (gaps[below(&m->g, n)].len);
    if (which == 3 && m->used < LEN)
        return (LEN - m->used);
    if (which == 4)
        return (LEN - m->used + 1);
    return (1 + below(&m->g, 24));
}

static bool take(model_t *m)
{
    const uint32_t len = draw_length(m);
    const uint32_t want = choose(m, len);
    uint32_t at = LEN;
    const int got = region_take(&m->r, len, &at);

    note(m, len, 0);
    snprintf(m->what, sizeof(m->what), "a take of %u gives %u, and the model "
        "%u", len, at, want);
    if (got != (want < LEN) || at != want)
        return (false);
    if (want == LEN)
        return (true);
    put(m, at, len, TAKEN);
    if (at + len > m->used)
        use(m, at + len);
    m->at[m->count] = at;
    m->len[m->count++] = len;
    return (true);
}

/*
** The list has 1 place more than the region knows of. Before a give with a full
** list it holds a gap that ends at the used length: a give that takes it for one
** of the list loses all that is used.
*/
static void add_place(model_t *m)
{
    range_t *gaps = calloc((size_t)m->room + 1, sizeof(*gaps));

    if (!gaps)
        abort();
    for (uint32_t i = 0; i < m->r.count; i++)
        gaps[i] = m->r.gaps[i];
    free(m->r.gaps);
    m->r.gaps = gaps;
}

/*
** Gives a whole block, or an end of it. A piece that touches no gap before
** it needs a place in the list.
*/
static bool give(model_t *m)
{
    const uint32_t k = below(&m->g, m->count);
    const uint32_t part = below(&m->g, 3) ? 0 : below(&m->g, m->len[k]);
    const bool low = below(&m->g, 2) != 0;
    const uint32_t len = m->len[k] - part;
    const uint32_t at = m->at[k] + (low ? 0 : part);
    const bool before = at && m->mark[at - 1] == FREE;
    const bool after = at + len < LEN && m->mark[at + len] == FREE;
    piece_t gaps[LEN];
    const bool full = !before && list(m, gaps) == m->room;

    note(m, at, len);
    snprintf(m->what, sizeof(m->what), "a give of %u at %u", len, at);
    if (full && m->room)
        m->r.gaps[m->room] = (range_t){ 0, m->used };
    region_give(&m->r, at, len);
    reached[before && after ? JOIN_BOTH : before ? JOIN_BEFORE : JOIN_AFTER]
        += before || after;
    reached[full ? FULL : DROP_USED] += full || at + len == m->used;
    put(m, at, m->wrong == LEAK && len > 1 ? len - 1 : len, full ? LOST
        : FREE);
    if (!full && at + len == m->used)
        for (; m->used && m->mark[m->used - 1] == FREE; m->used--)
            m->mark[m->used - 1] = UNUSED;
    m->at[k] += low ? len : 0;
    m->len[k] = part;
    if (!part) {
        m->count--;
        m->at[k] = m->at[m->count];
        m->len[k] = m->len[m->count];
    }
    return (true);
}

/* The free bytes after a block: a gap, or the rest at the end. */
static uint32_t count_after(const model_t *m, uint32_t end)
{
    uint32_t n = 0;

    if (end == m->used)
        return (LEN - end);
    while (end + n < LEN && m->mark[end + n] == FREE)
        n++;
    return (n);
}

static bool grow(model_t *m)
{
    uint32_t k = below(&m->g, m->count);
    uint32_t end = m->at[k] + m->len[k];
    uint32_t room = count_after(m, end);
    uint32_t more;
    bool want;
    bool got;

    for (uint32_t i = 0; i < m->count && !room; i++) {
        k = (k + 1) % m->count;
        end = m->at[k] + m->len[k];
        room = count_after(m, end);
    }
    more = below(&m->g, 2) ? room + below(&m->g, 2) : 1 + below(&m->g, 9);
    more += !more;
    want = more <= room;
    note(m, m->at[k], more);
    got = region_grow(&m->r, m->at[k], m->len[k], m->len[k] + more);
    snprintf(m->what, sizeof(m->what), "a grow of %u+%u by %u is %u, and the "
        "model has %u bytes", m->at[k], m->len[k], more, got, room);
    if (got != want)
        return (false);
    reached[!want ? GROW_NONE : end == m->used ? GROW_END : more == room
        ? GROW_WHOLE : GROW_GAP]++;
    if (!want)
        return (true);
    put(m, end, more, TAKEN);
    m->len[k] += more;
    if (end + more > m->used)
        use(m, end + more);
    return (true);
}

/*
** A room for n gaps has n + 1 places. One that is there asks for no memory,
** and a refused one changes nothing.
*/
static bool make_room(model_t *m)
{
    const bool most = below(&m->g, 6) == 0;
    const uint32_t less = below(&m->g, 3);
    const uint32_t n = most ? UINT32_MAX : m->room + below(&m->g, 4)
        - (less < m->room ? less : m->room);
    const bool refused = below(&m->g, 3) == 0;
    const bool want = n < m->room || (!most && !refused);
    bool got;

    note(m, n, refused);
    sweep_refuse("realloc", refused ? 1 : 0);
    got = region_make_room(&m->r, n);
    sweep_refuse("realloc", 0);
    snprintf(m->what, sizeof(m->what), "a room for %u after %u places is %u",
        n, m->room, got);
    reached[ROOMLESS] += !want;
    if (want && n >= m->room) {
        m->room = n + 1;
        add_place(m);
    }
    return (got == (want || m->wrong == ROOM));
}

static bool judge(model_t *m)
{
    piece_t gaps[LEN];
    const uint32_t n = list(m, gaps);
    uint32_t most = LEN - m->used;
    bool same = m->r.count == n && m->r.used == m->used
        && m->r.peak == m->peak;

    for (uint32_t i = 0; same && i < n; i++) {
        same = m->r.gaps[i].at == gaps[i].at && m->r.gaps[i].len
            == gaps[i].len;
        most = gaps[i].len > most ? gaps[i].len : most;
    }
    return (same && region_get_most(&m->r) == most);
}

static bool step(model_t *m)
{
    const uint32_t what = below(&m->g, 24);

    if (what == 0 || !m->r.gaps)
        return (make_room(m));
    if (!m->count || (what < 11 && m->count < BLOCKS))
        return (take(m));
    return (what < 18 ? give(m) : grow(m));
}

static bool run_seed(uint64_t seed, enum wrong wrong, uint64_t *drawn)
{
    model_t m = { .g = { seed * 0x2545f4914f6cdd1dull, 0xcbf29ce484222325ull },
        .wrong = wrong, .r = { .len = LEN } };
    bool ok = true;

    for (int i = 0; ok && i < STEPS; i++) {
        ok = step(&m) && judge(&m);
        if (!ok && !quiet)
            printf("model: seed %llu: FAIL: step %d: %s: used %u of %u, peak "
                "%u of %u, %u gaps\n", (unsigned long long)seed, i, m.what,
                m.r.used, m.used, m.r.peak, m.peak, m.r.count);
    }
    free(m.r.gaps);
    *drawn = m.g.inputs;
    return (ok);
}

/* The digest of the numbers that a seed drew, for 64 seeds at most. */
static void print_inputs(uint64_t seeds)
{
    printf("inputs:");
    for (uint64_t i = 0; i < seeds && i < SEEDS; i++)
        printf(" %016llx", (unsigned long long)inputs[i]);
    printf("\n");
}

/* Tells how many of the false models fail in a seed of the run. */
static void count_seen(uint64_t from, uint64_t seeds)
{
    uint64_t drawn;
    uint64_t s;
    uint32_t seen = 0;

    quiet = true;
    for (uint32_t k = 1; k < WRONGS; k++) {
        s = 0;
        while (s < seeds && run_seed(from + s, (enum wrong)k, &drawn))
            s++;
        seen += s < seeds;
    }
    quiet = false;
    printf("model: false models that fail: %u of %u\n", seen, WRONGS - 1);
}

/* model --seeds <count> --from <seed> <what is wrong> */
void region_rules(char **words, int count)
{
    uint64_t from = 1;
    uint64_t seeds = 8;
    unsigned failed = 0;
    enum wrong wrong = NOTHING;

    for (int i = 1; i < count; i++) {
        if (!strcmp(words[i], "--seeds") && i + 1 < count)
            seeds = strtoull(words[++i], nullptr, 10);
        else if (!strcmp(words[i], "--from") && i + 1 < count)
            from = strtoull(words[++i], nullptr, 10);
        else
            for (uint32_t k = 1; k < WRONGS; k++)
                wrong = strcmp(words[i], WORDS[k]) ? wrong : (enum wrong)k;
    }
    memset(reached, 0, sizeof(reached));
    for (uint64_t s = 0; s < seeds; s++)
        failed += !run_seed(from + s, wrong, &inputs[s % SEEDS]);
    print_inputs(seeds);
    for (uint32_t k = 0; k < REACHES; k++)
        printf("model: reached %s %u\n", REACHED[k], reached[k]);
    printf("model: seeds %llu to %llu: %llu passed, %u failed\n",
        (unsigned long long)from, (unsigned long long)(from + seeds - 1),
        (unsigned long long)(seeds - failed), failed);
    if (wrong == NOTHING)
        count_seen(from, seeds);
}
