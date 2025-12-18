#ifndef UTILS_H
#define UTILS_H

// Structure de configuration
typedef struct {
    int N;
    int NB_ROBOTS;
    int NB_ITERATIONS;
} Config;

// Fonctions de lecture de configuration
void read_config(const char *filename, int *N, int *NB_ROBOTS, int *NB_ITERATIONS);
int load_config_path(Config *cfg, const char *filename);

// Fonctions de lecture de fichiers
char* read_image_file(const char *filename, int *length);

#endif
