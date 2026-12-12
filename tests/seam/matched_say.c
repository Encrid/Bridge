/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

void test_say_match_tables(host_t *h)
{
    bridge_system_term_t t[3] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Mark", BRIDGE_NOT) };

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

void test_say_match_sparse(host_t *h)
{
    bridge_system_term_t near = test_term(h, "match:Near", BRIDGE_AND);
    bridge_system_term_t far = test_term(h, "match:Far", BRIDGE_AND);
    bridge_system_term_t none = test_term(h, "match:Void", BRIDGE_AND);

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
    bridge_system_term_t t[3] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Near", BRIDGE_AND),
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

    printf("counted %d, ", bridge_match(h->w, &q, nullptr, 0));
    printf("into one %d, ", bridge_match(h->w, &q, ids, 1));
    printf("first %s, second %s\n", ids[0] ? "set" : "zero",
        ids[1] ? "set" : "zero");
}

void test_say_match_refused(host_t *h)
{
    bridge_system_term_t t[5] = { test_term(h, "match:Pos", BRIDGE_AND),
        test_term(h, "match:Pos", BRIDGE_CHANGED),
        test_term(h, "match:Cell", BRIDGE_AND),
        test_term(h, "match:World", BRIDGE_NOT),
        test_term(h, "match:Near", BRIDGE_OR) };

    printf("no query %d\n", bridge_match(h->w, nullptr, nullptr, 0));
    test_say_match(h, "no terms", nullptr, 1);
    test_say_match(h, "no count", t, 0);
    test_say_match(h, "five terms", t, 5);
    for (int i = 1; i < 5; i++)
        test_say_match(h, "term", &t[i], 1);
    t[1] = test_term(h, "match:Nope", BRIDGE_AND);
    test_say_match(h, "no type", t, 2);
    t[1] = test_term(h, "match:Mark", BRIDGE_OR);
    test_say_match(h, "or alone", t, 2);
}
