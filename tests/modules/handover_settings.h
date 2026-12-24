/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_HANDOVER_SETTINGS_H
    #define TEST_HANDOVER_SETTINGS_H

/* The place of each setting of the module handover, by its name. */
enum handover_setting {
    HANDOVER_AGAIN,
    HANDOVER_COUNT,
    HANDOVER_DOOMED,
    HANDOVER_FAILS,
    HANDOVER_FIRST,
    HANDOVER_GIVEN,
    HANDOVER_GROWN,
    HANDOVER_HEARD,
    HANDOVER_SENT,
    HANDOVER_UNDONE,
    HANDOVER_SETTINGS
};

/*
** Where a reload fails: at no place, by the answer of its function before its
** first statement or after its last change, at the check of the schedule, or
** at the move of the rows.
*/
enum handover_failure {
    HANDOVER_NEVER,
    HANDOVER_EARLY,
    HANDOVER_LATE,
    HANDOVER_ORDER,
    HANDOVER_ROWS,
    HANDOVER_POINTS
};

#endif
