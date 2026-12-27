#include <stdint.h>
#include <pcut/pcut.h>

#include "../../src/debug/breakpoint.h"
#include "../../src/physmem.h"

PCUT_INIT

PCUT_TEST_SUITE(memory_breakpoints);

#define MEMORY_START 0x1000

static uint8_t memory[FRAME_SIZE] __attribute__((aligned(8)));

static physmem_area_t area = {
    .type = MEMT_MEM,
    .writable = true,
    .start = ADDR2FRAME(MEMORY_START),
    .count = 1,
    .data = memory
};

PCUT_TEST_BEFORE
{
    physmem_wire(&area);
}

PCUT_TEST_AFTER
{
    physmem_breakpoint_remove_filtered(BREAKPOINT_FILTER_ANY);
    physmem_unwire(&area);
}

/** Add a breakpoint for all accesses to the given region */
static physmem_breakpoint_t *watch(ptr36_t addr, len36_t size)
{
    physmem_breakpoint_add(addr, size, BREAKPOINT_KIND_SIMULATOR, ACCESS_FILTER_ANY);
    return (physmem_breakpoint_t *) physmem_breakpoints.head;
}

PCUT_TEST(access_to_the_same_region)
{
    physmem_breakpoint_t *breakpoint = watch(0x1008, 4);

    physmem_read32(0, 0x1008, true);
    PCUT_ASSERT_INT_EQUALS(1, breakpoint->hits);

    physmem_write32(0, 0x1008, 0, true);
    PCUT_ASSERT_INT_EQUALS(2, breakpoint->hits);
}

PCUT_TEST(access_to_a_part_of_the_region)
{
    physmem_breakpoint_t *breakpoint = watch(0x1008, 8);

    physmem_read8(0, 0x1008, true);
    physmem_read16(0, 0x100a, true);
    physmem_read32(0, 0x100c, true);
    physmem_read8(0, 0x100f, true);
    PCUT_ASSERT_INT_EQUALS(4, breakpoint->hits);
}

PCUT_TEST(region_inside_a_wider_access)
{
    physmem_breakpoint_t *breakpoint = watch(0x100b, 1);

    physmem_read16(0, 0x100a, true);
    PCUT_ASSERT_INT_EQUALS(1, breakpoint->hits);

    physmem_read32(0, 0x1008, true);
    PCUT_ASSERT_INT_EQUALS(2, breakpoint->hits);

    physmem_write64(0, 0x1008, 0, true);
    PCUT_ASSERT_INT_EQUALS(3, breakpoint->hits);
}

PCUT_TEST(access_next_to_the_region)
{
    physmem_breakpoint_t *breakpoint = watch(0x1008, 4);

    physmem_read8(0, 0x1007, true);
    physmem_read32(0, 0x1004, true);
    physmem_read64(0, 0x1000, true);

    physmem_read8(0, 0x100c, true);
    physmem_read32(0, 0x100c, true);
    physmem_read64(0, 0x1010, true);
    PCUT_ASSERT_INT_EQUALS(0, breakpoint->hits);
}

PCUT_EXPORT(memory_breakpoints);
