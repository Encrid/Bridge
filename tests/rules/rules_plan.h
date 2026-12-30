/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_PLAN_H
    #define TEST_RULES_PLAN_H

    #include "rules.h"

/*
** A world of the module planned, which declares what its settings plan: a
** list "plan" of texts, one statement each.
** - t <sum> <storage> <size> <align> <name> <descriptor>: a kind, plus 8 to
**   keep at a destroy, 16 to skip a clone, 32 times the place of on_unload,
**   and 128 times a layout of tests/modules/played.h.
** - s <phase> <terms> <before> <changes>: the system sa, sb, ... in order,
**   which says "ran" with the rows that its query walks, at its place, and
**   "strange memory" if the row of its access is not as its terms, an entry
**   of the index names no place, a bound of the header is wrong, or the last
**   barrier did not empty the scratch arena or an observer slot. With a
**   target term, it says the count of its ids, and the sum of their indices.
** - o <events> <terms> <before> <changes> <attach>: the observer oa, ob,
**   ... in order, which says "told <k>" for each trigger, "removed <k>"
**   with the mask and the first 4 bytes of a removed value, and attaches
**   the type of attach, zero, to each entity that entered it. For the event
**   of a message, attach is the type of the message.
** - x <phase> <type> <drops> <answer>: a system in order, exclusive, and
**   skipped with no row of its type. It says "ran" with its rows, destroys
**   them if drops is 1, and answers 0, a failure of 3 (1), BRIDGE_END (2) or
**   BRIDGE_AGAIN (3).
** - v <phase> <type> <before> <add>: a system in order, exclusive, that
**   filters its type by BRIDGE_CHANGED. It says "ran" with its rows, gives the
**   type add to its first entity, says "gave" with it, and says "ran" again.
** - p <on_unload>: the policy of the types that the next lines declare.
** - f <name> <size>: finds a type, as api->find does. With a size that is
**   not 0, it has a place in the plan as one of the letter t.
** - g <count> <stem> <kept> <gives>: the system sa finds the types <stem>0,
**   <stem>1, ... at each run, and says "found" with how many gave a slot. If
**   gives is 1, each slice of a split system gives the first type of the plan
**   to a new entity. If it is 2, the observer oa finds them, and not sa. If it
**   is 3, both are so.
** - l 1: each system of the letter s says "led" too, with the first 4
**   types that have a column in its first span, as bits. With l 2, it says
**   "carried" with the count of the entities that have the first type. With
**   l 3, it says "owned" with the owned ranges and the sum of their bytes.
**   With l 8, it says "seen" with a digest of each value that its query gives.
**   With l 7, shutdown says that. With l 9, shutdown says "worth" with how
**   many rows have a column of the first type, and the sum of their values. With l 4, init and each system say "head" with the size of the header,
**   and the slice and 65536 times the slices that follow it, and "given" with
**   the place and the count of the settings. Init says "word" with some
**   places of the header too, and what is there.
** - a <run> <changes>: the actor ca or cb, a system of the phase update of a
**   kind of enum bridge_run. It runs after the actor before it.
** - c <actor> <run> <calls>: what an actor calls at a run of it, from 1, 4
**   numbers for each call: planned_play of tests/modules/planned_play.c. An
**   actor says "made" with each new id, and "holders" with a count and a sum.
** - r <kind> <place> <answers>: what each run of a system, kind 0, of an
**   observer, kind 1, or of one of enum planned_actor, kind 2, does:
**   planned_answer of tests/modules/planned_answer.c.
** - i <ids>: the generation and the index of each entity of before, which
**   the calls of the plan name by their turns, before those that they make.
** - q <events> <idle> <run> <count> <terms>: a system, or an observer, with
**   terms of 4 numbers that go over as they are:
**   tests/modules/planned_state_raw.c.
** - b <events> <name> <phase> <terms> <changes> <count> <before> <count>: a
**   system, or an observer, with lists of slots that go over as they are:
**   tests/modules/planned_state_raw.c.
** - k <phase> <run> <terms> <before> <changes>: a system in order, of a kind
**   of enum bridge_run. It says "ran" as the system of the letter s.
** - d <kind> <on_unload> <storage> <on_destroy> <on_clone> <size> <align>
**   <zero> <name> <descriptor>: a type whose numbers go over as they are.
**   The byte of the name before the place zero is 0, if that is not 0. The
**   name "-" is an empty one.
** - e <entry> <delta> <stated> <slot> <id> <at> <len> <at 2> <len 2>
**   <extra> <name>: 1 call of an entry, with places that can be wrong:
**   tests/modules/planned_call_raw.c. The first run of ca makes them again.
** - z <token> <first> <last> <index> <generation>: how init or reload, and
**   shutdown end: tests/modules/planned_end.c.
** - n <skips>: the systems of the letter s after it are skipped while they
**   are idle, 1, or not, 0, or destroy what they walk, 2. With 3, each slice
**   destroys its part of that. With 4 <count> <bytes> <bits>, an exclusive
**   system makes so many entities, and says "grown":
**   tests/modules/planned_grow.c.
** - m <bytes> <writes>: takes the bytes of the share, and writes 1 in each. If
**   writes is 1, the system sa writes 4 to 7 of them at each run.
** - w <at> <count> <flips>: at each run, the system sa writes the count of the
**   list at a byte of its first type, in each row of its first table. With
**   flips, it also changes the first item of the list of row 0, or of a
**   singleton, if it is in a block.
** - j <lines>: 5 numbers for each line: an observer or 0, a system, a level,
**   the place of the text from the start of the scratch arena, and its length.
**   The system sa writes them in the ring as they are, and a level of 256
**   sets the head of the ring to the place:
**   tests/modules/planned_lines.c.
** - h <when> <entry> <words>: 1 late call of alloc or of find, in the system sa
**   or in shutdown: tests/modules/planned_late.c.
** - y <type>: the module says "acts", if no line before was refused.
** - u <bytes> <elements> <nanos> <units> <rest>: the module uses so much of
**   what a limit can bound: tests/modules/planned_use.c.
** A list is "-", or numbers that a comma parts. A term is
** <type>.<access>.<operator>, and a target term adds 16 times its field to its
** operator. A term adds 256 times a count to its access: it comes so many times
** more. A type, a system and an observer are each named by their place in the
** plan.
*/
constexpr uint32_t PLAN_LINES = 32;
constexpr uint32_t PLAN_LINE = 320;
constexpr uint32_t PLAN_SPAWNS = 128;
constexpr uint32_t PLAN_HEARD = 512;

