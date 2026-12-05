#include <stdio.h>
#include <stdlib.h>

#include "matrix.h"

#define RANDOM true
#define SIZE 13

int main(int argc, char** argv) {
    Matrix m = mx_zero_init(SIZE, SIZE);

    if (RANDOM) {
        for (size_t row = 0; row < m.rows; ++row) {
            for (size_t col = 0; col < m.cols; ++col) {
                float n = (float)(rand() % 10);
                if (n < 3) n = 0;

                mx_set(m, row+1, col+1, n);
            }
        }
    } else {
        /* Build matrix yourself */

        for (size_t i = 0; i < SIZE; ++i) {
            mx_set(m, i+1, i+1, i+1);
        }
    }

    mx_display_wolfram(m);

    printf("\n");

    printf("%f\n", mx_det(m));
    printf("%f\n", mx_laplace_det(m));

    mx_free(m);

    return 0;
}

