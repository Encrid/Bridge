/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_CUT_H
    #define TEST_CUT_H

const char *cut_self(const char *set);

/* What cut_pick gives when the program of the cut crashed. */
constexpr int CUT_CRASHED = 2;

int cut_pick(int count, char **words, const char *cut);

#endif
