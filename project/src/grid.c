#include <stdio.h>
#include <stdlib.h>
#include "../include/grid.h"

void grid_init(grid_t grid, int N) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            grid[i][j] = -1;
}

void grid_display(grid_t grid, int N) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (grid[i][j] == -1) printf(". ");
            else printf("%d ", grid[i][j]);
        }
        printf("\n");
}
    printf("\n");
}

