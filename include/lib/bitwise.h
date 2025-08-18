/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef BITWISE_H
#define BITWISE_H

#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

/*!
 * @def bitsof
 *
 * Queries size in bits of the object or type.
 *
 * When @p Texpression is a type, this macro yields the number of bits in the
 * object representation of that type.
 *
 * When @p Texpression is an expression, this macro yields the number of bits
 * in the object representation of the expression’s type. No implicit
 * conversions are applied to @p Texpression.
 *
 * @param Texpression Type or expression to query.
 * @return A value of type @ref size_t.
 *
 * @note `bitsof(char)`, `bitsof(signed char)`, and `bitsof(unsigned char)`
 *      always return @ref CHAR_BIT.
 *
 * @note `bitsof` cannot be used with function types, incomplete types
 *      (including `void`), or expressions that designate a bit-field.
 *
 * @note When applied to an operand that has structure or union type, the
 *      result is the total number of bits in such an object, including
 *      internal and trailing padding; in other words, `bitsof(T)` returns the
 *      bit size of an element of a `T[]` array.
 *
 * @note If @p Texpression is a VLA type and changing the value of its size
 *      expression would not affect the result of `bitsof`, it is unspecified
 *      whether or not the size expression is evaluated.
 *
 * @note Except if the type of @p Texpression is a VLA, @p Texpression is not
 *      evaluated and this macro may be used in an integer constant expression.
 *
 * @note If the type of @p Texpression is a variable-length array type,
 *      @p Texpression is evaluated and the number of bits of the array it
 *      evaluates to is calculated at run time.
 *
 * @see CHAR_BIT, sizeof
 */

#define bitsof(Texpression) ((size_t)(sizeof(Texpression) * CHAR_BIT))

/*!
 * @def bits0
 *
 * Produces the all-bits-zero value of an unsigned integer type @p T.
 *
 * This macro yields a value of type @p T in which all bits are set to zero,
 * provided @p T is one of:
 *
 *   - `unsigned char`,
 *   - `unsigned short`,
 *   - `unsigned int`,
 *   - `unsigned long`, or
 *   - `unsigned long long`.
 *
 * @param T Unsigned integer type to generate the all-bits-zero value of.
 * @return A value of type @p T in which all bits are zero.
 *
 * @note This macro may be used in an integer constant expression.
 */
#define bits0(T)                                      \
	(__extension__ _Generic(((T){ 0 }),           \
		 unsigned char: (unsigned char)(0),   \
		 unsigned short: (unsigned short)(0), \
		 unsigned int: (unsigned int)(0),     \
		 unsigned long: (unsigned long)(0),   \
		 unsigned long long: (unsigned long long)(0)))

/*!
 * @def bits1
 *
 * Produces the all-bits-one value of an unsigned integer type @p T.
 *
 * This macro yields a value of type @p T in which all bits are set to one,
 * provided @p T is one of:
 *
 *   - `unsigned char`,
 *   - `unsigned short`,
 *   - `unsigned int`,
 *   - `unsigned long`, or
 *   - `unsigned long long`.
 *
 * @param T Unsigned integer type to generate the all-bits-one value of.
 * @return A value of type @p T in which all bits are one.
 *
 * @note This macro may be used in an integer constant expression.
 */
#define bits1(T) ((T)(~bits0(T)))

/*!
 * @def bitmask
 *
 * Generates a bit-mask of type @p T and width @p width.
 *
 * This macro yields a value of type @p T in which the @p width least-
 * significant bits are set to one and all other bits are zero, provided @p T
 * is one of:
 *
 *   - `unsigned char`,
 *   - `unsigned short`,
 *   - `unsigned int`,
 *   - `unsigned long`, or
 *   - `unsigned long long`.
 *
 * @param T Unsigned integer type to generate a mask for.
 * @param width Number of bits to set, in the range `[1, bitsof(T)]`.
 *
 * @return A value of type @p T in which the least-significant @p width bits
 *      are one and all other bits are zero.
 *
 * @warning The behavior is undefined if @p width is less than 1 or is greater
 *      than `bitsof(T)`.
 *
 * @note This macro may be used in an integer constant expression.
 * @note The operand @p width is evaluated exactly once.
 */
#define bitmask(T, width) ((T)((bits1(T)) >> (bitsof(T) - (width))))

/*!
 * @def bitfield
 *
 * Extracts a bit-field from an expression.
 *
 * This macro yields the value of a bit-field of width @p width starting at bit
 * index @p offset (where the least-significant bit has index 0) in the
 * unsigned integer value given by @p expression, provided its type is one of:
 *
 *   - `unsigned char`,
 *   - `unsigned short`,
 *   - `unsigned int`,
 *   - `unsigned long`, or
 *   - `unsigned long long`.
 *
 * @param expression Unsigned integer value to extract the field from.
 * @param width Number of bits to extract.
 * @param offset Starting bit index (LSB = 0).
 *
 * @return A value of the same type as @p expression in which only the selected
 *      field appears in the least-significant @p width bits; all other bits are
 *      zero.
 *
 * @warning The behavior is undefined if @p offset is negative or is greater or
 *      equal the number of bits in @p expression, or if @p width is less than
 *      1 or is greater than @c bitsof(expression).
 *
 * @note This macro may be used in an integer constant expression.
 * @note The operands @p expression, @p width and @p offset are evaluated
 *      exactly once.
 */
#define bitfield(expression, width, offset)                    \
	((__typeof__(expression))(((expression) >> (offset)) & \
				  bitmask(__typeof__(expression), (width))))

#endif /* BITWISE_H */