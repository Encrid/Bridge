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

/*
** From closed on, the test build counts each call of Bridge that takes memory
** or a thread. The build that ships counts none.
*/
void cut_close(bool closed);
uint32_t cut_taken(void);

/*
** What the test build has of the operating system: the bytes of its reservations,
** and its events and threads. The build that ships gives 0.
*/
int64_t cut_held(void);
int32_t cut_lent(void);

int cut_pick(int count, char **words, const char *cut);

#endif
