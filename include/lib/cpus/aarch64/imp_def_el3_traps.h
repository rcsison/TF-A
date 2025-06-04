/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef IMP_DEF_EL3_TRAPS_H
#define IMP_DEF_EL3_TRAPS_H

/*
 * Size of the handler + opcode/mask arrays when ISS field contains slot
 *
 * Each handler pointer is 8 bytes, so size is slots * 8.
 */
#define EL3_TRAP_DATA_SIZE_ISS(slots)		((slots) * 8)

/*
 * Size of handler + opcode/mask arrays when ISS field is empty
 *
 * Older cores do not put the patch slot in the ECR_EL3.ISS field so we have to
 * store an array containing opcodes and masks to figure out what instruction
 * caused a trap. These CPUs can have either 4 or 8 patch slots, each handler
 * pointer is 8 bytes, and each opcode/mask pair is 2 4 byte values. Since each
 * patch slot has 2 opcode and 2 mask regs, it is multiplied by 2 again.
 */
#define EL3_TRAP_DATA_SIZE_NO_ISS(slots)	(((slots) * 8) + \
                                                ((slots) * 4 * 2 * 2))

/* Instruction Patch Registers */
#define	CPUPSELR_EL3			S3_6_C15_C8_0
#define	CPUPCR_EL3			S3_6_C15_C8_1
#define	CPUPOR_EL3			S3_6_C15_C8_2
#define	CPUPMR_EL3			S3_6_C15_C8_3
#define	CPUPOR2_EL3			S3_6_C15_C8_4
#define	CPUPMR2_EL3			S3_6_C15_C8_5

#endif /* IMP_DEF_EL3_TRAPS_H */
