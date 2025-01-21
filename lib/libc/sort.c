/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <sort.h>

#define MAX_ELEMENT_SIZE        1024

void sort(void *array, size_t num_elements, size_t element_size,
	  compare_func_t compare)
{
	assert(array != NULL);
	assert(compare != NULL);
	assert(element_size != 0U);
	assert(num_elements != 0U);
	assert(element_size <= MAX_ELEMENT_SIZE);

	uint8_t *arr = (uint8_t *)array;

	for (size_t i = 1U; i < num_elements; i++) {
		size_t j = i;

		/* Copy the current element to temporary buffer */
		uint8_t temp[MAX_ELEMENT_SIZE];
		memcpy(temp, arr + (i * element_size), element_size);

		/*
		 * Shift elements to the right until the correct position
		 * is found
		 */
		while (j > 0U &&
		       compare(arr + ((j - 1U) * element_size), temp) > 0) {
			memcpy(arr + (j * element_size),
			       arr + ((j - 1U) * element_size), element_size);
			j--;
		}

		/* Place the current element in the correct position */
		memcpy(arr + (j * element_size), temp, element_size);
	}
}
