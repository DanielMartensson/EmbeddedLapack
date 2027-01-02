/*
 * qr.c
 *
 *  Created on: 10 feb. 2019
 *      Author: Daniel Mårtensson
 */

#include "declareFunctions.h"

static inline void qr_row_axpy(double* restrict dst, const double* restrict src, double alpha, int len) {
	for (int j = 0; j < len; j++) {
		dst[j] += alpha * src[j];
	}
}

/*
 * Solve A=QR where A is a matrix of size row x column and Q is size of row x row and R is size of row x column
 */
void qr(double* A, double* Q, double* R, int row, int column){

	integer M = row;
	integer N = column;
	doublereal A_[row*column];
	memcpy(A_, A, (size_t)row * (size_t)column * sizeof(double));
	tran(A_, row, column);
	integer LDA = row;
	doublereal TAU[column];
	memset(TAU, 0, (size_t)column * sizeof(double));
	doublereal WORK[column];
	memset(WORK, 0, (size_t)column * sizeof(double));
	integer INFO;

	// Solve nowc code
	dgeqr2_(&M, &N, A_, &LDA, TAU, WORK, &INFO);

	// Take transpose of A_ - again
	tran(A_, column, row);

	// Get the upper triangular matrix from A_ with zero shift
	triu(A_, R, 0, row, column);

	// Build Q = H_0 * H_1 * ... * H_{k-1} backward in place (O(k * row^2) flops, O(row) scratch)
	eye(Q, row, row);
	double w[row];
	int k = (row < column) ? row : column;

	for (int i = k - 1; i >= 0; i--) {
		double tau = TAU[i];
		if (tau == 0.0) {
			continue;
		}
		int rem = row - (i + 1);
		double* q_i = Q + (size_t)i * (size_t)row;
		q_i[i] = 1.0 - tau;

		if (rem > 0) {
			memset(w, 0, (size_t)rem * sizeof(double));
			for (int r = i + 1; r < row; r++) {
				double vr = A_[(size_t)r * (size_t)column + (size_t)i];
				qr_row_axpy(w, Q + (size_t)r * (size_t)row + (size_t)(i + 1), vr, rem);
			}

			double neg_tau = -tau;
			for (int j = 0; j < rem; j++) {
				q_i[i + 1 + j] = neg_tau * w[j];
			}

			for (int r = i + 1; r < row; r++) {
				double neg_tv = neg_tau * A_[(size_t)r * (size_t)column + (size_t)i];
				double* q_r = Q + (size_t)r * (size_t)row;
				q_r[i] = neg_tv;
				qr_row_axpy(q_r + (i + 1), w, neg_tv, rem);
			}
		}
	}

}
