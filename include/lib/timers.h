/*
 * Copyright (C) 2022 Marvell International Ltd.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */
#ifndef __TIMERS_H__
#define __TIMERS_H__

typedef enum {
	TM_ONE_SHOT,
	TM_PERIODIC
} timer_kind_t;

typedef int (*timer_callback_t)(int hd, uint64_t cb_data);

typedef struct _timer_t {
	int is_created;
	int is_started;
	uint64_t period; /* in ticks */
	uint64_t fire_in;
	timer_kind_t type;
	timer_callback_t cb;
	uint64_t cb_data;
} timer_data;

int timers_init(void);
int timers_start(void);

int timer_stop(int hd);
int timer_set_period(int hd, uint32_t period);
int timer_start(int hd);
int timer_is_started(int hd);
int timer_create(timer_kind_t type, uint32_t period,
		timer_callback_t cb, uint64_t cb_data);
int timer_delete_internal(int hd);

#endif