/*
** A record, and in ended the barriers that the trace of this thread saw end
** before it.
*/
typedef struct {
    char text[PLAN_LINE];
    char system[40];
    char identity[40];
    uint32_t arg[2];
    uint32_t place;
    uint32_t barriers;
    uint32_t ended;
    uint32_t len;
    uint8_t level;
} plan_record_t;

typedef struct {
    plan_record_t r[PLAN_HEARD];
    uint32_t count;
    char error[PLAN_LINE];
    uint32_t strange;
    char full[64];
} plan_heard_t;

typedef struct {
    char lines[PLAN_LINES][PLAN_LINE];
    uint32_t count;
} plan_t;

/*
** A module with settings of its own has the setting "plan" among them. One
** that fails stops the world as it stops. The function state changes its
** config as the last step.
*/
typedef struct {
    const char *identity;
    const char *file;
    const char *const *grants;
    uint32_t grant_count;
    const char *const *reads;
    uint32_t read_count;
    const char *const *losses;
    uint32_t loss_count;
    int64_t failures;
    uint8_t split;
    bool pinned;
    int64_t spawns;
    const char *config;
    const bridge_setting_t *settings;
    uint32_t setting_count;
    bool fails;
    bool reload;
    bool guarded;
    void (*state)(bridge_module_config_t *cfg, void *ud);
    void *ud;
} plan_module_t;

