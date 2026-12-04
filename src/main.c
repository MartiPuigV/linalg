#include <stdio.h>
#include <stdlib.h>

#include "matrix.h"

int main(int argc, char** argv) {
    size_t size = 500;

    Matrix m = mx_zero_init(size, size);

    for (size_t row = 0; row < m.rows; ++row) {
        for (size_t col = 0; col < m.cols; ++col) {
            float n = (float)(rand() % 10);
            if (n < 3) n = 0;

            mx_set(m, row+1, col+1, n);
        }
    }

    mx_display(m);

    printf("\n");

    printf("%f\n", mx_det(m));

    mx_free(m);

    return 0;
}

