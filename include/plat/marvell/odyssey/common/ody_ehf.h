/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_EHF_H__
#define __ODY_EHF_H__

typedef uint64_t (*ody_irq_handler_t)(uint32_t id,
					uint32_t flags,
					void *cookie);

int ody_ehf_register_irq_handler(uint32_t id,
	ody_irq_handler_t handler);
int ody_ehf_irq_setup(void);

#endif /* __ODY_EHF_H__ */
