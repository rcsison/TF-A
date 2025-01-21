/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef int (*compare_func_t)(const void *, const void *);

/**
 * sort - A generic sorting function for an array of elements.
 *
 * @array:         A pointer to the array to be sorted.
 *                 The array contains elements of any type (void*).
 *
 * @element_size:  The size of each element in the array, in bytes.
 *                 This is used to handle arrays of various data types.
 *
 * @num_elements:  The number of elements in the array.
 *                 The function will sort all elements in the array.
 *
 * @compare:       A function pointer to a comparison function.
 *                 The comparison function must take two `const void*`
 *                 arguments (pointers to elements) and return:
 *                   - A negative value if the first element is less
 *                     than the second.
 *                   - Zero if the two elements are equal.
 *                   - A positive value if the first element is greater
 *                     than the second.
 */

void sort(void *array, size_t element_size,
	  size_t num_elements, compare_func_t compare);
