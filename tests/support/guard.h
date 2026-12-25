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
** gives a wrong value and not a 0.
*/
void *guard_malloc(size_t len);
void *guard_calloc(size_t count, size_t each);
void *guard_realloc(void *at, size_t len);
void guard_free(void *at);

/* Pages, with 1 more after them that has no access. nullptr with no room. */
uint8_t *guard_map(size_t len);
void guard_unmap(uint8_t *base, size_t len);
size_t guard_page(void);

    #ifdef GUARD_HEAP
        #define malloc guard_malloc
        #define calloc guard_calloc
        #define realloc guard_realloc
        #define free guard_free
    #endif

#endif
