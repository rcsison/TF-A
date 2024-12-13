/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch_helpers.h>
#include <assert.h>
#include <bl_common.h>
#include <drivers/arm/pl011.h>
#include <ody_def.h>
#include <plat_ody.h>

#include <ody-arch.h>
#include <ody-csr.h>
#include <ody-csrs-uaa.h>

#define PLAT_ODYSSEY_BOOT_UART_BASE	ODY_UAA_BAR_E_UAAX_PF_BAR0(0)
#define PLAT_ODYSSEY_RUN_UART_BASE	ODY_UAA_BAR_E_UAAX_PF_BAR0(0)
#define ODYSSEY_CONSOLE_BAUDRATE	115200

/*******************************************************************************
 * Functions that set up the console
 ******************************************************************************/
static console_t boot_console;
static console_t runtime_console;

/* Initialize the console to provide early debug support */
void __init odyssey_console_boot_init(void)
{
	int rc = console_pl011_register(PLAT_ODYSSEY_BOOT_UART_BASE,
					0,
					ODYSSEY_CONSOLE_BAUDRATE,
					&boot_console);
	if (rc == 0) {
		/*
		 * The crash console doesn't use the multi console API, it uses
		 * the core console functions directly. It is safe to call panic
		 * and let it print debug information.
		 */
		panic();
	}

	console_set_scope(&boot_console, CONSOLE_FLAG_BOOT);
}

void odyssey_console_boot_end(void)
{
	console_flush();
	(void)console_unregister(&boot_console);
}

/* Initialize the runtime console */
void odyssey_console_runtime_init(void)
{
	int rc = console_pl011_register(PLAT_ODYSSEY_RUN_UART_BASE,
					0,
					ODYSSEY_CONSOLE_BAUDRATE,
					&runtime_console);
	if (rc == 0)
		panic();

	console_set_scope(&runtime_console, CONSOLE_FLAG_RUNTIME);
}

void odyssey_console_runtime_end(void)
{
	console_flush();
}
