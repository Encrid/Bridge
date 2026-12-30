/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_relisted.h"

const char *const BAG_NAMES[BAG_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };

uint32_t bag_mix(uint32_t seed, uint32_t k)
{
    uint32_t x = (seed ^ (k + 1) * 0x85ebca77u) * 0x9e3779b1u;

    x ^= x >> 15;
    x *= 0x2c1b3c6du;
    return (x ^ x >> 12);
}

static uint32_t fit(uint32_t at, uint32_t align)
{
    return ((at + align - 1) / align * align);
}

/* The bytes of a field, and where it starts if the field before it ends at at. */
static uint32_t measure_field(const bag_version_t *v, const bag_field_t *f,
    uint32_t *align)
{
    const uint32_t size = f->form == B_TEXTS ? 8 : bag_measure(v, f->of, align);

    if (f->form == B_TEXTS)
        *align = 4;
    return (f->count * size + (f->form == B_LIST ? 8 : 0));
}

uint32_t bag_measure(const bag_version_t *v, uint32_t of, uint32_t *align)
{
    uint32_t size = 0;
    uint32_t one = 1;

    *align = of == BAG_WIDE ? 8 : 4;
    if (of >= BAG_TYPES)
        return (*align);
    for (uint32_t i = 0; i < v->t[of].count; i++) {
        const uint32_t len = measure_field(v, &v->t[of].f[i], &one);

        size = fit(size, one) + fit(len, one);
        *align = one > *align ? one : *align;
    }
    return (fit(size, *align));
}

static void add_leaf(bag_leaves_t *out, const bag_leaf_t *leaf)
{
    if (out->count < BAG_LEAVES)
        out->l[out->count] = *leaf;
    out->count++;
}

static void walk(const bag_version_t *v, const bag_leaf_t *from,
    bag_leaves_t *out)
{
    uint32_t at = from->at;
    uint32_t align = 1;

    if (from->of >= BAG_TYPES) {
        add_leaf(out, from);
        return;
    }
    for (uint32_t i = 0; i < v->t[from->of].count; i++) {
        const bag_field_t *f = &v->t[from->of].f[i];
        const uint32_t len = measure_field(v, f, &align);
        bag_leaf_t leaf = { bag_mix(from->path, f->name), fit(at, align),
            f->form, f->of, f->count };

        at = leaf.at + fit(len, align);
        if (f->form == B_LIST) {
            add_leaf(out, &leaf);
            continue;
        }
        leaf.count = 1;
        for (uint32_t k = 0; k < f->count; k++) {
            leaf.path = bag_mix(leaf.path, k);
            if (f->form == B_TEXTS)
                add_leaf(out, &leaf);
            else
                walk(v, &leaf, out);
            leaf.at += len / f->count;
        }
    }
}

/* The leaves of a type, in the order of their bytes. */
void bag_walk(const bag_version_t *v, uint32_t of, bag_leaves_t *out)
{
    out->count = 0;
    walk(v, &(bag_leaf_t){ .of = of, .count = 1 }, out);
}

const bag_leaf_t *bag_find(const bag_leaves_t *is, const bag_leaf_t *leaf)
{
    for (uint32_t i = 0; i < is->count; i++)
        if (is->l[i].path == leaf->path)
            return (&is->l[i]);
    return (nullptr);
}

static bool has_list(const bag_version_t *v, uint32_t of)
{
    for (uint32_t i = 0; of < BAG_TYPES && i < v->t[of].count; i++)
        if (v->t[of].f[i].form >= B_LIST || has_list(v, v->t[of].f[i].of))
            return (true);
    return (false);
}

/* Whether the values of a type have other bytes: a leaf at another place. */
bool bag_is_relaid(const bag_version_t *a, const bag_version_t *b, uint32_t of)
{
    static bag_leaves_t l[2];

    if (of >= BAG_TYPES)
        return (false);
    bag_walk(a, of, &l[0]);
    bag_walk(b, of, &l[1]);
    return (l[0].count != l[1].count || l[0].count > BAG_LEAVES || memcmp(l[0].l, l[1].l, l[0].count
        * sizeof(*l[0].l)));
}

