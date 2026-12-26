/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

TEST(oa)
{
    planned_tell(api, 0);
    if (planned.gives == 2)
        planned_seek(api);
    return (planned_act(api, PLANNED_WATCHES + 0));
}

TEST(ob)
{
    planned_tell(api, 1);
    return (planned_act(api, PLANNED_WATCHES + 1));
}

TEST(oc)
{
    planned_tell(api, 2);
    return (planned_act(api, PLANNED_WATCHES + 2));
}

TEST(od)
{
    planned_tell(api, 3);
    return (planned_act(api, PLANNED_WATCHES + 3));
}
