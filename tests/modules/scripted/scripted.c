/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "scripted.h"

#if defined(SCRIPTED_INSISTS)
/* The backend of the tests hands on the calls after a refused one. */
TEST_EXPORT void test_enter_after_refusal(void)
{
}
#endif

/*
** A module that runs the plan its settings give: each step is 1 call of an
** ABI entry, at init or at a run of the system act. A rule makes the plan.
*/
TEST(init)
{
    scripted_t *p = scripted_find(api, true);

    scripted_read(api, p);
    scripted_do(api, p, 0);
    return (0);
}

TEST(act)
{
    scripted_t *p = scripted_find(api, false);

    if (!p)
        return (0);
    p->runs++;
    if (p->runs == 1)
        say(api, "ran act", 0, 0);
    scripted_do(api, p, p->runs);
    return (0);
}

TEST(walk)
{
    say(api, "ran walk", 0, 0);
    return (0);
}

TEST(look)
{
    say(api, "ran look", 0, 0);
    return (0);
}

TEST(hear)
{
    return (0);
}
