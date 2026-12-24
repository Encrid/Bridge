/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_REFUSER_CALLS_H
    #define TEST_REFUSER_CALLS_H

    #include <stdint.h>

/* When the module refuser makes its call: the setting "when". */
enum refuser_when : uint32_t {
    REFUSER_START,
    REFUSER_ACT
};

/*
** The call that the module refuser makes: the setting "call". Each one is
** refused, but for the good part of a spawn, and for the last 2, which a
** barrier refuses.
*/
enum refuser_call : uint32_t {
    REFUSER_NONE,
    REFUSER_DECLARE,
    REFUSER_DECLARE_GRANT,
    REFUSER_ADD_SYSTEM,
    REFUSER_ADD_TWICE,
    REFUSER_OBSERVE,
    REFUSER_SPAWN,
    REFUSER_DESTROY,
    REFUSER_ATTACH_SLOT,
    REFUSER_ATTACH_VALUE,
    REFUSER_ATTACH_ITEMS,
    REFUSER_DETACH,
    REFUSER_ALLOC,
    REFUSER_DESCRIBE,
    REFUSER_FIND,
    REFUSER_QUEUED,
    REFUSER_HOLDERS,
    REFUSER_CLONE,
    REFUSER_CLONE_ID,
    REFUSER_CLONE_SHORT,
    REFUSER_RESIZE,
    REFUSER_RESIZE_ROOM,
    REFUSER_SEND,
    REFUSER_CHANGES,
    REFUSER_CONFLICT,
    REFUSER_STATUS,
    REFUSER_LATER_DESTROY,
    REFUSER_LATER_ATTACH,
    REFUSER_LATER_CLONE
};

#endif
