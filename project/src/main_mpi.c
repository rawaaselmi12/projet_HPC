#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include "../include/robot.h"
#include "../include/grid.h"
#include "../include/serveur.h"
#include "../include/utils.h"
#include "../include/rle.h"

#define MASTER 0

int main(int argc, char *argv[]) {
    int rank, size;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc < 2) {
        if (rank == MASTER) {
            fprintf(stderr, "Usage: mpirun -np <N> %s <config_file>\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }

    int N, NB_ROBOTS, NB_ITERATIONS;
    
    // Lecture de configuration par le master
    if (rank == MASTER) {
        read_config(argv[1], &N, &NB_ROBOTS, &NB_ITERATIONS);
        printf("=== Configuration MPI ===\n");
        printf("Grille: %dx%d\n", N, N);
        printf("Robots: %d\n", NB_ROBOTS);
        printf("Iterations: %d\n", NB_ITERATIONS);
        printf("Processus: %d\n", size);
        printf("========================\n\n");
    }

    // Broadcast des paramètres à tous les processus
    MPI_Bcast(&N, 1, MPI_INT, MASTER, MPI_COMM_WORLD);
    MPI_Bcast(&NB_ROBOTS, 1, MPI_INT, MASTER, MPI_COMM_WORLD);
    MPI_Bcast(&NB_ITERATIONS, 1, MPI_INT, MASTER, MPI_COMM_WORLD);

    // Vérification: au moins NB_ROBOTS+1 processus (robots + coordinateur)
    if (size < NB_ROBOTS + 1) {
        if (rank == MASTER) {
            fprintf(stderr, "Erreur: il faut au moins %d processus (1 coordinateur + %d robots)\n",
                    NB_ROBOTS + 1, NB_ROBOTS);
        }
        MPI_Finalize();
        return 1;
    }

    double start_time = MPI_Wtime();

    // ============================================
    // PROCESSUS MASTER (Coordinateur / Robot-chef)
    // ============================================
    if (rank == MASTER) {
        // Allocation de la grille
        grid_t grid = (grid_t)malloc(N * sizeof(int *));
        for (int i = 0; i < N; i++) {
            grid[i] = (int *)malloc(N * sizeof(int));
        }

        // Initialisation des robots
        Robot *robots = (Robot *)malloc(NB_ROBOTS * sizeof(Robot));
        for (int i = 0; i < NB_ROBOTS; i++) {
            robots[i].id = i;
            robots[i].x = rand() % N;
            robots[i].y = rand() % N;
            robots[i].tx = rand() % N;
            robots[i].ty = rand() % N;
        }

        // Envoi des positions initiales et cibles à chaque robot
        for (int i = 0; i < NB_ROBOTS; i++) {
            int robot_rank = i + 1;
            MPI_Send(&robots[i], sizeof(Robot), MPI_BYTE, robot_rank, 0, MPI_COMM_WORLD);
        }

        int *prop_x = (int *)malloc(NB_ROBOTS * sizeof(int));
        int *prop_y = (int *)malloc(NB_ROBOTS * sizeof(int));

        // Boucle de simulation
        for (int iter = 0; iter < NB_ITERATIONS; iter++) {
            printf("\n=== Iteration %d ===\n", iter + 1);

            // Réception des positions proposées par tous les robots
            for (int i = 0; i < NB_ROBOTS; i++) {
                int robot_rank = i + 1;
                int pos[2];
                MPI_Recv(pos, 2, MPI_INT, robot_rank, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                prop_y[i] = pos[0];
                prop_x[i] = pos[1];
            }

            // Validation des positions (détection de collisions)
            serveur_valider_positions(&grid, N, robots, NB_ROBOTS, prop_y, prop_x);

            // Mise à jour des positions des robots
            for (int i = 0; i < NB_ROBOTS; i++) {
                robots[i].y = prop_y[i];
                robots[i].x = prop_x[i];
            }

            // Envoi des positions validées à chaque robot
            for (int i = 0; i < NB_ROBOTS; i++) {
                int robot_rank = i + 1;
                int validated[2] = {robots[i].y, robots[i].x};
                MPI_Send(validated, 2, MPI_INT, robot_rank, 2, MPI_COMM_WORLD);
            }

            // Affichage de la grille
            grid_display(grid, N);
        }

        // Compression RLE distribuée (master coordonne)
        printf("\n=== Traitement d'image RLE (MPI) ===\n");
        int img_length;
        char *image_data = read_image_file("data/image_test.txt", &img_length);
        
        if (image_data && img_length > 0) {
            printf("Image originale (%d caractères): %s\n", img_length, image_data);
            
            // Distribution des blocs aux processus robots
            int block_size = (img_length + NB_ROBOTS - 1) / NB_ROBOTS;
            
            for (int i = 0; i < NB_ROBOTS; i++) {
                int robot_rank = i + 1;
                int start = i * block_size;
                int end = (start + block_size > img_length) ? img_length : start + block_size;
                int local_size = end - start;
                
                MPI_Send(&local_size, 1, MPI_INT, robot_rank, 3, MPI_COMM_WORLD);
                if (local_size > 0) {
                    MPI_Send(image_data + start, local_size, MPI_CHAR, robot_rank, 4, MPI_COMM_WORLD);
                }
            }
            
            // Réception des résultats compressés
            printf("\nRésultats de compression RLE par robot:\n");
            for (int i = 0; i < NB_ROBOTS; i++) {
                int robot_rank = i + 1;
                int compressed_length;
                MPI_Recv(&compressed_length, 1, MPI_INT, robot_rank, 5, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                
                if (compressed_length > 0) {
                    char *compressed = (char *)malloc(compressed_length + 1);
                    MPI_Recv(compressed, compressed_length, MPI_CHAR, robot_rank, 6, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    compressed[compressed_length] = '\0';
                    printf("  Robot %d: %s\n", i, compressed);
                    free(compressed);
                }
            }
            
            free(image_data);
        }

        double end_time = MPI_Wtime();
        printf("\n=== Performance ===\n");
        printf("Temps total: %.6f secondes\n", end_time - start_time);

        // Libération mémoire
        for (int i = 0; i < N; i++) free(grid[i]);
        free(grid);
        free(robots);
        free(prop_x);
        free(prop_y);
    }
    // ============================================
    // PROCESSUS ROBOTS (Workers)
    // ============================================
    else if (rank <= NB_ROBOTS) {
        Robot my_robot;
        
        // Réception de la position initiale et cible
        MPI_Recv(&my_robot, sizeof(Robot), MPI_BYTE, MASTER, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // Boucle de simulation
        for (int iter = 0; iter < NB_ITERATIONS; iter++) {
            // Calcul du prochain déplacement
            int next_y = my_robot.y;
            int next_x = my_robot.x;

            // Déplacement vers la cible
            if (my_robot.x < my_robot.tx) next_x++;
            else if (my_robot.x > my_robot.tx) next_x--;
            
            if (my_robot.y < my_robot.ty) next_y++;
            else if (my_robot.y > my_robot.ty) next_y--;

            // Vérification des limites
            if (next_x < 0) next_x = 0;
            if (next_x >= N) next_x = N - 1;
            if (next_y < 0) next_y = 0;
            if (next_y >= N) next_y = N - 1;

            // Envoi de la position proposée au coordinateur
            int proposed[2] = {next_y, next_x};
            MPI_Send(proposed, 2, MPI_INT, MASTER, 1, MPI_COMM_WORLD);

            // Réception de la position validée
            int validated[2];
            MPI_Recv(validated, 2, MPI_INT, MASTER, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            my_robot.y = validated[0];
            my_robot.x = validated[1];
        }

        // Traitement RLE: réception d'un bloc d'image
        int local_size;
        MPI_Recv(&local_size, 1, MPI_INT, MASTER, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        
        if (local_size > 0) {
            char *local_data = (char *)malloc(local_size + 1);
            MPI_Recv(local_data, local_size, MPI_CHAR, MASTER, 4, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            local_data[local_size] = '\0';
            
            // Compression RLE locale
            int compressed_length;
            char *compressed = compress_rle(local_data, &compressed_length);
            
            // Envoi du résultat compressé
            MPI_Send(&compressed_length, 1, MPI_INT, MASTER, 5, MPI_COMM_WORLD);
            MPI_Send(compressed, compressed_length, MPI_CHAR, MASTER, 6, MPI_COMM_WORLD);
            
            free(local_data);
            free(compressed);
        } else {
            int zero = 0;
            MPI_Send(&zero, 1, MPI_INT, MASTER, 5, MPI_COMM_WORLD);
        }
    }

    MPI_Finalize();
    return 0;
}
