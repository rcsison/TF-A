/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef D128_H
#define D128_H

#ifndef __ASSEMBLER__

#if ENABLE_FEAT_D128

typedef uint128_t sysreg_t;

#define _DEFINE_SYSREG_READ_FUNC_128(_name, _reg_name)		\
uint128_t read_ ## _name(void);

#define _DEFINE_SYSREG_WRITE_FUNC_128(_name, _reg_name)		\
void write_ ## _name(uint128_t v);

#define DEFINE_SYSREG_RW_FUNCS_SYSREG128(_name)			\
	_DEFINE_SYSREG_READ_FUNC_128(_name, _name)		\
	_DEFINE_SYSREG_WRITE_FUNC_128(_name, _name)

/* Define read & write function for renamed system register */
#define DEFINE_RENAME_SYSREG_RW_FUNCS_SYSREG128(_name, _reg_name)	\
	_DEFINE_SYSREG_READ_FUNC_128(_name, _reg_name)			\
	_DEFINE_SYSREG_WRITE_FUNC_128(_name, _reg_name)

#else

typedef uint64_t sysreg_t;

#endif /* ENABLE_FEAT_D128 */

#endif /* __ASSEMBLER__ */

#endif /* D128_H */