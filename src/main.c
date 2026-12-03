#include <stdio.h>
#include <stdlib.h>

#include "matrix.h"

int main(int argc, char** argv) {
    size_t size = 10;

    Matrix m = mx_zero_init(size, size+1);

    for (size_t row = 0; row < m.rows; ++row) {
        for (size_t col = 0; col < m.cols; ++col) {
            float n = (float)(rand() % 10);
            if (n < 1) n = 0;

            mx_set(m, row+1, col+1, n);
        }
    }

    mx_display(m);

    printf("\n");

    Matrix ech = mx_reduced_echelon(m);

    mx_display(ech);

    printf("\n");

    mx_free(ech);
    mx_free(m);

    return 0;
}

