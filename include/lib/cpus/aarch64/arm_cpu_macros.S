/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef ARM_CPU_MACROS_S
#define ARM_CPU_MACROS_S

/* Each imp def trap handler pointer is 8 handlers * 8 bytes. */
#define IMP_DEF_TRAP_HANDLER_LIST_SIZE  (64)

/* Instruction Patch Register Mappings */
#define	CPUPSELR_EL3			S3_6_C15_C8_0
#define	CPUPCR_EL3			S3_6_C15_C8_1
#define	CPUPOR_EL3			S3_6_C15_C8_2
#define	CPUPMR_EL3			S3_6_C15_C8_3
#define	CPUPOR2_EL3			S3_6_C15_C8_4
#define	CPUPMR2_EL3			S3_6_C15_C8_5

/*
* setup_instruction_patch
*
* This macro configures an instruction patch in a CPU.
*
* Arguments
*   opcode     The opcode to trap.
*   mask       Mask to apply to the opcode.
*   config     Trap configuration xword.
*   slot       Patch slot index to configure.
*   opcode2    Patch slots 0 and 1 have a 2nd set of opcode/mask registers
*              for more flexibility in triggering the patch.
*   mask2      See opcode2 description.
*
* Clobbers
*   x0
*/
.macro setup_instruction_patch opcode mask config slot opcode2=0 mask2=0
 /* Before anything else, the patch slot reg must be written. */
 mov	x0, #\slot
 msr	CPUPSELR_EL3, x0

 /* See if we are using opcode2 and mask2. */
.if \opcode2 && \mask2

.if \slot > 1
.error "Opcode2/Mask2 supported only on slots 0 and 1!"
.endif

 ldr 	x0, =\opcode2
 msr	CPUPOR2_EL3, x0

 ldr	x0, =\mask2
 msr	CPUPMR2_EL3, x0
.endif

 ldr 	x0, =\opcode
 msr	CPUPOR_EL3, x0

 ldr	x0, =\mask
 msr	CPUPMR_EL3, x0

 ldr	x0, =\config
 msr	CPUPCR_EL3, x0

 /* No ISB here since errata framework does ISB. */
.endm

/*
 * declare_imp_def_trap_dispatcher
 *
 * If a CPU needs to use multiple instruction traps simultaneously, it can
 * instantiate an implementation defined trap dispatcher using this macro.
 * This enables multiple patch slots to generate instruction traps and routes
 * them to the appropriate handler, as well as provides a macro to configure
 * these traps in the assembly CPU libraries (setup_multiple_imp_def_trap).
 *
 * In systems that do not need to manage multiple traps, the handler can be
 * installed in the E_HANDLER slot in cpu ops instead, and the trap can be
 * configured with the setup_instruction_patch macro instead.
 */
 .macro	declare_imp_def_trap_dispatcher name:req
 .data
 .align 8
handlers_\name:
 .space	IMP_DEF_TRAP_HANDLER_LIST_SIZE

func \name
#if IMAGE_BL31
        /* Load the CPU-specific handlers list address. */
        ldr	x0, =handlers_\name

        /* ESR_EL3.ISS contains patch slot in lowest 3 bits. */
        mrs     x1, ESR_EL3
        ubfx	x1, x1, #ESR_ISS_SHIFT, #3

        /* Multiply patch slot by 8 to get offset into handler array. */
        lsl     x1, x1, #3
        add     x1, x0, x1
        ldr     x1, [x1]

        /* Branch without link so ret will take us back to the caller. */
        br     	x1
#endif
endfunc \name
.endm

/*
* setup_multiple_imp_def_trap
*
* This macro configures and installs an instruction patch trap handler. It is a
* macro intended to be used in the CPU lib files to avoid branches. This must
* only be used with a trap dispatcher, for cores with only a single trap in use
* the setup_instruction_patch macro should be used and the handler installed
* directly into the cpu ops structure.
*
* Arguments
*   opcode     The opcode to trap.
*   mask       Mask to apply to the opcode.
*   config     Trap configuration xword.
*   slot       Patch slot index to configure.
*   handler    Function pointer to the trap handler. Can only clobber x0-x7 as
*              minimal context is saved in the trap handlinfg code path.
*   data       Data structure containing the trap dispatcher config and
*              handlers. This is declared as a part of the
*              declare_imp_def_trap_dispatcher macro above.
*   opcode2    Patch slots 0 and 1 have a 2nd set of opcode/mask registers
*              for more flexibility in triggering the patch.
*   mask2      See opcode2 description.
*
* Clobbers
*   x0, x1
*/
.macro setup_multiple_imp_def_trap opcode mask config slot handler data opcode2=0 mask2=0
 /* This is just an instruction patch with trap enabled in config. */
 setup_instruction_patch \opcode \mask \config \slot \data \opcode2 \mask2

 /* Store the trap handler pointer. */
 mov	x0, #\slot
 ldr	x1, =\data
 lsl     x0, x0, #3 /* multiply by 8 */
 add     x1, x1, x0
 ldr	x0, =\handler
 str	x0, [x1]
.endm

#endif /* ARM_CPU_MACROS_S */
