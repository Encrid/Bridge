/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_CUT_H
    #define TEST_CUT_H

    #include <stdint.h>

const char *cut_build(const char *set);

/* What cut_pick gives when the program of the cut crashed. */
constexpr int CUT_CRASHED = 2;

/*
** The seconds that a run with a cut can take, and the status of a late one. The
** slowest cut takes about 4 of them on the slowest runner of ci.yml.
*/
constexpr uint32_t CUT_SECONDS = 30;
constexpr int CUT_LATE = 3;

int cut_pick(int count, char **words, const char *cut);

#endif
