/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

TEST(oa)
{
    planned_tell(api, 0);
    return (0);
}

TEST(ob)
{
    planned_tell(api, 1);
    return (0);
}

TEST(oc)
{
    planned_tell(api, 2);
    return (0);
}

TEST(od)
{
    planned_tell(api, 3);
    return (0);
}