/* Of 2 fields after each other, the first name begins as the second: f50, f5. */
static void draw_field(bags_t *x, uint32_t k, bag_field_t *f, rules_rng_t *r)
{
    static const enum bag_form FORMS[6] = { B_ONE, B_ARRAY, B_ARRAY, B_LIST,
        B_LIST, B_TEXTS };

    *f = (bag_field_t){ .form = FORMS[rules_below(r, 6)],
        .of = rules_below(r, 3) && k ? rules_below(r, k)
        : BAG_WORD + rules_below(r, BAG_ALL - BAG_WORD), .count = 1
        + rules_below(r, 3), .name = x->names % 2 ? x->names
        : 10 * (x->names + 1) };
    x->names++;
    if (f->form == B_ONE)
        f->count = 1;
    if (f->form == B_TEXTS)
        f->of = BAG_WORD;
}

/* No value is too large, and the items of a list have no list if it is flat. */
static bool fits(const bag_version_t *v, bool flat)
{
    static bag_leaves_t l;
    uint32_t align;

    for (uint32_t k = 0; k < BAG_TYPES; k++) {
        bag_walk(v, k, &l);
        if (l.count > BAG_LEAVES || bag_measure(v, k, &align) > BAG_SIZE)
            return (false);
        for (uint32_t i = 0; i < v->t[k].count; i++) {
            const bag_field_t *f = &v->t[k].f[i];

            if (f->form == B_LIST && (bag_measure(v, f->of, &align) > BAG_ITEM
                || (flat && has_list(v, f->of))))
                return (false);
        }
    }
    return (true);
}

/* A row that is off stays in a toggle, and a singleton stays one. */
static void move_type(bags_t *x, enum bridge_storage *storage, uint32_t k,
    rules_rng_t *r)
{
    if (*storage == BRIDGE_SINGLETON || (k < BAG_TYPES && x->off[k][2]))
        return;
    *storage = 1 + rules_below(r, 4);
    if (k < BAG_TYPES && x->lone[k] && rules_below(r, 3))
        *storage = BRIDGE_SINGLETON;
}

/*
** The last list of type k gets items of another type, often a struct for a struct,
** or it is an array from now on. No reload that is taken does the second.
*/
static void change_items(bag_type_t *t, uint32_t k, rules_rng_t *r)
{
    bag_field_t *f = &t->f[t->count - 1];

    while (f > t->f && f->form != B_LIST)
        f--;
    if (f->form != B_LIST)
        return;
    if (!rules_below(r, 4))
        f->form = B_ARRAY;
    else if (k && rules_below(r, 2))
        f->of = rules_below(r, k);
    else
        f->of = BAG_WORD + rules_below(r, BAG_ALL - BAG_WORD);
}

static void drop_field(bag_type_t *t, uint32_t i)
{
    if (i >= t->count || t->f[i].name < BAG_TYPES)
        return;
    t->f[i] = t->f[--t->count];
    t->f[t->count] = (bag_field_t){};
}

/* The first field of a type stays a word, so no type is empty. */
static void change_type(bags_t *x, bag_version_t *v, uint32_t k,
    rules_rng_t *r)
{
    bag_type_t *t = &v->t[k];
    const uint32_t way = rules_below(r, 8);
    const uint32_t i = rules_below(r, t->count);
    bag_field_t *f = &t->f[i];
    const bag_field_t keep = *f;

    if ((way == 0 || way == 7) && t->count < BAG_FIELDS)
        draw_field(x, k, &t->f[t->count++], r);
    if (way == 1) {
        drop_field(t, i + 1);
        drop_field(t, i);
    }
    if (way == 2) {
        *f = t->f[0];
        t->f[0] = keep;
    }
    if (way == 3 && f->form)
        f->count = 1 + rules_below(r, 3);
    if (way == 4)
        change_items(t, k, r);
    if (f->of < BAG_TYPES && f->of >= k)
        f->of = BAG_WORD;
    if (way == 5 || way == 6)
        move_type(x, &v->storage[k], k, r);
}

/* A loss with no room would make the refusal of it one with no cause. */
static void add_loss(bags_t *x, const char *name)
{
    if (x->loss_count == BAG_LOSSES) {
        printf("relisted: more than %u losses, which have no room\n",
            BAG_LOSSES);
        (void)fflush(stdout);
        abort();
    }
    (void)snprintf(x->losses[x->loss_count++], sizeof(*x->losses), "%s",
        name);
}

