#include <stdlib.h>
#include "../include/serveur.h"
#include "../include/grid.h"
#include "../include/robot.h"

void serveur_valider_positions(grid_t *grid, int N,
                               Robot *robots, int NB,
                               int *prop_y, int *prop_x)
{
    if (!grid || !*grid || !robots || !prop_y || !prop_x || N <= 0 || NB <= 0) return;

    grid_init(*grid, N);

    int cells = N * N;
    int *counts = (int *)calloc(cells, sizeof(int));
    int *winner = (int *)malloc(cells * sizeof(int));
    if (!counts || !winner) { free(counts); free(winner); return; }
    for (int i = 0; i < cells; ++i) winner[i] = -1;

    for (int i = 0; i < NB; ++i) {
        int y = prop_y[i];
        int x = prop_x[i];
        if (y < 0 || y >= N || x < 0 || x >= N) continue;
        int idx = y * N + x;
        counts[idx]++;
        if (winner[idx] == -1) winner[idx] = i;
    }

    for (int idx = 0; idx < cells; ++idx) {
        if (counts[idx] == 1 && winner[idx] != -1) {
            int y = idx / N;
            int x = idx % N;
            (*grid)[y][x] = winner[idx];
        }
    }

    free(counts);
    free(winner);

}
