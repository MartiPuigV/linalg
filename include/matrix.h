#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* Struct and typedef */

typedef struct {
    size_t rows;
    size_t cols;

    // Entries are stored as list of rows
    float** entries;
} Matrix;

#define NULL_MATRIX (Matrix){ 0, 0, NULL }
#define ABS(x) (x < 0 ? -x : x)
#define EPSILON (1e-6)

/* Functions */

/* Init */

Matrix mx_zero_init(size_t rows, size_t cols) {
    // Returns a 0 matrix of given dimensions

    if (!rows || !cols) return NULL_MATRIX;

    float** entries = malloc(sizeof(float*) * rows);

    for (size_t r = 0; r < rows; ++r) {
        entries[r] = calloc(cols, sizeof(float));
    }

    return (Matrix){ rows, cols, entries };
}

void mx_fill(Matrix m, float** values); // Forward declaration

Matrix mx_init(size_t rows, size_t cols, float** values) {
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
    if (!m.rows || !m.cols) return;

    for (size_t r = 0; r < m.rows; ++r) {
        memset(m.entries[r], 0, m.cols * sizeof(float));
    }
}

Matrix mx_copy(Matrix m) {
    // Returns a copy of m

    return mx_init(m.rows, m.cols, m.entries);
}

/* Entries */

void mx_set(Matrix m, size_t row, size_t col, float value) {
    // Sets given indexed entry to given value

    if (!row || !col) return;
    if (row > m.rows || col > m.cols) return;

    m.entries[row - 1][col - 1] = value;
}

void mx_fill_row(Matrix m, size_t row, const float* values) {
    // Overwrites given row of matrix with given values

    if (row > m.rows || !row) return;

    memcpy(m.entries[row - 1], values, m.cols * sizeof(float));
}

void mx_fill_col(Matrix m, size_t col, const float* values) {
    // Overwrites given column of matrix with given values

    if (col > m.cols || !col) return;

    for (size_t r = 0; r < m.rows; ++r) {
        m.entries[r][col - 1] = values[r];
    }
}

void mx_fill(Matrix m, float** values) {
    // Copies over bytes from values into matrix entries

    for (size_t r = 0; r < m.rows; ++r) {
        memcpy(m.entries[r], values[r], m.cols * sizeof(float));
    }
}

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

void mx_adjust(Matrix m) {
    // Kills all entries with absolute value less than EPSILON

    if (!m.rows || !m.cols) return;

    for (size_t r = 0; r < m.rows; ++r) {
        for (size_t c = 0; c < m.cols; ++c) {
            float entry = m.entries[r][c];
            if (ABS(entry) < EPSILON) m.entries[r][c] = 0;
        }
    }
}

/* Debug */

void mx_display(Matrix m) {
    // Outputs mediocre visualisation of m

    for (size_t r = 0; r < m.rows; ++r) {
        float* row = m.entries[r];

        for (size_t c = 0; c < m.cols; ++c) {
            float entry = row[c];
            printf("%c%.3f ", entry < 0 ? '\1' : ' ', entry);
        }

        printf("\n");
    }
}

void mx_display_wolfram(Matrix m) {
    // Outputs matrix format supported by wolfram alpha

    printf("{");

    for (size_t r = 0; r < m.rows; ++r) {
        float* row = m.entries[r];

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
        if ( memcmp(left.entries[r], right.entries[r], left.cols * sizeof(float)) ) return false;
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

    float sign = sub ? -1 : 1;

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

static float __dot_product(const float* a, const float* b, size_t size) {
    // Dot product for scalar vectors of type float*

    float res = 0;

    for (size_t i = 0; i < size; ++i) {
        res += a[i] * b[i];
    }

    return res;
}

Matrix mx_mul(Matrix left, Matrix right) {
    // Matrix multiplication (left * right)

    if (left.cols != right.rows) return NULL_MATRIX;

    Matrix res = mx_zero_init(left.rows, right.cols);

    for (size_t r = 0; r < res.rows; ++r) {
        for (size_t c = 0; c < res.cols; ++c) {
            float dot = 0;

            for (size_t i = 0; i < left.cols; ++i) {
                // Holy indentation...
                dot += left.entries[r][i] * right.entries[i][c];
            }

            res.entries[r][c] = dot;
        }
    }

    return res;
}

float mx_trace(Matrix m) {
    // Returns trace of m, i.e. sum of all elements on diagonal

    if (m.rows != m.cols || !m.rows) return 0;

    float trace = 0;

    for (size_t i = 0; i < m.rows; ++i) trace += m.entries[i][i];

    return trace;
}

static float __sign(size_t n) {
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

        memcpy(smaller.entries[r_idx], m.entries[r], (col - 1) * sizeof(float));
        memcpy(smaller.entries[r_idx] + col - 1, m.entries[r] + col, (cols - col) * sizeof(float));
    }

    return smaller;
}

float mx_det(Matrix m) {
    // Computes the determinant of m, given m is square

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (rows != cols || !rows) return 0;
    if (rows == 1) return m.entries[0][0];
    if (rows == 2) {
        return m.entries[0][0] * m.entries[1][1] - m.entries[0][1] * m.entries[1][0];
    }

    Matrix smaller = mx_zero_init(rows-1, cols-1);

    float det = 0;

    for (size_t row = 0; row < rows; ++row) {

        for (size_t r = 0; r < rows; ++r) {
            if (r == row) continue;
            mx_fill_row(smaller, r - (r > row) + 1, m.entries[r]);
        }

        det += __sign(cols + row + 1) * m.entries[row][cols-1] * mx_det(smaller);
    }

    mx_free(smaller);

    return det;
}

static void __row_weighted_add(Matrix m, size_t row, const float* values, float scalar, bool sub) {
    // Add vector float* to given row of matrix, weighted by given scalar

    if (!row || row > m.rows) return;

    float sign = sub ? -1 : 1;

    for (size_t c = 0; c < m.cols; ++c) {
        m.entries[row - 1][c] += values[c] * scalar * sign;
    }
}

static void __row_mul(Matrix m, size_t row, float a) {
    // Multiply given row of vector by given scalar float

    if (!row || row > m.rows) return;

    for (size_t c = 0; c < m.cols; ++c) m.entries[row - 1][c] *= a;
}

void mx_scalar_mul(Matrix m, float a) {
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

    float* temp = m.entries[r1];
    m.entries[r1] = m.entries[r2];
    m.entries[r2] = temp;
}

void mx_swap_col(Matrix m, size_t c1, size_t c2) {
    // Swaps columns c1 and c2 of m

    if (!m.rows || !m.cols) return;
    if (c1 > m.cols || !c1) return;
    if (c2 > m.cols || !c2) return;

    for (size_t r = 0; r < m.rows; ++r) {
        float temp = m.entries[r][c1];
        m.entries[r][c1] = m.entries[r][c2];
        m.entries[r][c2] = temp;
    }
}

static size_t __entry_rank(float* row, size_t size) {
    // Gives index of first non-zero entry in the row, defaulting to size if none

    for (size_t i = 0; i < size; ++i) {
        if (row[i]) return i;
    }

    return size;
}

static void __echelon_row_sort(Matrix m, size_t upper) {
    // Sorts rows of matrix using index of
    // leading entry as key. Smaller is higher

    size_t rows = m.rows;
    size_t cols = m.cols;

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
    }
}

