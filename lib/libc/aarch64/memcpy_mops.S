/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <asm_macros.S>

	.global	memcpy_mops

func memcpy_mops

	mov     x3, x0
       .inst   0x19010443      /* cpyfp   [x3]!, [x1]!, x2!  */
       .inst   0x19410443      /* cpyfm   [x3]!, [x1]!, x2!  */
       .inst   0x19810443      /* cpyfe   [x3]!, [x1]!, x2!  */
       ret
endfunc memcpy_mops

