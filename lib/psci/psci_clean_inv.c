/*
 * Copyright (c) 2023, ARM Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <assert.h>
#include <limits.h>

#include <lib/utils.h>

#include "psci_private.h"

int psci_clean_inv_memregion_attributes(uint32_t flags)
{
	int ret;

	switch (flags) {
	case 0x0:				/* Operation Type */
		ret = 1;			/* cleans all of memory */
		break;
	case 0x1:				/* CPU Rendezvous */
		ret = 1;			/* CPU rendezvous required */
		break;
	case 0x2:				/* Latency */
	case 0x3:				/* Rate Limit */
	case 0x4:				/* Timeout */
		ret = 0;			/* "Not specified." */
		break;
	default:
		ret = PSCI_E_INVALID_PARAMS;
		break;
	}

	return ret;
}

void dcsw_op_level1(int cmo_type);
void dcsw_op_level2(int cmo_type);

static int cpu_counter = 0;
static volatile int cpus_waiting = 0;
static spinlock_t counter_lock;
static spinlock_t wait_lock;

/*
 * Wait until this function has been called by <nr_cores> cores. This uses
 * two spinlocks to essentially implement a counting semaphore.
 * Returns 0 on success, and -ETIMEDOUT otherwise (not yet implemented).
 */
static int wait_for_n_cores(int nr_cores)
{
	bool is_first_cpu;
	bool is_last_cpu;
	int cpu_index;

	/*
	 * This first critical section is about serialising the CPUs.
	 * The protected variable is cpu_counter. Under the protection of the
	 * lock we also establish if the current CPU is the first or the last
	 * of all CPUs to rendezvous.
	 * If it's the first CPU, we take the second lock (wait_lock), so
	 * every other CPU is guaranteed to block on this when they try to
	 * take this lock later.
	 * The last CPU is already resetting the counter (we don't need it
	 * anymore), to prepare for any potential upcoming rendezvous calls.
	 */
	spin_lock(&counter_lock);
	is_first_cpu = (cpu_counter == 0);
	cpu_counter++;
	is_last_cpu = (cpu_counter == nr_cores);

	/* The first core gets the lock, so it blocks for everyone else below */
	if (is_first_cpu) {
		/*
		 * Loop here in case there is some dangling wait lock from
		 * some previous rendezvous.
		 */
		while (1) {
			spin_lock(&wait_lock);
			if (cpus_waiting == 0) {
				break;
			}
			spin_unlock(&wait_lock);
			__asm__ ("yield\n");
		}

		cpus_waiting = nr_cores;
	}

	/* Reset the counter for the (potential) next round. */
	if (is_last_cpu) {
		cpu_counter = 0;
	}
	spin_unlock(&counter_lock);


	/*
	 * Now everyone but the last CPU takes the wait_lock, knowning that
	 * they will block on this. The purpose is to let them wait for the
	 * last CPU to show up there.
	 * The last CPU on the other hand releases the wait_lock (which was
	 * first taken by the first CPU), which will trigger an unlock cascade
	 * where all the other cores now get the lock, but release it
	 * immediately again.
	 */
	if (is_last_cpu) {
		/* This unblocks the lock that the first core took above. */
		cpus_waiting--;
		cpu_index = 0;
		spin_unlock(&wait_lock);
	} else {
		/*
		 * Deliberately let every but the last core block on this.
		 * The spinlock implementation uses WFE, so it patiently
		 * waits for the last core to eventually release the lock.
		 */
		spin_lock(&wait_lock);
		/* We don't need to do anything, as we were just waiting. */
		cpu_index = nr_cores - cpus_waiting;
		cpus_waiting--;
		spin_unlock(&wait_lock);
	}

	return cpu_index;
}

int psci_clean_inv_memregion(uintptr_t base, uintptr_t length,
			     uint64_t timeout, uint32_t flags)
{
	if (flags & 0x1) {		/* dry-run */
		return PSCI_E_SUCCESS;
	}

	if (wait_for_n_cores(PLATFORM_CORE_COUNT) < 0) {
		return PSCI_E_TIMEOUT;
	}

	/*
	 * Since we now have everyone's attention, let all CPUs clean and
	 * invalidate their L1D cache. Go into the rendezvous again to
	 * synchronise all of them again.
	 */
	dcsw_op_level1(DCCISW);

	if (wait_for_n_cores(PLATFORM_CORE_COUNT) < 0) {
		return PSCI_E_TIMEOUT;
	}

	/*
	 * Now all CPUs handle their L2 cache. Some might share an L2 cache,
	 * but it should not hurt to clean&invalidate them multiple times or
	 * in parallel (given that they are coherent).
	 */
	dcsw_op_level2(DCCISW);

	/*
	 * Here one CPU would clean and invalidate any system caches.
	 *
	 * .....
	 *
	 */

	return PSCI_E_SUCCESS;
}
