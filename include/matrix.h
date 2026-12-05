#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Struct and typedef */

typedef struct {
    // 1-indexed, 0 is invalid matrix
    size_t rows;
    size_t cols;

    // Entries are stored as list of rows
    double** entries;
} Matrix;

#define NULL_MATRIX (Matrix){ 0, 0, NULL }
#define ABS(x) (x < 0 ? -x : x)
#define EPSILON (1e-6)

/* Functions */

/* Basic */

Matrix mx_zero_init(size_t rows, size_t cols) {
    // Returns a 0 matrix of given dimensions

    if (!rows || !cols) return NULL_MATRIX;

    double** entries = malloc(sizeof(double*) * rows);

    for (size_t r = 0; r < rows; ++r) {
        entries[r] = calloc(cols, sizeof(double));
    }

    return (Matrix){ rows, cols, entries };
}

Matrix mx_null_init(size_t rows, size_t cols) {
    // Returns a matrix of given dimensions
    // with uninitialized row pointers

    if (!rows || !cols) return NULL_MATRIX;

    double** entries = malloc(sizeof(double*) * rows);

    return (Matrix){ rows, cols, entries };
}

void mx_fill(Matrix m, double** values); // Forward declaration

Matrix mx_init(size_t rows, size_t cols, double** values) {
    // Returns a new matrix object with given dimensions and entries

    if (!rows || !cols) return NULL_MATRIX;

    Matrix m = mx_zero_init(rows, cols);
    mx_fill(m, values);

    return m;
}

void mx_free(Matrix m) {
    // Frees all there is to free in the Matrix object

    if (!m.entries) return;

    for (size_t r = 0; r < m.rows; ++r) {
        if (m.entries[r]) free(m.entries[r]);
    }

    free(m.entries);
}

void mx_clear(Matrix m) {
    // Sets all entries in m to 0

    if (!m.rows || !m.cols) return;

    for (size_t r = 0; r < m.rows; ++r) {
        memset(m.entries[r], 0, m.cols * sizeof(double));
    }
}

Matrix mx_copy(Matrix m) {
    // Returns a copy of m

    return mx_init(m.rows, m.cols, m.entries);
}

/* Entry manipulation */

void mx_set(Matrix m, size_t row, size_t col, double value) {
    // Sets given indexed entry to given value

    if (!row || !col) return;
    if (row > m.rows || col > m.cols) return;

    m.entries[row - 1][col - 1] = value;
}

void mx_fill_row(Matrix m, size_t row, const double* values) {
    // Overwrites given row of matrix with given values

    if (row > m.rows || !row) return;

    memcpy(m.entries[row - 1], values, m.cols * sizeof(double));
}

void mx_fill_col(Matrix m, size_t col, const double* values) {
    // Overwrites given column of matrix with given values

    if (col > m.cols || !col) return;

    for (size_t r = 0; r < m.rows; ++r) {
        m.entries[r][col - 1] = values[r];
    }
}

void mx_fill(Matrix m, double** values) {
    // Copies over bytes from values into matrix entries

    for (size_t r = 0; r < m.rows; ++r) {
        memcpy(m.entries[r], values[r], m.cols * sizeof(double));
    }
}

void mx_adjust(Matrix m) {
    // Kills all entries with absolute value less than EPSILON

    if (!m.rows || !m.cols) return;

    for (size_t r = 0; r < m.rows; ++r) {
        for (size_t c = 0; c < m.cols; ++c) {
            double entry = m.entries[r][c];
            if (ABS(entry) < EPSILON) m.entries[r][c] = 0;
        }
    }
}

static void __row_weighted_add(Matrix m, size_t row, const double* values, double scalar, bool sub) {
    // Add vector double* to given row of matrix, weighted by given scalar

    if (!row || row > m.rows) return;

    double sign = sub ? -1 : 1;

    for (size_t c = 0; c < m.cols; ++c) {
        m.entries[row - 1][c] += values[c] * scalar * sign;
    }
}

static void __row_mul(Matrix m, size_t row, double a) {
    // Multiply given row of vector by given scalar double

    if (!row || row > m.rows) return;

    for (size_t c = 0; c < m.cols; ++c) m.entries[row - 1][c] *= a;
}