/* The fields that a value of a type loses, by their names at each depth. */
static void find_losses(bags_t *x, const bag_version_t *was,
    const bag_version_t *next, uint32_t k, const char *path)
{
    for (uint32_t i = 0; i < was->t[k].count; i++) {
        const bag_field_t *f = &was->t[k].f[i];
        const bag_field_t *g = nullptr;
        const bool lists = f->form >= B_LIST || has_list(was, f->of);
        char name[40];

        for (uint32_t n = 0; n < next->t[k].count; n++)
            if (next->t[k].f[n].name == f->name)
                g = &next->t[k].f[n];
        (void)snprintf(name, sizeof(name), "%s.f%u", path, f->name);
        if (g && f->form == B_LIST) {
            if (g->form != f->form || g->count != f->count || g->of != f->of
                || bag_is_relaid(was, next, f->of))
                x->why |= B_OTHER;
            x->arrayed = x->arrayed || g->form == B_ARRAY;
            continue;
        }
        if ((!g || g->count < f->count) && lists)
            x->why |= B_LOST;
        else if (!g || g->count < f->count)
            add_loss(x, name);
        if (g && f->of < BAG_TYPES)
            find_losses(x, was, next, f->of, name);
    }
}

/* The config lacks the last loss, or the 2 last ones if they are of 1 type. */
static void lack(bags_t *x, bool both)
{
    const char *last = x->losses[--x->loss_count];

    if (!both || !x->loss_count || strncmp(x->losses[x->loss_count - 1], last,
        strlen(BAG_NAMES[0]))) {
        (void)snprintf(x->lacks, sizeof(x->lacks), "would lose '%s'. A reload ",
            last);
        return;
    }
    x->loss_count--;
    (void)snprintf(x->lacks, sizeof(x->lacks), "would lose '%s', '%s'. A "
        "reload ", x->losses[x->loss_count], last);
}

/* The causes of a refusal, and the losses. The config can lack 1 or 2 of them. */
static void expect(bags_t *x, const bag_version_t *was,
    const bag_version_t *next, rules_rng_t *r)
{
    x->why = fits(next, true) ? 0 : B_DEEP;
    x->loss_count = 0;
    x->arrayed = false;
    for (uint32_t k = 0; k < BAG_TYPES; k++)
        find_losses(x, was, next, k, BAG_NAMES[k]);
    if (x->loss_count && !rules_below(r, 3)) {
        x->why |= B_LOSES;
        lack(x, rules_below(r, 2));
    }
}

/* The first version. A type with 1 row can be a singleton, now or later. */
void bag_start(bags_t *x, rules_rng_t *r)
{
    bag_version_t *v = &x->v[0];

    do {
        x->names = BAG_TYPES;
        v->constants = 1 + rules_below(r, 2);
        for (uint32_t k = 0; k <= BAG_TYPES; k++)
            v->storage[k] = 1 + rules_below(r, 4);
        for (uint32_t k = 0; k < BAG_TYPES; k++) {
            v->t[k] = (bag_type_t){ .f = { { B_ONE, BAG_WORD, 1, k } },
                .count = 1 };
            for (uint32_t i = rules_below(r, BAG_FIELDS); i; i--)
                draw_field(x, k, &v->t[k].f[v->t[k].count++], r);
        }
    } while (!fits(v, true));
}

/*
** Each reload changes something, or goes back. One that has to be taken
** can go back too. A constant of an enum never goes.
*/
void bag_change(bags_t *x, bool back, bool taken, rules_rng_t *r)
{
    const bag_version_t *was = &x->v[x->now];
    bag_version_t *v = &x->v[x->now + 1];
    bool stays;

    do {
        *v = x->v[x->now - back];
        v->constants = was->constants;
        for (uint32_t k = 0; k < BAG_TYPES; k++)
            if (was->storage[k] == BRIDGE_SINGLETON)
                v->storage[k] = BRIDGE_SINGLETON;
        for (uint32_t k = 0; !back && k <= BAG_TYPES; k++) {
            if (!rules_below(r, 3))
                continue;
            if (k < BAG_TYPES)
                change_type(x, v, k, r);
            else if (rules_below(r, 2) && v->constants < 4)
                v->constants++;
            else
                move_type(x, &v->storage[k], k, r);
        }
        expect(x, v, was, r);
        stays = !(x->why & (B_LOST | B_OTHER));
        expect(x, was, v, r);
    } while (!fits(v, false) || (!back && (!memcmp(v, was, sizeof(*v))
        || (taken && !stays)
        || (x->why && (taken || !rules_below(r, 3))))));
}
