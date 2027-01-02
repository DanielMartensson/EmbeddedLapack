/*
 * mul.c
 *
 *  Created on: 10 feb. 2019
 *      Author: Daniel Mårtensson
 */
#include "declareFunctions.h"

static inline void mul_row_init(double* restrict c_row, const double* restrict b_row, double a_i0, int column_b) {
	for (int j = 0; j < column_b; j++) {
		c_row[j] = 0.0 + a_i0 * b_row[j];
	}
}

static inline void mul_row_axpy(double* restrict c_row, const double* restrict b_row, double a_ik, int column_b) {
	for (int j = 0; j < column_b; j++) {
		c_row[j] += a_ik * b_row[j];
	}
}

static inline void mul_matvec_4rows(
	double* restrict c,
	const double* restrict a0,
	const double* restrict a1,
	const double* restrict a2,
	const double* restrict a3,
	const double* restrict b,
	int column_a
) {
	double s0 = 0.0;
	double s1 = 0.0;
	double s2 = 0.0;
	double s3 = 0.0;
	for (int k = 0; k < column_a; k++) {
		double bk = b[k];
		s0 += a0[k] * bk;
		s1 += a1[k] * bk;
		s2 += a2[k] * bk;
		s3 += a3[k] * bk;
	}
	c[0] = s0;
	c[1] = s1;
	c[2] = s2;
	c[3] = s3;
}

/*
 * Multiply A with size row_a x column_a with matrix B with size column_a x column_b and get matrix C with row_a x column_b
 */

void mul(double* A, double* B, bool elementWise, double* C, int row_a, int column_a, int column_b) {

	/*
	 * C = A*B if elementWise = false
	 * C = A.*B if elementWise = true
	 */

	// Data matrix
	double* data_a = A;
	double* data_b = B;

	if (elementWise == true) {

		// Dot multiply all values
		if (column_b > 1) { // If matrix b is a matrix
			for (int i = 0; i < row_a; i++) {
				for (int j = 0; j < column_a; j++) {
					// Do element wise mutiplication. In MATLAB it is A.*A
					*(C++) = *(data_a++) * *(data_b++);
				}
			}
		} else {
			// If matrix b is a vector
			for (int i = 0; i < row_a; i++) {
				for (int j = 0; j < column_a; j++) {
					// Do element wise mutiplication. In MATLAB it is A.*b
					*(C++) = *(data_a++) * *(data_b + i);
				}
			}
		}

	} else {
		if (row_a <= 0 || column_b <= 0) {
			return;
		}
		if (column_a <= 0) {
			memset(C, 0, (size_t)row_a * (size_t)column_b * sizeof(double));
			return;
		}

		bool use_fast = !(row_a <= 3 && column_a <= 3 && column_b <= 3);
		if (use_fast) {
			size_t size_a = (size_t)row_a * (size_t)column_a;
			size_t size_b = (size_t)column_a * (size_t)column_b;
			size_t size_c = (size_t)row_a * (size_t)column_b;
			uintptr_t a_lo = (uintptr_t)A;
			uintptr_t a_hi = (uintptr_t)(A + size_a);
			uintptr_t b_lo = (uintptr_t)B;
			uintptr_t b_hi = (uintptr_t)(B + size_b);
			uintptr_t c_lo = (uintptr_t)C;
			uintptr_t c_hi = (uintptr_t)(C + size_c);
			use_fast = (c_hi <= a_lo || a_hi <= c_lo) && (c_hi <= b_lo || b_hi <= c_lo);
		}

		if (use_fast) {
			if (column_b == 1) {
				int i = 0;
				for (; i + 3 < row_a; i += 4) {
					const double* a0 = A + (size_t)i * (size_t)column_a;
					const double* a1 = a0 + (size_t)column_a;
					const double* a2 = a1 + (size_t)column_a;
					const double* a3 = a2 + (size_t)column_a;
					mul_matvec_4rows(C + i, a0, a1, a2, a3, B, column_a);
				}
				for (; i < row_a; i++) {
					const double* a_row = A + (size_t)i * (size_t)column_a;
					double sum = 0.0;
					for (int k = 0; k < column_a; k++) {
						sum += a_row[k] * B[k];
					}
					C[i] = sum;
				}
			} else {
				for (int i = 0; i < row_a; i++) {
					const double* a_row = A + (size_t)i * (size_t)column_a;
					double* c_row = C + (size_t)i * (size_t)column_b;
					mul_row_init(c_row, B, a_row[0], column_b);
					for (int k = 1; k < column_a; k++) {
						mul_row_axpy(c_row, B + (size_t)k * (size_t)column_b, a_row[k], column_b);
					}
				}
			}
		} else {
			// Fallback when output aliases an input buffer
			for (int i = 0; i < row_a; i++) {
				for (int j = 0; j < column_b; j++) {
					data_a = &A[(size_t)i * (size_t)column_a];
					data_b = &B[j];
					*C = 0.0;
					for (int k = 0; k < column_a; k++) {
						*C += *data_a * *data_b;
						data_a++;
						data_b += column_b;
					}
					C++;
				}
			}
		}
	}
}
