/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_GUARD_H
    #define TEST_GUARD_H

    #include <stddef.h>
    #include <stdint.h>
    #include <stdlib.h>
    #include <string.h>

/*
** The heap of the test build of Bridge. Each source of src includes this
** header first, by a flag. A block ends at a page with no access, so a read
** or a write past it ends the program. A block that is freed loses its pages.
** The bytes of malloc hold a pattern, so a read of a byte that nobody wrote
** gives a wrong value and not a 0. A reservation has 1 page more, which no
** write commits.
**
** A block of GUARD_VAST bytes or more takes only addresses: it has memory for
** its first GUARD_HAS bytes, and an access past them ends the program. So a test
** can state a room near the last size of 32 bits.
*/
constexpr size_t GUARD_VAST = (size_t)1 << 30;
constexpr size_t GUARD_HAS = 65'536;
constexpr size_t GUARD_ENDS = (size_t)1 << 20;

void *guard_malloc(size_t len);
void *guard_calloc(size_t count, size_t each);
void *guard_realloc(void *at, size_t len);
void guard_free(void *at);

/*
** While the heap is closed, each call that takes a block, pages or a thread
** counts. The call still gives what it is asked for.
*/
void guard_close(bool closed);
void guard_note(void);
uint32_t guard_taken(void);

/* The bytes of all reservations that Bridge holds. */
void guard_hold(int64_t len);
int64_t guard_held(void);

/* The bytes of all blocks that Bridge holds. */
int64_t guard_heap(void);

/*
** From now on a reservation that asks for the memory of GUARD_VAST bytes or more
** gets it only for its first and its last GUARD_ENDS bytes, or no longer.
*/
void guard_hollow(bool hollow);
bool guard_is_hollow(size_t len);

/* The events and the threads that Bridge holds. */
void guard_lend(int32_t count);
int32_t guard_lent(void);

/*
** From now on the heap refuses each block of more bytes than most, and asks the
** system for none of them. 0 ends that. The bytes of the blocks that it refused
** count from the last call on.
*/
void guard_limit(uint64_t most);
uint64_t guard_refused(void);

/*
** Pages, with 1 more after them that has no access. nullptr with no room. The
** pages of the first bytes, as many as has says, have memory.
*/
uint8_t *guard_map(size_t len, size_t has);
void guard_unmap(uint8_t *base, size_t len);
size_t guard_page(void);

    #ifdef GUARD_HEAP
        #include "os.h"

static inline void *guard_reserve(size_t room, size_t len)
{
    const bool hollow = guard_is_hollow(len);
    const size_t last = (len - (hollow ? GUARD_ENDS : 0)) & ~(guard_page() - 1);
    uint8_t *at = os_reserve(room + guard_page(), hollow ? GUARD_ENDS : len);

    if (at && hollow && os_commit(at + last, len - last)) {
        os_release(at, room + guard_page());
        at = nullptr;
    }
    guard_note();
    guard_hold(at ? (int64_t)room : 0);
    return (at);
}

static inline void guard_release(void *at, size_t room)
{
    guard_hold(-(int64_t)room);
    os_release(at, room + guard_page());
}

static inline os_event_t *guard_event_create(void)
{
    os_event_t *e = os_event_create();

    guard_note();
    guard_lend(e != nullptr);
    return (e);
}

static inline void guard_event_free(os_event_t *e)
{
    guard_lend(-(e != nullptr));
    os_event_free(e);
}

static inline os_thread_t *guard_thread_start(os_thread_fn_t fn, void *arg,
    size_t stack)
{
    os_thread_t *t = os_thread_start(fn, arg, stack);

    guard_note();
    guard_lend(t != nullptr);
    return (t);
}

static inline void guard_thread_join(os_thread_t *t)
{
    guard_lend(-1);
    os_thread_join(t);
}

        #define malloc guard_malloc
        #define calloc guard_calloc
        #define realloc guard_realloc
        #define free guard_free
        #define os_reserve guard_reserve
        #define os_release guard_release
        #define os_event_create guard_event_create
        #define os_event_free guard_event_free
        #define os_thread_start guard_thread_start
        #define os_thread_join guard_thread_join
    #endif

#endif
