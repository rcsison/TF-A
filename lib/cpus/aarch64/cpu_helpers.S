/*
 * Copyright (c) 2014-2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <asm_macros.S>
#include <assert_macros.S>
#include <common/bl_common.h>
#include <common/debug.h>
#include <cpu_macros.S>
#include <lib/cpus/cpu_ops.h>
#include <lib/cpus/errata.h>
#include <lib/el3_runtime/cpu_data.h>

	/*
	 * Initializes the cpu_ops_ptr if not already initialized
	 * in cpu_data. This can be called without a runtime stack, but may
	 * only be called after the MMU is enabled.
	 * clobbers: x0 - x6, x10
	 */
	.globl	init_cpu_ops
func init_cpu_ops
	mrs	x6, tpidr_el3
	ldr	x0, [x6, #CPU_DATA_CPU_OPS_PTR]
	cbnz	x0, 1f
	mov	x10, x30
	bl	get_cpu_ops_ptr
	str	x0, [x6, #CPU_DATA_CPU_OPS_PTR]!
	mov x30, x10
1:
	ret
endfunc init_cpu_ops

#if defined(IMAGE_BL31) && CRASH_REPORTING
	/*
	 * The cpu specific registers which need to be reported in a crash
	 * are reported via cpu_ops cpu_reg_dump function. After a matching
	 * cpu_ops structure entry is found, the correponding cpu_reg_dump
	 * in the cpu_ops is invoked.
	 */
	.globl	do_cpu_reg_dump
func do_cpu_reg_dump
	mov	x16, x30

	/* Get the matching cpu_ops pointer */
	bl	get_cpu_ops_ptr
	cbz	x0, 1f

	/* Get the cpu_ops cpu_reg_dump */
	ldr	x2, [x0, #CPU_REG_DUMP]
	cbz	x2, 1f
	blr	x2
1:
	mov	x30, x16
	ret
endfunc do_cpu_reg_dump
#endif

	/*
	 * The below function returns the cpu_ops structure matching the
	 * midr of the core. It reads the MIDR_EL1 and finds the matching
	 * entry in cpu_ops entries. Only the implementation and part number
	 * are used to match the entries.
	 *
	 * If cpu_ops for the MIDR_EL1 cannot be found and
	 * SUPPORT_UNKNOWN_MPID is enabled, it will try to look for a
	 * default cpu_ops with an MIDR value of 0.
	 * (Implementation number 0x0 should be reserved for software use
	 * and therefore no clashes should happen with that default value).
	 *
	 * Return :
	 *     x0 - The matching cpu_ops pointer on Success
	 *     x0 - 0 on failure.
	 * Clobbers : x0 - x5
	 */
	.globl	get_cpu_ops_ptr
func get_cpu_ops_ptr
	/* Read the MIDR_EL1 */
	mrs	x2, midr_el1
	mov_imm	x3, CPU_IMPL_PN_MASK

	/* Retain only the implementation and part number using mask */
	and	w2, w2, w3

	/* Get the cpu_ops end location */
	adr_l	x5, (__CPU_OPS_END__ + CPU_MIDR)

	/* Initialize the return parameter */
	mov	x0, #0
1:
	/* Get the cpu_ops start location */
	adr_l	x4, (__CPU_OPS_START__ + CPU_MIDR)

2:
	/* Check if we have reached end of list */
	cmp	x4, x5
	b.eq	search_def_ptr

	/* load the midr from the cpu_ops */
	ldr	x1, [x4], #CPU_OPS_SIZE
	and	w1, w1, w3

	/* Check if midr matches to midr of this core */
	cmp	w1, w2
	b.ne	2b

	/* Subtract the increment and offset to get the cpu-ops pointer */
	sub	x0, x4, #(CPU_OPS_SIZE + CPU_MIDR)
#if ENABLE_ASSERTIONS
	cmp	x0, #0
	ASM_ASSERT(ne)
#endif
#ifdef SUPPORT_UNKNOWN_MPID
	cbnz	x2, exit_mpid_found
	/* Mark the unsupported MPID flag */
	adrp	x1, unsupported_mpid_flag
	add	x1, x1, :lo12:unsupported_mpid_flag
	str	w2, [x1]
exit_mpid_found:
#endif
	ret

	/*
	 * Search again for a default pointer (MIDR = 0x0)
	 * or return error if already searched.
	 */
search_def_ptr:
#ifdef SUPPORT_UNKNOWN_MPID
	cbz	x2, error_exit
	mov	x2, #0
	b	1b
error_exit:
#endif
#if ENABLE_ASSERTIONS
	/*
	 * Assert if invalid cpu_ops obtained. If this is not valid, it may
	 * suggest that the proper CPU file hasn't been included.
	 */
	cmp	x0, #0
	ASM_ASSERT(ne)
#endif
	ret
endfunc get_cpu_ops_ptr

	.globl	cpu_get_rev_var
func cpu_get_rev_var
	get_rev_var x0, x1
	ret
endfunc cpu_get_rev_var

/*
 * This function is used to translate a lower EL address to a physical address
 * that EL3 can use. If virtual addressing is disabled in the source EL, this
 * will just return the physical address unchanged.
 *
 * If the address to be translated has PAC attached, it must be authenticated
 * if needed and stripped by the caller before calling this function, as this
 * API lacks the context needed to handle that.
 *
 * This function is written assembly to clobber as few registers as possible,
 * but is also compliant with the C calling convention. It uses the 'at'
 * instruction but saves/restores PAR_EL1 so it's contents will not be
 * affected.
 *
 * Arguments
 *   x0    Lower EL address to translate
 *   x1    EL the address is related to 0-2
 *
 * Return
 *   x0    Resulting physical address, or NULL if translation fails.
 *
 * Clobbers
 *   x0 - x4
 */
	.globl convert_lower_el_va_to_pa
func convert_lower_el_va_to_pa
	/* Move VA to x4 since we might need x0/1 for MRRS/MSRR. */
	mov	x4, x0

	/* Save PAR_EL1 before performing the translation. */
#if ENABLE_FEAT_D128
	is_feat_sysreg128_present_asm	x0
	cbz	x0, skip_par_128_context
	/* mrrs x2, x3, par_el1 - We use .inst for compiler compatibility. */
	.inst   0xD5787402
	b	context_saved;
skip_par_128_context:
#endif
	mrs	x2, par_el1
context_saved:

        /* Translate address based on source EL passed in x1. */
	cbz	x1, el0_address
	cmp	x1, #1
	beq	el1_address

el2_address:
	at	s1e2r, x4
	b	parse_par_el1
el1_address:
	at	s12e1r, x4
	b	parse_par_el1
el0_address:
	at	s12e0r, x4

parse_par_el1:
	/* We need to keep the lowest 12 bits from original address. */
	and	x4, x4, #0x0000000000000FFF

	/* Ensure translation is complete before reading PAR_EL1. */
	isb

	/*
	 * Depending on PAR_EL1 being 64 or 128 bits we have to parse it
	 * slightly differently.
	 */
#if ENABLE_FEAT_D128
	cbz	x0, use_64bit_par

	/* Read new PAR_EL1 value and restore the original. */
	.inst   0xD5787400 /* mrrs x0, x1, par_el1 */
	.inst   0xD5187402 /* msrr par_el1, x2, x3 */
	tbnz	x0, #0, translation_failed /* Check F bit (0) for translation error. */
	tbz	x1, #0, d128_disabled /* Check D128 bit (64). */
	and	x0, x1, 0x00FFFFFFFFFFF000 /* Get PA[55:12] */
	b	par_read_done
use_64bit_par:
#endif
	mrs	x0, par_el1 /* read par_el1 and restore original value */
	msr	par_el1, x2
	tbnz	x0, #0, translation_failed /* check F bit for translation error */
d128_disabled:
	and	x0, x0, #0x000FFFFFFFFFF000 /* Get PA[51:12] */

par_read_done:
	/* Restore the lower 12 bits of PA. */
	orr	x0, x0, x4
	ret

translation_failed:
	mov	x0, #0
	ret
endfunc convert_lower_el_va_to_pa

/*
 * imp_def_el3_handler_dispatch_iss
 *
 * This function dispatches to the appropriate handler when ESR_EL3.ISS contains
 * the currently active patch slot. Only newer cores support this feature.
 *
 * Arguments
 *   x0 - pointer to handler array
 */
	.globl imp_def_el3_handler_dispatch_iss
func imp_def_el3_handler_dispatch_iss
        /* ESR_EL3.ISS contains patch slot. */
        mrs     x1, ESR_EL3
        ubfx	x1, x1, #ESR_ISS_SHIFT, #3

	/* Multiply patch slot by 8 to get offset into handler array. */
        lsl     x1, x1, #3
        add     x1, x0, x1
        ldr     x1, [x1]

	/* Branch without link so ret will take us back where we came from. */
        br     	x1
endfunc imp_def_el3_handler_dispatch_iss

/*
 * imp_def_el3_handler_dispatch_no_iss
 *
 * This function figures out what instruction patch triggered a trap then runs
 * that handler, this is needed for older cores which do not encode the patch
 * slot in ESR_EL3.ISS. The address in ELR_EL3 is read, then translated to a PA
 * if necessary, then the instruction is checked against opcodes configured for
 * traps.
 *
 * EL3 MMU must be configured to allow access to any memory space that could
 * contain code that could trigger a trap, this is extremely important.
 *
 * Arguments
 *   x0 - [63:60] max patch slot count
 *        [59:0]  pointer to handler array
 */
	.globl imp_def_el3_handler_dispatch_no_iss
func imp_def_el3_handler_dispatch_no_iss
	/* Stash params since VA to PA func needs x0-4 */
	mov	x5, x0

	/* Stash LR since a function call will clobber it. */
	mov	x6, lr

	/* Get VA of the instruction that triggered this exception. */
	mrs     x0, elr_el3

	/* Get exception level of the instruction from SPSR. */
	mrs	x1, spsr_el3
	ubfx	x1, x1, #2, #2

	/* Attempt address translation on the VA. */
	bl	convert_lower_el_va_to_pa
	cbz	x0, plat_panic_handler

	/* Restore the link register from x6. */
	mov	lr, x6

	/* Load the instruction that triggered this trap. */
        ldr     w3, [x0]

	/* Retrieve the parameters from x0 that we stashed in x5. */
	and	x1, x5, #0x0FFFFFFFFFFFFFFF /* address from [59:0] */
	ubfx	x0, x5, #60, #4 /* max patch slots from [63:60] */

        /*
         * Since we don't have ISS, we have to compare the opcode that triggered
         * the exception to each entry in the list so set up list pointers.
         */
	lsl	x0, x0, #3 	/* (slot count * 8), size of handler array */
	add	x4, x1, x0

	/*
	 * Regs used for this loop:
	 * x0 = slot count * 8
	 * x1 = handler pointer
	 * w2 = mask
	 * w3 = triggering instruction
	 * x4 = pointer to first entry in opcode/mask list
	 * x5 = pointer to opcode+mask / w5 = masked opcode from list
	 */
loop:
	add	x5, x0, x1	/* x1 + x0 = opcode1 */
	ldr	w2, [x5, #4]	/* Load mask. */
	cbz	w2, chkopcode2	/* Zero mask means slot not in use. */
	ldr	w5, [x5]	/* Load masked opcode. */
	and	w2, w3, w2	/* Apply mask to trigger opcode (w3). */
	cmp	w2, w5		/* See if it matches. */
	beq	found

chkopcode2:
	add	x5, x0, x0
	add	x5, x5, x1
	ldr	w2, [x5, #4]	/* Load mask2 */
	cbz	w2, skip	/* Zero mask means slot not in use. */
	ldr	w5, [x5]	/* load masked opcode2. */
	and	w2, w3, w2	/* Apply mask to trigger opcode (w3). */
	cmp	w2, w5		/* See if it matches. */
	beq	found

skip:
	/* Increment pointer and check if we are done. */
	add	x1, x1, #8
	cmp	x1, x4
	beq	plat_panic_handler
        b loop

found:
	ldr	x1, [x1]

	/* Branch without link so we return to caller. */
        br	x1
endfunc imp_def_el3_handler_dispatch_no_iss
