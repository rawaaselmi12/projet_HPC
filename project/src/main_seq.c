#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../include/utils.h"
#include "../include/grid.h"
#include "../include/robot.h"
#include "../include/serveur.h"
#include "../include/rle.h"

int main(int argc, char *argv[]) {
    // Usage : ./compile/main_seq data/config.txt
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <config_file>\n", argv[0]);
        return 1;
    }
    printf(">>> POINT 1: Démarrage\n");
    fflush(stdout);
    // Charger configuration via un chemin
    Config cfg;
    printf(">>> POINT 2: Chargement config depuis %s\n", argv[1]);
    fflush(stdout);
    if (!load_config_path(&cfg, argv[1])) {
        fprintf(stderr, "Erreur : échec de lecture de la configuration '%s'\n", argv[1]);
        return 1;
    }
    printf(">>> POINT 3: Config chargée - N=%d, NB_ROBOTS=%d, ITERATIONS=%d\n", 
           cfg.N, cfg.NB_ROBOTS, cfg.NB_ITERATIONS);
    fflush(stdout);
    
    int N     = cfg.N;
    int NB    = cfg.NB_ROBOTS;
    int STEPS = cfg.NB_ITERATIONS;
    
    // VÉRIFICATION DES VALEURS
    if (N <= 0 || N > 10000) {
        fprintf(stderr, "ERREUR: N=%d invalide (doit être entre 1 et 10000)\n", N);
        return 1;
    }
    if (NB <= 0 || NB > 10000) {
        fprintf(stderr, "ERREUR: NB_ROBOTS=%d invalide\n", NB);
        return 1;
    }
    if (STEPS < 0) {
        fprintf(stderr, "ERREUR: NB_ITERATIONS=%d invalide\n", STEPS);
        return 1;
    }
    
    printf(">>> POINT 4: Initialisation random\n");
    fflush(stdout);
    srand((unsigned)time(NULL));
    
    // Allouer grille dynamique (N lignes x N colonnes)
    printf(">>> POINT 5: Allocation grille %dx%d\n", N, N);
    fflush(stdout);
    
    int **grid = (int **)malloc(N * sizeof(int *));
    if (!grid) { 
        perror("malloc grid"); 
        return 1; 
    }
    
    for (int y = 0; y < N; y++) {
        grid[y] = (int *)calloc(N, sizeof(int));  // calloc initialise à 0
        if (!grid[y]) { 
            perror("malloc grid row");
            // Libérer les lignes déjà allouées
            for (int j = 0; j < y; j++) free(grid[j]);
            free(grid);
            return 1; 
        }
    }
    
    printf(">>> POINT 6: Allocation robots (NB=%d)\n", NB);
    fflush(stdout);
    
    // Allouer robots
    Robot *robots = (Robot *)malloc(NB * sizeof(Robot));
    if (!robots) { 
        perror("malloc robots");
        for (int y = 0; y < N; y++) free(grid[y]);
        free(grid);
        return 1; 
    }
    
    printf(">>> POINT 7: Initialisation robots\n");
    fflush(stdout);
    
    // Initialisation des robots
    for (int i = 0; i < NB; i++) {
        robots[i].id = i;
        robots[i].x  = rand() % N;  // colonne
        robots[i].y  = rand() % N;  // ligne
        robots[i].tx = rand() % N;
        robots[i].ty = rand() % N;
        printf("    Robot %d: position(%d,%d) -> cible(%d,%d)\n", 
               i, robots[i].x, robots[i].y, robots[i].tx, robots[i].ty);
    }
    
    printf("\n--- Simulation Séquentielle ---\n");
    fflush(stdout);
    
    // Préparer les tableaux de propositions
    printf(">>> POINT 8: Allocation propositions\n");
    fflush(stdout);
    
    int *prop_y = (int *)malloc(NB * sizeof(int));
    int *prop_x = (int *)malloc(NB * sizeof(int));
    if (!prop_y || !prop_x) {
        perror("malloc propositions");
        for (int y = 0; y < N; y++) free(grid[y]);
        free(grid);
        free(robots);
        if (prop_y) free(prop_y);
        if (prop_x) free(prop_x);
        return 1;
    }
    
    printf(">>> POINT 9: Début boucle simulation (%d étapes)\n", STEPS);
    fflush(stdout);
    
    // Boucle de simulation
    for (int s = 0; s < STEPS; s++) {
        printf(">>> Étape %d/%d\n", s+1, STEPS);
        fflush(stdout);
        
        // Phase "proposition"
        for (int i = 0; i < NB; i++) {
            Robot tmp = robots[i];
            robot_move_toward_target(&tmp);
            
            // Clamper pour éviter de sortir de la grille
            if (tmp.x < 0) tmp.x = 0; 
            else if (tmp.x >= N) tmp.x = N - 1;
            if (tmp.y < 0) tmp.y = 0; 
            else if (tmp.y >= N) tmp.y = N - 1;
            
            prop_y[i] = tmp.y;
            prop_x[i] = tmp.x;
        }
        
        // Phase "validation"
        serveur_valider_positions(&grid, N, robots, NB, prop_y, prop_x);
        
        // Affichage
        printf("Étape %d:\n", s);
        grid_display(grid, N);
    }
    
    printf(">>> POINT 10: Test compression RLE\n");
    fflush(stdout);
    
    // Test compression RLE
    int data[10] = {1,1,1,2,2,3,3,3,3,1};
    int out[20];
    int size = rle_compress(data, 10, out);
    printf("RLE (valeur,count) : ");
    for (int i = 0; i < size; i++)
        printf("%d ", out[i]);
    printf("\n");
    
    printf(">>> POINT 11: Libération mémoire\n");
    fflush(stdout);
    
    // Libération
    free(prop_y);
    free(prop_x);
    for (int y = 0; y < N; y++) free(grid[y]);
    free(grid);
    free(robots);
    
    printf(">>> POINT 12: Programme terminé avec succès\n");
    return 0;
}
