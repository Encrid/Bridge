/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "match:matched@0.1.0";

void test_say_match_tables(host_t *h)
{
    enum bridge_oper mark = strcmp(h->arg, "tables-and") ? BRIDGE_NOT
        : BRIDGE_AND;
    bridge_system_term_t t[3] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Mark", mark) };

    test_say_match(h, "pos", t, 1);
    test_say_match(h, "pos not mark", t, 2);
    t[0] = test_term(h, "match:Mark", BRIDGE_OR);
    t[1] = test_term(h, "match:Lit", BRIDGE_OR);
    t[2] = test_term(h, "match:Near", BRIDGE_NOT);
    test_say_match(h, "mark or lit, not near", t, 3);
    t[2] = t[1];
    t[1] = t[0];
    t[0] = test_term(h, "match:Near", BRIDGE_NOT);
    test_say_match(h, "not near, mark or lit", t, 3);
}

static void fill_void(host_t *h, const bridge_system_term_t *near,
    uint32_t type)
{
    bridge_match_t q = { near, 1, 0 };
    uint64_t id = 0;
    bridge_edit_t fill = { BRIDGE_EDIT_ATTACH, type, 0, nullptr };

    (void)bridge_match(h->w, &q, &id, 1);
    fill.id = id;
    printf("filled %d\n", bridge_write(h->w, ME, &fill, 1));
}

void test_say_match_sparse(host_t *h)
{
    bridge_system_term_t near = test_term(h, "match:Near", BRIDGE_AND);
    bridge_system_term_t far = test_term(h, "match:Far", BRIDGE_AND);
    bridge_system_term_t none = test_term(h, "match:Void", BRIDGE_AND);

    if (!strcmp(h->arg, "sparse-void"))
        fill_void(h, &near, none.type);
    test_say_match(h, "near", &near, 1);
    test_say_match(h, "near far", (bridge_system_term_t[]){ near, far }, 2);
    test_say_match(h, "far near", (bridge_system_term_t[]){ far, near }, 2);
    test_say_match(h, "near void", (bridge_system_term_t[]){ near, none }, 2);
    test_say_match(h, "void near", (bridge_system_term_t[]){ none, near }, 2);
    test_say_match(h, "near not mark", (bridge_system_term_t[]){ near,
        test_term(h, "match:Mark", BRIDGE_NOT) }, 2);
}

void test_say_match_mixed(host_t *h)
{
    enum bridge_oper near = strcmp(h->arg, "mixed-not") ? BRIDGE_AND
        : BRIDGE_NOT;
    bridge_system_term_t t[3] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Near", near),
        test_term(h, "match:World", BRIDGE_OPTIONAL) };

    test_say_match(h, "pos near world", t, 3);
    t[0] = test_term(h, "match:Pos", BRIDGE_OPTIONAL);
    test_say_match(h, "optional pos", t, 1);
}

void test_say_match_room(host_t *h)
{
    bridge_system_term_t t = test_term(h, "match:Pos", BRIDGE_AND);
    bridge_match_t q = { &t, 1, 0 };
    uint64_t ids[2] = { 0, 0 };
    int room = strcmp(h->arg, "room-two") ? 1 : 2;

    printf("counted %d, ", bridge_match(h->w, &q, nullptr, 0));
    printf("into one %d, ", bridge_match(h->w, &q, ids, room));
    printf("first %s, second %s\n", ids[0] ? "set" : "zero",
        ids[1] ? "set" : "zero");
}

static void make_valid(host_t *h, bridge_system_term_t *t)
{
    t[1] = test_term(h, "match:Mark", BRIDGE_AND);
    t[2] = test_term(h, "match:Cell", BRIDGE_OPTIONAL);
    t[3] = test_term(h, "match:World", BRIDGE_OPTIONAL);
    t[4] = test_term(h, "match:Near", BRIDGE_AND);
}

void test_say_match_refused(host_t *h)
{
    bool valid = !strcmp(h->arg, "refused-valid");
    bridge_system_term_t t[5] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Pos", BRIDGE_CHANGED),
        test_term(h, "match:Cell", BRIDGE_AND),
        test_term(h, "match:World", BRIDGE_NOT),
        test_term(h, "match:Near", BRIDGE_OR) };

    if (valid)
        make_valid(h, t);

    printf("no query %d\n", bridge_match(h->w, nullptr, nullptr, 0));
    test_say_match(h, "no terms", nullptr, 1);
    test_say_match(h, "no count", t, 0);
    test_say_match(h, "five terms", t, 5);
    for (int i = 1; i < 5; i++)
        test_say_match(h, "term", &t[i], 1);
    t[1] = valid ? test_term(h, "match:Mark", BRIDGE_AND)
        : test_term(h, "match:Nope", BRIDGE_AND);
    test_say_match(h, "no type", t, 2);
    t[1] = test_term(h, "match:Mark", valid ? BRIDGE_AND : BRIDGE_OR);
    test_say_match(h, "or alone", t, 2);
}

void test_say_match_access(host_t *h)
{
    enum bridge_oper mark = strcmp(h->arg, "access-and") ? BRIDGE_NOT
        : BRIDGE_AND;
    bridge_system_term_t t[2] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Mark", mark) };

    t[0].access = BRIDGE_WRITE;
    t[1].access = BRIDGE_WRITE;
    test_say_match(h, "pos not mark, written", t, 2);
}

void test_say_match_toggle(host_t *h)
{
    static const bool off = false;
    bridge_system_term_t lit = test_term(h, "match:Lit", BRIDGE_AND);
    bridge_match_t q = { &lit, 1, 0 };
    uint64_t ids[2] = { 0, 0 };
    int32_t v = 0;
    bridge_edit_t edit = { BRIDGE_EDIT_TOGGLE, lit.type, 0, &off };

    if (!strcmp(h->arg, "toggle-detached"))
        edit = (bridge_edit_t){ BRIDGE_EDIT_DETACH, lit.type, 0, nullptr };
    (void)bridge_match(h->w, &q, ids, 2);
    edit.id = ids[1];
    printf("edited %d, ", bridge_write(h->w, ME, &edit, 1));
    printf("read %d\n", bridge_read_value(h->w, ids[1], lit.type,
        (bridge_buffer_t){ &v, sizeof(v) }));
    test_say_match(h, "lit", &lit, 1);
}
