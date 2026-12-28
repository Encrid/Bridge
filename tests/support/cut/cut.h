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
** The seconds that a seed of a run with a cut can take, and the status of a late
** one. So a run gets more time with each of its seeds.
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
** the bytes of its blocks, and its events and threads. The build that ships
** gives 0.
*/
int64_t cut_held(void);
int64_t cut_heap(void);
int32_t cut_lent(void);

/*
** From now on the test build refuses each block of more bytes than most, and 0
** ends that. Gives whether this build can. cut_refused gives the bytes of the
** blocks that it refused.
*/
bool cut_limit(uint64_t most);
uint64_t cut_refused(void);

/* The next seed of a run begins, and its time too. */
void cut_begin(void);

/*
** From now on, or no longer, a reservation of 1 GiB or more has memory only for
** its first and its last MiB. Gives whether this build can.
*/
bool cut_hollow(bool hollow);

/* Whether this is the test build, which can do all of this. */
bool cut_can(void);

int cut_pick(int count, char **words, const char *cut);

#endif
