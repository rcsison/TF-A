/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PMIC_WRAP_V3_H
#define PMIC_WRAP_V3_H

#include <stdint.h>

#include <common/debug.h>
#include <drivers/console.h>

/****************  channel API *****************/
typedef uint32_t (*loop_condition_fp)(uint32_t);

#define GET_SWINF_INIT_DONE(x)		((x>>15) & 0x00000001)
#define GET_SWINF_FSM(x)		((x>>1)  & 0x00000007)
#define PMIF_REG_RANGE			(0x774)
#define PMICSPI_MST_REG_RANGE		(0x80)
#define DEFAULT_CMD			0
#define DEFAULT_SLVID			0
#define DEFAULT_BYTECNT			0
#define PMIF_SPI_PMIFID			0
/* #define PWRAP_DEBUG 1 */

#if PWRAP_DEBUG
#define PWRAP_LOG(fmts, args...) do {\
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);\
		INFO("[%s:%d] -" fmts, __func__, __LINE__, ##args);\
		console_uninit();\
	} while (0)
#endif
/******************Error handle *****************************/
#define E_PWR_INVALID_ARG		(1)
#define E_PWR_INVALID_RW		(2)
#define E_PWR_INVALID_ADDR		(3)
#define E_PWR_INVALID_WDAT		(4)
#define E_PWR_INVALID_OP_MANUAL		(5)
#define E_PWR_NOT_IDLE_STATE		(6)
#define E_PWR_NOT_INIT_DONE		(7)
#define E_PWR_NOT_INIT_DONE_READ	(8)
#define E_PWR_WAIT_IDLE_TIMEOUT		(9)
#define E_PWR_WAIT_IDLE_TIMEOUT_READ	(10)
#define E_PWR_INIT_SIDLY_FAIL		(11)
#define E_PWR_RESET_TIMEOUT		(12)
#define E_PWR_TIMEOUT			(13)
#define E_PWR_INVALID_SWINF		(14)
#define E_PWR_INVALID_CMD		(15)
#define E_PWR_INVALID_PMIFID		(16)
#define E_PWR_INVALID_SLVID		(17)
#define E_PWR_INVALID_BYTECNT		(18)
#define E_PWR_INIT_RESET_SPI		(20)
#define E_PWR_INIT_SIDLY		(21)
#define E_PWR_INIT_REG_CLOCK		(22)
#define E_PWR_INIT_ENABLE_PMIC		(23)
#define E_PWR_INIT_DIO			(24)
#define E_PWR_INIT_CIPHER		(25)
#define E_PWR_INIT_WRITE_TEST		(26)
#define E_PWR_INIT_ENABLE_CRC		(27)
#define E_PWR_INIT_ENABLE_DEWRAP        (28)
#define E_PWR_READ_TEST_FAIL		(30)
#define E_PWR_WRITE_TEST_FAIL		(31)
#define E_PWR_SWITCH_DIO		(32)

/**********************************************************/
#define DEFAULT_VALUE_READ_TEST		(0x5aa5)
#define PWRAP_WRITE_TEST_VALUE		(0xa55a)
#define PWRAP_POLL_STEP_US		(10)

/* timeout setting */
enum {
	TIMEOUT_RESET       = 50,	/* us */
	TIMEOUT_READ        = 50,	/* us */
	TIMEOUT_WAIT_IDLE   = 50	/* us */
};

/* WACS_FSM */
enum {
	WACS_FSM_IDLE		= 0x00,
	WACS_FSM_REQ		= 0x02,
	WACS_FSM_WFDLE		= 0x04,
	WACS_FSM_WFVLDCLR	= 0x06,
	WACS_INIT_DONE		= 0x01,
	WACS_SYNC_IDLE		= 0x01,
	WACS_SYNC_BUSY		= 0x00
};

#endif /* PMIC_WRAP_V3_H */
