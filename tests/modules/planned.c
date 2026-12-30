/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

planned_t planned;

/*
** The plan, with the runs that it counts and what they made. The barriers that
** it saw stay as they are, but for the last slot: its world made none since.
*/
TEST_EXPORT void bridge_test_turn(uint32_t slot, bool back)
{
    static planned_t slots[TEST_SLOTS];
    const planned_noted_t noted = planned.noted;

    if (!back) {
        slots[slot % TEST_SLOTS] = planned;
        return;
    }
    planned = slots[slot % TEST_SLOTS];
    if (slot + 1 < TEST_SLOTS)
        planned.noted = noted;
}

typedef struct {
    char letter;
    void (*follow)(const test_api_t *api, planned_line_t *l);
} planned_letter_t;

/* p <policy>: the on_unload of each type after it. */
static void set_policy([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    planned.policy = planned_read_number(l);
}

/*
** l 1: each system says "led" with the types of its first span. l 2: it says
** "carried" with the entities of the first type. l 6: each system and each
** observer says "ran" alone, for a file that many modules share: they have
** 1 plan in its memory. l 7: shutdown says "owned", and
** with l 9 "worth". l 8: each system says "seen"
** with a digest of what its query gives.
*/
static void set_leads([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    planned.leads = planned_read_number(l);
    if (planned.leads == 4)
        planned_say_head(api, true);
}

/*
** n 1: each system of the letter s after it is skipped while it is idle.
** n 4 <count> <bytes> <bits>: an exclusive system makes so many entities at its
** first run, whose types begin at bits. Its module has so many bytes of spans.
*/
static void set_skips([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    planned.skips = planned_read_number(l);
    planned.grows[0] = planned.skips == 4 ? planned_read_number(l) : 0;
    planned.grows[1] = planned.skips == 4 ? planned_read_number(l) : 0;
    planned.grows[2] = planned.skips == 4 ? planned_read_number(l) : 0;
}

/*
** m <bytes> <writes>: takes the bytes of the share, and writes 1 in each. The
** system sa writes some of them at each run, if writes is not 0. Says "strange
** memory" if they lie in no range that the header tells.
*/
static void take_share(const test_api_t *api, planned_line_t *l)
{
    const uint32_t len = planned_read_number(l);
    const uint32_t at = api->alloc(api, len);

    if (at)
        memset(api->shared_base + at, 1, len);
    if (at && !planned_see_share(api, at, len))
        planned_say(api, "strange memory", at, len);
    planned.share[0] = at;
    planned.share_len = at ? len : 0;
    planned.share[1] = planned_read_number(l) ? len : 0;
}

/*
** Writes a number in the first bytes of the share, and 0 to 3 bytes more
** at places that it gives. The last number gives the next one.
*/
void planned_write_share(const test_api_t *api)
{
    uint8_t *to = api->shared_base + planned.share[0];
    uint32_t v;

    if (!planned.share[0] || !planned.share[1])
        return;
    memcpy(&v, to, sizeof(v));
    v = v * 1'664'525u + 1'013'904'223u;
    memcpy(to, &v, sizeof(v));
    for (uint32_t i = 0; i < v >> 30; i++)
        to[4 + (v >> 7 * i & 0xffffu) % (planned.share[1] - 4)]++;
}

/*
** w <at> <count> <flips>: the head that system sa writes, plus 1, its count, and
** whether it changes the first item too.
*/
static void set_counted([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    planned.counted[0] = planned_read_number(l) + 1;
    planned.counted[1] = planned_read_number(l);
    planned.counted[2] = planned_read_number(l);
}

/* y <type>: the module says it if a call after the lines before acts. */
static void say_on(const test_api_t *api, planned_line_t *l)
{
    const char *name;
    const uint32_t len = planned_read_word(l, &name);
    const uint32_t at = test_put(api, name, len);

    if (api->describe(api, TEST_STATE(api, bridge_lookup_t, at, len,
        UINT32_MAX, at, len)))
        planned_say(api, "acts", 0, 0);
}

/* tests/rules/rules_plan.h tells each line. */
static const planned_letter_t LETTERS[] = { { 't', planned_declare },
    { 'f', planned_find }, { 'l', set_leads }, { 'p', set_policy }, { 's', planned_add_system },
    { 'x', planned_add_alone }, { 'v', planned_add_filter }, { 'o', planned_observe },
    { 'a', planned_add_actor }, { 'c', planned_add_calls },
    { 'r', planned_add_answers }, { 'i', planned_add_ids },
    { 'q', planned_state_raw }, { 'k', planned_add_kind },
    { 'd', planned_declare_raw },
    { 'b', planned_state_lists }, { 'e', planned_call_raw },
    { 'z', planned_set_ends }, { 'm', take_share },
    { 'n', set_skips }, { 'w', set_counted }, { 'g', planned_set_seek },
    { 'j', planned_add_lines }, { 'h', planned_set_late },
    { 'y', say_on }, { 'u', planned_use } };

static void follow_line(const test_api_t *api, const char *at, uint32_t len)
{
    planned_line_t l = { at + 2, at + len };

    if (len < 2 || at[1] != ' ')
        return;
    for (size_t i = 0; i < sizeof(LETTERS) / sizeof(*LETTERS); i++)
        if (LETTERS[i].letter == at[0])
            LETTERS[i].follow(api, &l);
}

/*
** Follows each text of each list of the settings, in order. A text that has
** no space after its first letter is no line of a plan.
*/
static void follow_plan(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_given_t *g = (const bridge_given_t *)(api->private_base
        + h->settings);
    const bridge_given_value_t *items;
    uint32_t count = h->setting_count;
    const uint32_t turn = planned.turn + 1;

    planned_keep_plan(api);
    memset(&planned, 0, sizeof(planned));
    planned.home = api->private_base;
    planned.turn = turn;
    planned.room = h->changes_left;
    planned.policy = BRIDGE_STRIP;
    planned.made_count = 1;
    for (uint32_t i = 0; i < count; i++) {
        if (g[i].kind != BRIDGE_GIVEN_LIST || g[i].item != BRIDGE_GIVEN_TEXT)
            continue;
        items = (const bridge_given_value_t *)(api->private_base
            + g[i].v.list.at);
        for (uint32_t k = 0; k < g[i].v.list.count; k++)
            follow_line(api, (const char *)api->private_base
                + items[k].text.at, items[k].text.len);
    }
}

static int start(const test_api_t *api)
{
    int answer;

    follow_plan(api);
    answer = planned_act(api, PLANNED_STARTS);
    return (planned_end(api, planned.first) | answer);
}

TEST(init)
{
    return (start(api));
}

TEST(reload)
{
    return (start(api));
}

TEST(shutdown)
{
    int answer;

    if (!planned_see_rows(api))
        planned_say(api, "strange memory", PLANNED_ENDS, 4);
    planned_tell_end(api);
    if (planned.leads == 7)
        planned_say_owned(api);
    if (planned.leads == 9)
        planned_say_worth(api);
    planned_rest(api);
    planned_call_late(api, 1);
    answer = planned_act(api, PLANNED_ENDS);
    return (planned_end(api, planned.last) | answer);
}