void mx_scalar_mul(Matrix m, double a) {
    // Multiplies each entry in the matrix by given scalar

    if (!m.rows || !m.cols) return;

    for (size_t r = 0; r < m.rows; ++r) {
        __row_mul(m, r + 1, a);
    }
}

void mx_swap_row(Matrix m, size_t r1, size_t r2) {
    // Swap rows r1 and r2 of m

    if (!m.rows || !m.cols) return;
    if (r1 > m.rows || !r1) return;
    if (r2 > m.rows || !r2) return;

    double* temp = m.entries[r1];
    m.entries[r1] = m.entries[r2];
    m.entries[r2] = temp;
}

void mx_swap_col(Matrix m, size_t c1, size_t c2) {
    // Swaps columns c1 and c2 of m

    if (!m.rows || !m.cols) return;
    if (c1 > m.cols || !c1) return;
    if (c2 > m.cols || !c2) return;

    for (size_t r = 0; r < m.rows; ++r) {
        double temp = m.entries[r][c1];
        m.entries[r][c1] = m.entries[r][c2];
        m.entries[r][c2] = temp;
    }
}

/* Matrix creators */

Matrix mx_identity(size_t size) {
    // Returns a new identity matrix of given size

    if (!size) return NULL_MATRIX;

    Matrix id = mx_zero_init(size, size);

    for (size_t i = 0; i < size; ++i) {
        id.entries[i][i] = 1;
    }

    return id;
}

Matrix mx_slice(Matrix m, size_t top, size_t left, size_t height, size_t width) {
    // Returns a section of the matrix with given bounds and dimensions

    if (!left || !top) return NULL_MATRIX;
    if (!width || !height) return NULL_MATRIX;
    if (top > m.rows || top < 1) return NULL_MATRIX;
    if (left > m.cols || left < 1) return NULL_MATRIX;
    if (left + width - 1 > m.cols || top + height - 1 > m.rows) return NULL_MATRIX;

    Matrix slice = mx_zero_init(height, width);

    for (size_t r = 0; r < height; ++r) {
        mx_fill_row(slice, r + 1, m.entries[top + r - 1] + left - 1);
    }

    return slice;
}

void mx_rotate(Matrix m, size_t turns) {
    // Rotates the matrix m clockwise by
    // the given amount of 90 degree turns

    size_t rows = m.rows;
    size_t cols = m.cols;

    turns %= 4;
    if (!turns) return;
    if (!cols || !rows) return;
    if (rows != cols || rows == 1) return;

    Matrix copy = mx_copy(m);

    for (size_t r = 0; r < rows; ++r) {
        for (size_t c = 0; c < cols; ++c) {
            if (turns == 1) m.entries[r][c] = copy.entries[cols - c - 1][r];
            if (turns == 2) m.entries[r][c] = copy.entries[rows - r - 1][cols - c - 1];
            if (turns == 3) m.entries[r][c] = copy.entries[c][rows - r - 1];
        }
    }

    mx_free(copy);
}

Matrix mx_join_right(Matrix a, Matrix b) {
    // Combines two matrices with same amount of rows by
    // extending each row in a with the matching row in b
    // Returns a third matrix and leaves a and b untouched

    if (!a.rows || !a.cols) return NULL_MATRIX;
    if (!b.rows || !b.cols) return NULL_MATRIX;
    if (!a.rows != !b.rows) return NULL_MATRIX;

    Matrix joined = mx_zero_init(a.rows, a.cols + b.cols);

    for (size_t r = 0; r < joined.rows; ++r) {
        memcpy(joined.entries[r], a.entries[r], a.cols * sizeof(double));
        memcpy(joined.entries[r] + a.cols, b.entries[r], b.cols * sizeof(double));
    }

    return joined;
}

Matrix mx_join_down(Matrix a, Matrix b) {
    // Combines two matrices with same amount of cols by
    // extending each column in a with the matching column in b
    // Returns a third matrix and leaves a and b untouched

    if (!a.rows || !a.cols) return NULL_MATRIX;
    if (!b.rows || !b.cols) return NULL_MATRIX;
    if (!a.cols != !b.cols) return NULL_MATRIX;

    Matrix joined = mx_zero_init(a.rows + b.rows, a.cols);

    for (size_t r = 0; r < a.rows; ++r) {
        memcpy(joined.entries[r], a.entries[r], a.cols * sizeof(double));
    }

    for (size_t r = a.rows; r < joined.rows; ++r) {
        memcpy(joined.entries[r], b.entries[r - a.rows], b.cols * sizeof(double));
    }

    return joined;
}

