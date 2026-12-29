/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "guard.h"

constexpr size_t STEP = 8;
constexpr size_t ITEM = 16;
constexpr int UNSET = 0xa5;
constexpr uint8_t SLACK = 0xb7;
constexpr uint64_t MARK = 0x5afe'5afe'5afe'5afe;

/* What lies before a block. */
typedef struct {
    size_t len;
    size_t room;
    size_t pages;
    uint64_t mark;
} guard_head_t;

static bool is_closed;
static _Atomic uint32_t taken;
static _Atomic int64_t held;
static _Atomic int64_t heap;
static _Atomic int32_t lent;
static uint64_t limit;
static bool are_hollow;
static _Atomic uint64_t refused;

void guard_close(bool closed)
{
    is_closed = closed;
}

void guard_note(void)
{
    taken += is_closed;
}

uint32_t guard_taken(void)
{
    return (taken);
}

void guard_hold(int64_t len)
{
    held += len;
}

int64_t guard_held(void)
{
    return (held);
}

int64_t guard_heap(void)
{
    return (heap);
}

void guard_hollow(bool hollow)
{
    are_hollow = hollow;
}

bool guard_is_hollow(size_t len)
{
    return (are_hollow && len >= GUARD_VAST);
}

void guard_lend(int32_t count)
{
    lent += count;
}

int32_t guard_lent(void)
{
    return (lent);
}

void guard_limit(uint64_t most)
{
    limit = most;
    refused = 0;
}

uint64_t guard_refused(void)
{
    return (refused);
}

static size_t round_up(size_t len, size_t step)
{
    return ((len + step - 1) / step * step);
}

[[noreturn]] static void stop(const char *what, size_t len)
{
    printf("Assertion failed: %s of %zu bytes\n", what, len);
    fflush(stdout);
    abort();
}

/*
** The largest power of 2, up to 8, that divides the size of an item. An item
** needs no higher alignment than that. A block of 1 item of more than ITEM bytes
** can hold several arrays, so it takes 8.
*/
static size_t get_step(size_t each)
{
    return (each % STEP ? each & (0 - each) : STEP);
}

/* The end of a block is the next multiple of step, and then a page follows. */
static uint8_t *take(size_t len, size_t step)
{
    const size_t room = round_up(len, step);
    const bool wide = limit && len > limit;
    const size_t pages = wide || room < len ? 0 : round_up(room
        + sizeof(guard_head_t), guard_page());
    const size_t has = len < GUARD_VAST ? pages : round_up(pages - room
        + GUARD_HAS, guard_page());
    uint8_t *base = pages > room ? guard_map(pages, has) : nullptr;
    uint8_t *at;

    guard_note();
    refused += wide ? len : 0;
    if (!base)
        return (nullptr);
    at = base + pages - room;
    memcpy(at - sizeof(guard_head_t), &(guard_head_t){ len, room,
        pages, MARK }, sizeof(guard_head_t));
    if (len < GUARD_VAST)
        memset(at + len, SLACK, room - len);
    heap += (int64_t)len;
    return (at);
}

static guard_head_t get_head(const uint8_t *at)
{
    guard_head_t head;

    memcpy(&head, at - sizeof(head), sizeof(head));
    if (head.mark != MARK)
        stop("a write before a block, or the free of no block,", 0);
    for (size_t i = head.len; head.len < GUARD_VAST
        && i < head.room; i++)
        if (at[i] != SLACK)
            stop("a write past a block", head.len);
    return (head);
}

void *guard_malloc(size_t len)
{
    uint8_t *at = take(len, STEP);

    if (at)
        memset(at, UNSET, len < GUARD_VAST ? len : 0);
    return (at);
}

void *guard_calloc(size_t count, size_t each)
{
    if (each && count > SIZE_MAX / each)
        return (nullptr);
    return (take(count * each, count == 1 && each > ITEM ? STEP
        : get_step(each)));
}

void *guard_realloc(void *at, size_t len)
{
    uint8_t *to = guard_malloc(len);
    size_t had;

    if (!at || !to)
        return (to);
    had = get_head(at).len;
    had = had < GUARD_VAST ? had : GUARD_HAS;
    memcpy(to, at, had < len ? had : len);
    guard_free(at);
    return (to);
}

void guard_free(void *at)
{
    guard_head_t head;

    if (!at)
        return;
    head = get_head(at);
    heap -= (int64_t)head.len;
    guard_unmap((uint8_t *)at + head.room - head.pages, head.pages);
}