/*
** A wide world has sparse sets, direct-indexed types, references and, if not
** untracked, stamps. A roomy one is wide, with room for 8 types of each
** storage layout. The function set changes the config as the last step. From
** plan_open to plan_close it holds the library of the module planned open, so a
** load does not read the file again. An aged world passed the tick 2^31.
*/
typedef struct {
    host_t h;
    void (*set)(host_t *h, void *ud);
    void *ud;
    const bridge_order_t *order;
    uint32_t order_count;
    uint32_t passes;
    uint64_t columns;
    int64_t sets;
    bridge_clock_fn_t clock;
    int64_t gap;
    bool profile;
    bool wide;
    bool roomy;
    bool untracked;
    bool filled;
    bool aged;
    void *held;
} plan_world_t;

extern plan_heard_t plan_heard;
extern thread_local uint32_t plan_ended;

/*
** Each world of a vast seed has a budget of far more tables than it uses. It
** counts the roomy worlds of a part, and those of them that are vast. Each
** world of a far seed has a module more, whose 62 types come first. So the types
** of a plan lie in 2 words of each set of types. A part that counts the types or
** the modules says that it leaves: then this module goes after the first load.
*/
constexpr uint32_t PLAN_FILLS = 62;

typedef struct {
    bool vast;
    bool far;
    bool leaves;
    uint64_t all;
    uint64_t wide;
} plan_room_t;

extern plan_room_t plan_room;

/*
** The libraries that the worlds of a part load stay open from the first world
** on, as the system needs more time to open them than Bridge to load a module.
** The end of the part closes them, and so does the start of a vast seed.
*/
/*
** Where the native modules keep their memory: the one of before the first phase
** of a world, of its end, and of a world while other worlds run beside it.
*/
enum plan_slot : uint32_t { PLAN_FIRST, PLAN_LAST, PLAN_BESIDE };

void plan_drop_libraries(void);
void plan_turn_libraries(enum plan_slot slot, bool back);

/* An artifact with the plan in its settings, which name each other. */
typedef struct {
    bridge_value_t items[PLAN_LINES];
    bridge_setting_list_t list;
    bridge_setting_t s;
    bridge_artifact_t a;
} plan_stated_t;

int plan_open(plan_world_t *p);
void plan_close(plan_world_t *p);
void plan_state(plan_stated_t *s, const plan_world_t *p, const plan_t *plan,
    const plan_module_t *m);
int plan_load(plan_world_t *p, const plan_t *plan, const plan_module_t *m);

int plan_leave(plan_world_t *p);

int plan_open_seeded(plan_world_t *p);
uint32_t plan_find_type(bridge_world_t *w, const char *name);
bool plan_is_stopped(bridge_world_t *w, const char *identity);

/*
** 2 modules, pa and pb. The files of an instance and of the next one differ, so
** each has its own library.
*/
extern const char *const plan_who[2];

plan_module_t plan_pair(uint32_t i, bool next);
int plan_reload(plan_world_t *p, const plan_t *plan, const plan_module_t *m,
    uint32_t count);
bool plan_open_one(plan_world_t *w, uint32_t i, const plan_t *p, uint64_t *ids,
    uint32_t count);

void plan_add(plan_t *p, const char *format, ...);
void plan_hear(void *ud, const bridge_record_t *r);
void plan_trace(void *ud, const bridge_trace_t *t);
void plan_forget(void);
bool plan_said(const char *text);
uint32_t plan_count_text(const char *text);
uint32_t plan_count_said(const char *text, const char *identity);
uint32_t plan_find_told(const plan_heard_t *h, const char *told, uint64_t id,
    uint32_t *name);
bool plan_read_missing(const char *text, char *name, size_t len);

#endif
