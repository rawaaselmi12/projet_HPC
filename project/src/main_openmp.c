#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <omp.h>
#include "../include/robot.h"
#include "../include/grid.h"
#include "../include/serveur.h"
#include "../include/rle.h"
#include "../include/utils.h"

int main(int argc, char *argv[]) {
    srand(time(NULL));
    
    // Lire le fichier de configuration
    int N, NB_ROBOTS, NB_ITERATIONS;
    read_config("data/config.txt", &N, &NB_ROBOTS, &NB_ITERATIONS);

    // Nombre de threads (par défaut = nombre de robots, ou spécifié en argument)
    int num_threads = NB_ROBOTS;
    if (argc > 2) {
        num_threads = atoi(argv[2]);
    }
    
    printf(" Simulation OpenMP \n");
    printf("Grille: %dx%d, Robots: %d, Itérations: %d, Threads: %d\n\n", 
           N, N, NB_ROBOTS, NB_ITERATIONS, num_threads);

    // Allouer la grille
    grid_t grid = malloc(N * sizeof(int*));
    for (int i = 0; i < N; i++) {
        grid[i] = malloc(N * sizeof(int));
    }
    grid_init(grid, N);

    // Initialiser les robots
    Robot *robots = malloc(NB_ROBOTS * sizeof(Robot));
    for (int i = 0; i < NB_ROBOTS; i++) {
        robots[i].id = i;
        robots[i].x = rand() % N;
        robots[i].y = rand() % N;
        robots[i].tx = rand() % N;
        robots[i].ty = rand() % N;
        grid[robots[i].x][robots[i].y] = i;
        printf("Robot %d: (%d,%d) -> (%d,%d)\n", 
               i, robots[i].x, robots[i].y, robots[i].tx, robots[i].ty);
    }
    printf("\n");

    // Démarrer le chronomètre
    double start_time = omp_get_wtime();

    // Boucle de simulation
    for (int iter = 0; iter < NB_ITERATIONS; iter++) {
        printf("--- Itération %d ---\n", iter + 1);

        // Tableaux pour stocker les positions proposées
        int *proposed_x = malloc(NB_ROBOTS * sizeof(int));
        int *proposed_y = malloc(NB_ROBOTS * sizeof(int));

        // Phase 1: Chaque robot calcule son déplacement (en parallèle)
        #pragma omp parallel for num_threads(num_threads)
        for (int i = 0; i < NB_ROBOTS; i++) {
            if (robots[i].x != robots[i].tx || robots[i].y != robots[i].ty) {
                // Calculer le prochain déplacement
                int dx = 0, dy = 0;
                if (robots[i].x < robots[i].tx) dx = 1;
                else if (robots[i].x > robots[i].tx) dx = -1;
                if (robots[i].y < robots[i].ty) dy = 1;
                else if (robots[i].y > robots[i].ty) dy = -1;

                proposed_x[i] = robots[i].x + dx;
                proposed_y[i] = robots[i].y + dy;
            } else {
                // Déjà à destination
                proposed_x[i] = robots[i].x;
                proposed_y[i] = robots[i].y;
            }
        }

        // Phase 2: Coordination centralisée (section critique)
        #pragma omp critical
        {
            // Nettoyer la grille
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < N; j++) {
                    grid[i][j] = -1;
                }
            }

            // Détecter les collisions et valider les positions
            int *validated_x = malloc(NB_ROBOTS * sizeof(int));
            int *validated_y = malloc(NB_ROBOTS * sizeof(int));
            int *moved = calloc(NB_ROBOTS, sizeof(int));

            for (int i = 0; i < NB_ROBOTS; i++) {
                validated_x[i] = robots[i].x;
                validated_y[i] = robots[i].y;
            }

            // Vérifier les conflits
            for (int i = 0; i < NB_ROBOTS; i++) {
                int conflict = 0;
                
                // Vérifier si un autre robot veut aller à la même position
                for (int j = 0; j < NB_ROBOTS; j++) {
                    if (i != j && proposed_x[i] == proposed_x[j] && 
                        proposed_y[i] == proposed_y[j]) {
                        // Collision détectée - appliquer règle de priorité
                        if (robots[i].id < robots[j].id) {
                            // Robot i a la priorité
                            conflict = 0;
                        } else {
                            // Robot j a la priorité
                            conflict = 1;
                            break;
                        }
                    }
                }

                if (!conflict) {
                    validated_x[i] = proposed_x[i];
                    validated_y[i] = proposed_y[i];
                    moved[i] = 1;
                }
            }

            // Mettre à jour les positions des robots
            for (int i = 0; i < NB_ROBOTS; i++) {
                robots[i].x = validated_x[i];
                robots[i].y = validated_y[i];
                grid[robots[i].x][robots[i].y] = i;
                
                if (moved[i]) {
                    printf("Robot %d est  déplacé à (%d,%d)\n", i, robots[i].x, robots[i].y);
                } else {
                    printf("Robot %d reste en (%d,%d) [conflit]\n", i, robots[i].x, robots[i].y);
                }
            }

            free(validated_x);
            free(validated_y);
            free(moved);
        }

        // Afficher la grille
        grid_display(grid, N);
        printf("\n");

        free(proposed_x);
        free(proposed_y);
    }

    double end_time = omp_get_wtime();
    printf(" Le temps d'exécution : %.4f secondes\n\n", end_time - start_time);

    // ====== Test de compression RLE avec OpenMP ======
    printf("compression RLE_OpenMP \n");
    
    // Lire l'image depuis le fichier (ou utiliser données par défaut)
    int data_length;
    char *test_data = read_image_file("data/image_test.txt", &data_length);

    if (test_data == NULL) {
        printf("Utilisation de données de test par défaut\n");
        test_data = strdup("AAAABBBBBCCCCCCDDDDDDDDEEEEEE");
        data_length = strlen(test_data);
    }

    // Compression
    double rle_start = omp_get_wtime();
    RLEResult compressed = compress_rle_openmp(test_data, data_length, num_threads);
    double rle_end = omp_get_wtime();
    
    printf("Compression RLE avec %d threads: %.6f secondes\n\n", num_threads, rle_end - rle_start);
    printf("Taille compressée: %d paires\n", compressed.size);
    printf("Paires compressées: ");
    for (int i = 0; i < compressed.size; i++) {
        printf("(%c,%d) ", compressed.pairs[i].value, compressed.pairs[i].count);
    }
    printf("\n");

    // Décompression
    double decomp_start = omp_get_wtime();
    char *decompressed = decompress_rle_openmp(compressed, num_threads);
    double decomp_end = omp_get_wtime();
    
    printf("Décompression RLE avec %d threads: %.6f secondes\n", num_threads, decomp_end - decomp_start);
    
    // Vérification
    if (strcmp(test_data, decompressed) == 0) {
        printf("Compression réussie!\n");
        printf("Taux de compression: %.2f%%\n", 
               (1.0 - (float)(compressed.size * 2) / data_length) * 100);
    } else {
        printf("Erreur: données non compatibles\n");
    }

    // Libérer la mémoire
    free(test_data);
    free(decompressed);
    free_rle_result(compressed);

    // Libération mémoire
    for (int i = 0; i < N; i++) {
        free(grid[i]);
    }
    free(grid);
    free(robots);

    return 0;
}
