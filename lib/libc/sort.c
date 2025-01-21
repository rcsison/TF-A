/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <sort.h>

void sort(void *array, size_t element_size,
	  size_t num_elements, compare_func_t compare)
{
	assert(array != NULL);
	assert(compare != NULL);
	assert(element_size != 0U);
	assert(num_elements != 0U);

	uint8_t *arr = (uint8_t *)array;

	for (size_t i = 1iU; i < num_elements; i++) {
		size_t j = i;

		/*
		 * Store the current element temporarily in the place
		 * we want to move it
		 */
		uint8_t *current = arr + (i * element_size);

		/*
		 * Shift elements to the right until the correct position
		 * is found
		 */
		while (j > 0U &&
		       compare(arr + ((j - 1U) * element_size), current) > 0) {
			memcpy(arr + (j * element_size),
			       arr + ((j - 1U) * element_size), element_size);
			j--;
		}

		/* Place the current element in the correct position */
		memcpy(arr + (j * element_size), current, element_size);
	}
}
