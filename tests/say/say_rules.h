/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SAY_RULES_H
    #define TEST_SAY_RULES_H

    #include <stdint.h>

/* told <seeds> [lie]: with lie, the model waits for 1 more barrier. */
void say_rules(uint32_t seeds, bool lie);

#endif
