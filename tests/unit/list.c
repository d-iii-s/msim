#include <stddef.h>
#include <pcut/pcut.h>

#include "../../src/list.h"

PCUT_INIT

PCUT_TEST_SUITE(lists);

static list_t list;
static item_t first;
static item_t second;
static item_t third;

PCUT_TEST_BEFORE
{
    list_init(&list);
    item_init(&first);
    item_init(&second);
    item_init(&third);
}

/** Check that the list contains the three items when followed in both directions */
static void check_three_items(void)
{
    PCUT_ASSERT_EQUALS(&first, list.head);
    PCUT_ASSERT_EQUALS(&second, first.next);
    PCUT_ASSERT_EQUALS(&third, second.next);
    PCUT_ASSERT_NULL(third.next);

    PCUT_ASSERT_EQUALS(&third, list.tail);
    PCUT_ASSERT_EQUALS(&second, third.prev);
    PCUT_ASSERT_EQUALS(&first, second.prev);
    PCUT_ASSERT_NULL(first.prev);
}

PCUT_TEST(insert_after_last_item)
{
    list_append(&list, &first);
    list_append(&list, &second);
    list_insert_after(&second, &third);

    check_three_items();
}

PCUT_TEST(insert_between_items)
{
    list_append(&list, &first);
    list_append(&list, &third);
    list_insert_after(&first, &second);

    check_three_items();
}

PCUT_TEST(remove_item_after_inserted_item)
{
    list_append(&list, &first);
    list_append(&list, &third);
    list_insert_after(&first, &second);
    list_remove(&list, &third);

    PCUT_ASSERT_EQUALS(&second, first.next);
    PCUT_ASSERT_NULL(second.next);
    PCUT_ASSERT_EQUALS(&second, list.tail);
}

PCUT_EXPORT(lists);