/* Debug */

void mx_display(Matrix m) {
    // Outputs mediocre visualisation of m

    for (size_t r = 0; r < m.rows; ++r) {
        double* row = m.entries[r];

        for (size_t c = 0; c < m.cols; ++c) {
            double entry = row[c];
            printf("%c%.3f ", entry < 0 ? '\1' : ' ', entry);
        }

        printf("\n");
    }
}

void mx_display_wolfram(Matrix m) {
    // Outputs matrix format supported by wolfram alpha

    printf("{");

    for (size_t r = 0; r < m.rows; ++r) {
        double* row = m.entries[r];

        printf("{");

        for (size_t c = 0; c < m.cols; ++c) {
            printf("%.0f", row[c]);
            if (c != m.cols-1) printf(",");
        }

        printf("}");

        if (r != m.rows-1) printf(",");
    }

    printf("}\n");
}

bool mx_is_eq(Matrix left, Matrix right) {
    // Returns wether left and right have same dimensions and same entries

    if (left.rows != right.rows) return false;
    if (left.cols != right.cols) return false;

    for (size_t r = 0; r < left.rows; ++r) {
        // Maybe matching is too strict, as 4.999 != 5.000.
        // Bytes differ but value is approx same
        if ( memcmp(left.entries[r], right.entries[r], left.cols * sizeof(double)) ) return false;
    }

    return true;
}

/* Operations  */

Matrix mx_transpose(Matrix m) {
    // Returns the transposed matrix of m

    if (!m.rows || !m.cols) return NULL_MATRIX;

    Matrix transposed = mx_zero_init(m.cols, m.rows);

    for (size_t r = 0; r < m.cols; ++r) {
        for (size_t c = 0; c < m.rows; ++c) {
            transposed.entries[r][c] = m.entries[c][r];
        }
    }

    return transposed;
}

static Matrix __mx_sign_add(Matrix left, Matrix right, bool sub) {
    // Easily pack add and sub into one parameter

    if (left.rows != right.rows) return NULL_MATRIX;
    if (left.cols != right.cols) return NULL_MATRIX;

    Matrix sum = mx_zero_init(left.rows, right.cols);

    double sign = sub ? -1 : 1;

    for (size_t r = 0; r < sum.rows; ++r) {
        for (size_t c = 0; c < sum.cols; ++c) {
            sum.entries[r][c] = left.entries[r][c] + right.entries[r][c] * sign;
        }
    }

    return sum;
}

Matrix mx_add(Matrix left, Matrix right) {
    return __mx_sign_add(left, right, 0);
}

Matrix mx_sub(Matrix left, Matrix right) {
    return __mx_sign_add(left, right, 1);
}

static double __dot_product(const double* a, const double* b, size_t size) {
    // Dot product for scalar vectors of type double*
    // Currently unused

    double res = 0;

    for (size_t i = 0; i < size; ++i) {
        res += a[i] * b[i];
    }

    return res;
}

Matrix mx_mul(Matrix left, Matrix right) {
    // Matrix multiplication (left * right)

    if (!left.rows || !left.cols) return NULL_MATRIX;
    if (!right.rows || !right.cols) return NULL_MATRIX;
    if (left.cols != right.rows) return NULL_MATRIX;

    Matrix res = mx_zero_init(left.rows, right.cols);

    for (size_t r = 0; r < res.rows; ++r) {
        for (size_t c = 0; c < res.cols; ++c) {
            double dot = 0;

            for (size_t i = 0; i < left.cols; ++i) {
                // Holy indentation...
                dot += left.entries[r][i] * right.entries[i][c];
            }

            res.entries[r][c] = dot;
        }
    }

    return res;
}

double mx_trace(Matrix m) {
    // Returns trace of m, i.e. sum of all elements on diagonal

    if (m.rows != m.cols || !m.rows) return 0;

    double trace = 0;

    for (size_t i = 0; i < m.rows; ++i) trace += m.entries[i][i];

    return trace;
}

