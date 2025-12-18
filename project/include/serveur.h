#ifndef SERVEUR_H
#define SERVEUR_H

#include "grid.h"
#include "robot.h"

// Fonction principale de validation des positions
void serveur_valider_positions(grid_t *grid, int N,
                               Robot *robots, int NB,
                               int *prop_y, int *prop_x);

// Fonctions de détection et vérification
int serveur_detecter_collision(Robot *robots, int NB,
                                int *prop_y, int *prop_x);
int serveur_tous_arrives(Robot *robots, int NB);
int serveur_compter_arrives(Robot *robots, int NB);

// Fonctions de statistiques
void serveur_calculer_stats(Robot *robots, int NB, int *distances_restantes);
double serveur_distance_moyenne(Robot *robots, int NB);
int serveur_robot_plus_eloigne(Robot *robots, int NB);

// Fonctions MPI
void serveur_valider_positions_mpi(grid_t *grid, int N, int NB_ROBOTS,
                                   int *prop_y, int *prop_x,
                                   int *validated_y, int *validated_x);
void serveur_afficher_coordination_mpi(int iteration, int NB_ROBOTS,
                                       int *prop_y, int *prop_x,
                                       int *validated_y, int *validated_x);

// Fonctions OpenMP
void serveur_valider_positions_openmp(grid_t *grid, int N,
                                      Robot *robots, int NB,
                                      int *prop_y, int *prop_x);

// Utilitaires
void serveur_afficher_etat(int iteration, int collisions, int arrives, int NB);
void serveur_log_mouvements(Robot *robots, int NB, 
                            int *prop_y, int *prop_x,
                            const char *filename);

#endif
