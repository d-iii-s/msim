/*
 * Copyright (c) 2026 Lubomir Bulej
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  RISC-V Table of functions implementing the instructions
 *
 */

#include <stdbool.h>
#include <stdint.h>

#include "instr.h"

#if XLEN == 64
#define rv_instr_decode rv64_instr_decode
#elif XLEN == 32
#define rv_instr_decode rv32_instr_decode
#endif

/**
 * @brief Decode and execute an instruction
 *
 * Implements table entries for instructions whose function depends on fields that
 * are not a part of the table index.
 */
static rv_exc_t decode_and_execute(rv_cpu_t *cpu, rv_instr_t instr)
{
    return rv_instr_decode(instr)(cpu, instr);
}

/** Lowest bits of the opcode, which are set in all supported instructions */
#define OPCODE_FIXED_BITS 2
#define OPCODE_FIXED_MASK ((1 << OPCODE_FIXED_BITS) - 1)

/** Widths of the instruction fields in the table index, without the fixed bits of the opcode */
#define OPCODE_BITS 5
#define FUNCT3_BITS 3
#define FUNCT7_BITS 7

#define OPCODE_COUNT (1 << OPCODE_BITS)
#define FUNCT3_COUNT (1 << FUNCT3_BITS)
#define FUNCT7_COUNT (1 << FUNCT7_BITS)

/**
 * @brief Functions implementing the instructions, indexed by opcode, funct3 and funct7
 *
 * The table depends only on the instruction word, which is read from memory in every
 * step, so there is nothing to update when the code in memory changes.
 */
static rv_instr_func_t instr_table[FUNCT7_COUNT * FUNCT3_COUNT * OPCODE_COUNT];

static inline unsigned int instr_table_index(rv_instr_t instr)
{
    return (instr.r.funct7 << (FUNCT3_BITS + OPCODE_BITS)) | (instr.r.funct3 << OPCODE_BITS) | (instr.r.opcode >> OPCODE_FIXED_BITS);
}

static void instr_table_init(void)
{
    // The table is shared by all processors
    static bool initialized = false;
    if (initialized) {
        return;
    }

    for (unsigned int funct7 = 0; funct7 < FUNCT7_COUNT; funct7++) {
        for (unsigned int funct3 = 0; funct3 < FUNCT3_COUNT; funct3++) {
            for (unsigned int i = 0; i < OPCODE_COUNT; i++) {
                unsigned int opcode = (i << OPCODE_FIXED_BITS) | OPCODE_FIXED_MASK;

                rv_instr_t instr = { .val = 0 };
                instr.r.funct7 = funct7;
                instr.r.funct3 = funct3;
                instr.r.opcode = opcode;

                // Privileged instructions also differ in rs2, LR requires rs2 to be zero
                bool is_priv = (opcode == rv_opcSYSTEM) && (funct3 == rv_funcPRIV);
                bool is_amo = (opcode == rv_opcAMO);

                instr_table[instr_table_index(instr)] = (is_priv || is_amo) ? decode_and_execute : rv_instr_decode(instr);
            }
        }
    }

    initialized = true;
}

/**
 * @brief Return the function implementing the given instruction
 */
static inline rv_instr_func_t instr_table_get(rv_instr_t instr)
{
    if ((instr.r.opcode & OPCODE_FIXED_MASK) != OPCODE_FIXED_MASK) {
        return rv_illegal_instr;
    }

    return instr_table[instr_table_index(instr)];
}