static void __echelon_norm_elim(Matrix m) {
    // Returns simple echelon form of m
    // using normalization and elimination

    size_t rows = m.rows;
    size_t cols = m.cols;

    for (size_t r = 0; r < rows; ++r) {
        /* Normalize */

        __echelon_row_sort(m, r);

        size_t rank = __entry_rank(m.entries[r], cols);

        float leading = m.entries[r][rank];
        if (!leading) return; // All 0 row

        __row_mul(m, r + 1, 1/leading); // No 0 divide :)

        m.entries[r][rank] = 1; // Kill rounding

        /* Eliminate */

        for (size_t lower = r + 1; lower < rows; ++lower) {
            size_t lower_rank = __entry_rank(m.entries[lower], cols);
            if (lower_rank != rank) continue;

            float lower_leading = m.entries[lower][lower_rank];

            __row_weighted_add(m, lower + 1, m.entries[r], lower_leading, true);

            m.entries[lower][lower_rank] = 0; // Kill rounding
        }
    }
}

Matrix mx_echelon(Matrix m) {
    // Returns the echelon form of m

    if (!m.rows || !m.cols) return NULL_MATRIX;

    Matrix echelon = mx_copy(m);

    __echelon_norm_elim(echelon);

    return echelon;
}

void __echelon_reduced(Matrix m) {
    // Assumes m is in echelon form and
    // eliminates entries above leading ones

    size_t rows = m.rows;
    size_t cols = m.cols;

    for (size_t r = 1; r < rows; ++r) {
        size_t rank = __entry_rank(m.entries[r], cols);

        if (rank == cols) break;

        for (size_t upper = 0; upper < r; ++upper) {
            float entry = m.entries[upper][rank];
            if (!entry) continue;

            __row_weighted_add(m, upper + 1, m.entries[r], entry, true);
        }
    }
}

Matrix mx_reduced_echelon(Matrix m) {
    // Returns the reduced echelon form of m

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (!rows || !cols) return NULL_MATRIX;

    Matrix echelon = mx_echelon(m);

    __echelon_reduced(echelon);

    return echelon;
}

bool __linear_identity_check(Matrix m) {
    // Checks if the first row*row section of the matrix is identity matrix

    for (size_t r = 0; r < m.rows; ++r) {
        for (size_t c = 0; c < m.rows; ++c) {
            float entry = m.entries[r][c];

            if (r == c && entry != 1) return false;
            else if (r != c && entry) return false;
        }
    }

    return true;
}

float* linear_solve(Matrix m) {
    // Tries to solve linear equation described by matrix m
    // using gaussian elimination. Supports m x (m+1) matrix

    size_t rows = m.rows;
    size_t cols = m.cols;

    if (!rows || !cols) return NULL;
    if (cols != rows + 1) return NULL;

    printf("Matrix has good format, attempting to solve system\n");

    Matrix reduced = mx_reduced_echelon(m);
    if (!__linear_identity_check(reduced)) return NULL;

    float* sol = malloc(rows * sizeof(float));
    for (size_t i = 0; i < rows; ++i) sol[i] = reduced.entries[i][cols - 1];

    mx_free(reduced);

    return sol;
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

Matrix mx_inverse(Matrix m) {
    // Computes the inverse matrix of m
    // using com(m)^T / det(m)

    if (!m.rows || !m.cols) return NULL_MATRIX;
    if (m.rows != m.cols) return NULL_MATRIX;

    float det = mx_det(m);
    if (!det) return NULL_MATRIX;

    Matrix comatrix = mx_comatrix(m);
    Matrix transposed = mx_transpose(comatrix);

    mx_scalar_mul(transposed, 1/det);

    mx_free(comatrix);

    return transposed;
}