static double __sign(size_t n) {
    // (-1)^n

    return n % 2 ? -1 : 1;
}

Matrix mx_laplace_cross(Matrix m, size_t row, size_t col) {
    // Returns m without given row and col
    // Useful for laplace method of determinant

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (!row || !rows) return NULL_MATRIX;
    if (!col || !cols) return NULL_MATRIX;
    if (row > rows || col > cols) return NULL_MATRIX;

    Matrix smaller = mx_zero_init(rows-1, cols-1);

    for (size_t r = 0; r < rows; ++r) {
        if (r == row - 1) continue;

        size_t r_idx = r - (r > row - 1);

        memcpy(smaller.entries[r_idx], m.entries[r], (col - 1) * sizeof(double));
        memcpy(smaller.entries[r_idx] + col - 1, m.entries[r] + col, (cols - col) * sizeof(double));
    }

    return smaller;
}

static size_t __entry_rank(double* row, size_t size) {
    // Gives index of first non-zero entry in the row, defaulting to size if none
    // Consider using mx_adjust beforehand

    for (size_t i = 0; i < size; ++i) {
        if (row[i]) return i;
    }

    return size;
}

static size_t __echelon_row_sort(Matrix m, size_t upper) {
    // Sorts rows of matrix using index of
    // leading entry as key. Smaller is higher
    // Returns number of swaps

    size_t rows = m.rows;
    size_t cols = m.cols;
    size_t swaps = 0;

    for (size_t r = upper; r < rows - 1; ++r) {
        size_t index = r;
        size_t min = __entry_rank(m.entries[index], cols);

        for (size_t i = r + 1; i < rows; ++i) {
            size_t rank = __entry_rank(m.entries[i], cols);

            if (rank < min) {
                min = rank;
                index = i;
            }
        }

        if (index == r) continue; // Already in place

        mx_swap_row(m, index, r);
        ++swaps;
    }

    return swaps;
}

static double __echelon_norm_elim(Matrix m) {
    // Modifies m in place to its simple echelon
    // form using normalization and elimination
    // Returns approximate determinant of m

    size_t rows = m.rows;
    size_t cols = m.cols;

    size_t swaps = 0;
    double product = 1;

    for (size_t r = 0; r < rows; ++r) {
        /* Normalize */

        swaps += __echelon_row_sort(m, r);

        size_t rank = __entry_rank(m.entries[r], cols);

        double leading = m.entries[r][rank];
        if (!leading) return 0; // All 0 row

        __row_mul(m, r + 1, 1/leading); // No 0 divide :)
        product *= leading;

        m.entries[r][rank] = 1; // Kill rounding

        /* Eliminate */

        for (size_t lower = r + 1; lower < rows; ++lower) {
            size_t lower_rank = __entry_rank(m.entries[lower], cols);
            if (lower_rank != rank) continue;

            double lower_leading = m.entries[lower][lower_rank];

            __row_weighted_add(m, lower + 1, m.entries[r], lower_leading, true);

            m.entries[lower][lower_rank] = 0; // Kill rounding
        }
    }

    return __sign(swaps) * product;
}

Matrix mx_echelon(Matrix m) {
    // Returns the simple echelon form of m

    if (!m.rows || !m.cols) return NULL_MATRIX;

    Matrix echelon = mx_copy(m);

    __echelon_norm_elim(echelon);

    return echelon;
}

void __echelon_reduced(Matrix m) {
    // Assumes m is in echelon form and
    // eliminates entries above leading ones
    // Modifies m in place to its reduced echelon form

    size_t rows = m.rows;
    size_t cols = m.cols;

    for (size_t r = 1; r < rows; ++r) {
        size_t rank = __entry_rank(m.entries[r], cols);

        if (rank == cols) break;

        for (size_t upper = 0; upper < r; ++upper) {
            double entry = m.entries[upper][rank];
            if (!entry) continue;

            __row_weighted_add(m, upper + 1, m.entries[r], entry, true);
        }
    }
}

Matrix mx_reduced_echelon(Matrix m) {
    // Returns the reduced echelon form of m

    if (!m.rows || !m.cols) return NULL_MATRIX;

    Matrix echelon = mx_echelon(m);

    __echelon_reduced(echelon);

    return echelon;
}

