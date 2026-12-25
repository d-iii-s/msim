/*
 * Copyright (c) 2008 Martin Decky
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 */

#ifndef LIST_H_
#define LIST_H_

#include <stddef.h>

/* Forward declaration */
struct item;

/** A doubly linked list
 *
 */
typedef struct list {
    /** The first item on the list or NULL if empty. */
    struct item *head;

    /** The last item on the list or NULL if empty. */
    struct item *tail;
} list_t;

/** An item of a doubly linked list
 *
 * The item should be first in listable structures.
 *
 */
typedef struct item {
    /** The list that we currently belong to. */
    struct list *list;

    /** The next item on the list or NULL if first. */
    struct item *prev;

    /** The previous item on the list or NULL if last. */
    struct item *next;
} item_t;

/** Statically initialize a list.
 *
 */
#define LIST_INITIALIZER \
    { \
        .head = NULL, .tail = NULL \
    }

#define for_each(list, member, type) \
    for ((member) = (type *) (list).head; \
            (member) != NULL; \
            (member) = (type *) (member)->item.next)

/** Get the structure that contains the given item as the given member */
#define list_item(item, type, member) \
    ((type *) ((char *) (item) - offsetof(type, member)))

/** Get the structure that contains the given item, or NULL if there is no item */
#define list_item_or_null(item, type, member) \
    ((item) != NULL ? list_item(item, type, member) : NULL)

/** Iterate over the structures in a list
 *
 * Unlike for_each, the item can be any member of the structure, which allows
 * structures to be in more than one list.
 *
 * @param list     The list to iterate over.
 * @param type     Type of the structures in the list.
 * @param member   Name of the member with the item for this list.
 * @param iterator Name of the variable for the current structure, which is
 *                 declared by the macro.
 *
 */
#define list_foreach(list, type, member, iterator) \
    for (type *iterator = list_item_or_null((list).head, type, member); \
            iterator != NULL; \
            iterator = list_item_or_null(iterator->member.next, type, member))

#define is_empty(list) ((list)->head == NULL && (list)->tail == NULL)

extern void list_init(list_t *);
extern void item_init(item_t *);
extern void list_append(list_t *, item_t *);
extern void list_push(list_t *, item_t *);
extern void list_remove(list_t *, item_t *);
extern void list_insert_after(item_t *, item_t *);

#endif