bool __linear_identity_check(Matrix m) {
    // Checks if the first row*row section of the matrix is identity matrix

    for (size_t r = 0; r < m.rows; ++r) {
        for (size_t c = 0; c < m.rows; ++c) {
            double entry = m.entries[r][c];

            if (r == c && entry != 1) return false;
            else if (r != c && entry) return false;
        }
    }

    return true;
}

double* linear_solve(Matrix m) {
    // Tries to solve linear equation described by matrix m
    // using gaussian elimination. Supports m x (m+1) matrix

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (!rows || !cols) return NULL;
    if (cols != rows + 1) return NULL;

    printf("Matrix has good format, attempting to solve system\n");

    Matrix reduced = mx_reduced_echelon(m);
    if (!__linear_identity_check(reduced)) return NULL;

    double* sol = malloc(rows * sizeof(double));
    for (size_t i = 0; i < rows; ++i) sol[i] = reduced.entries[i][cols - 1];

    mx_free(reduced);

    return sol;
}

double mx_laplace_det(Matrix m) {
    // Computes the determinant of m, given m is square
    // Uses slow naive Laplace method

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (rows != cols || !rows) return 0;
    if (rows == 1) return m.entries[0][0];
    if (rows == 2) {
        return m.entries[0][0] * m.entries[1][1] - m.entries[0][1] * m.entries[1][0];
    }

    Matrix smaller = mx_zero_init(rows-1, cols-1);

    double det = 0;

    for (size_t row = 0; row < rows; ++row) {
        // Optimal Laplace crossing using last column

        for (size_t r = 0; r < rows; ++r) {
            if (r == row) continue;
            mx_fill_row(smaller, r - (r > row) + 1, m.entries[r]);
        }

        double entry = m.entries[row][cols-1];

        if (!entry) continue;

        det += __sign(cols + row + 1) * entry * mx_laplace_det(smaller);
    }

    mx_free(smaller);

    return det;
}

double mx_det(Matrix m) {
    // Computes the determinant of m, given m is square
    // Uses faster LU decomposition, but is not as accurate

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (rows != cols || !rows) return 0;
    if (rows == 1) return m.entries[0][0];
    if (rows == 2) {
        return m.entries[0][0] * m.entries[1][1] - m.entries[0][1] * m.entries[1][0];
    }

    Matrix copy = mx_copy(m);
    double det = __echelon_norm_elim(copy);
    mx_free(copy);

    return det;
}

Matrix mx_comatrix(Matrix m) {
    // Computes comatrix of m

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (!rows || !cols) return NULL_MATRIX;
    if (rows != cols) return NULL_MATRIX;

    Matrix comatrix = mx_zero_init(rows, cols);

    for (size_t r = 0; r < rows; ++r) {
        for (size_t c = 0; c < cols; ++c) {
            Matrix smaller = mx_laplace_cross(m, r + 1, c + 1);
            comatrix.entries[r][c] = __sign(r + c) * mx_det(smaller);
            mx_free(smaller);
        }
    }

    return comatrix;
}

Matrix mx_com_inverse(Matrix m) {
    // Computes the inverse matrix
    // of m using com(m)^T / det(m)

    if (!m.rows || !m.cols) return NULL_MATRIX;
    if (m.rows != m.cols) return NULL_MATRIX;

    double det = mx_det(m);
    if (!det) return NULL_MATRIX;

    Matrix comatrix = mx_comatrix(m);
    Matrix transposed = mx_transpose(comatrix);

    mx_scalar_mul(transposed, 1/det);

    mx_free(comatrix);

    return transposed;
}

Matrix mx_inverse(Matrix m) {
    // Computes the inverse matrix of
    // m using gaussian elimination

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (!m.rows || !m.cols) return NULL_MATRIX;
    if (m.rows != m.cols) return NULL_MATRIX;

    Matrix id = mx_identity(rows);
    Matrix wide = mx_join_right(m, id);
    mx_free(id);

    Matrix reduced = mx_reduced_echelon(wide);
    mx_free(wide);

    Matrix inverse = mx_slice(reduced, 1, cols+1, rows, cols);
    mx_free(reduced);

    return inverse;
}

static bool __is_pow2(size_t a) {
    // I swear i found this on my own
    return a && !(a & (a-1));
}

