#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/utils.h"

void read_config(const char *filename, int *N, int *NB_ROBOTS, int *NB_ITERATIONS) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Erreur: impossible d'ouvrir %s\n", filename);
        *N = 10;
        *NB_ROBOTS = 3;
        *NB_ITERATIONS = 5;
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "N=%d", N) == 1) continue;
        if (sscanf(line, "NB_ROBOTS=%d", NB_ROBOTS) == 1) continue;
        if (sscanf(line, "NB_ITERATIONS=%d", NB_ITERATIONS) == 1) continue;
    }

    fclose(f);
}

int load_config_path(Config *cfg, const char *filename) {
    if (!cfg || !filename) return 0;
    
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Erreur: impossible d'ouvrir %s\n", filename);
        return 0;
    }

    cfg->N = 10;
    cfg->NB_ROBOTS = 3;
    cfg->NB_ITERATIONS = 5;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "N=%d", &cfg->N) == 1) continue;
        if (sscanf(line, "NB_ROBOTS=%d", &cfg->NB_ROBOTS) == 1) continue;
        if (sscanf(line, "NB_ITERATIONS=%d", &cfg->NB_ITERATIONS) == 1) continue;
    }

    fclose(f);
    return 1;
}

char* read_image_file(const char *filename, int *length) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Erreur: impossible d'ouvrir %s\n", filename);
        *length = 0;
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = (char *)malloc(file_size + 1);
    if (!buffer) {
        fclose(f);
        *length = 0;
        return NULL;
    }

    size_t read_size = fread(buffer, 1, file_size, f);
    buffer[read_size] = '\0';

    // Enlever les retours à la ligne
    int write_pos = 0;
    for (size_t i = 0; i < read_size; i++) {
        if (buffer[i] != '\n' && buffer[i] != '\r') {
            buffer[write_pos++] = buffer[i];
        }
    }
    buffer[write_pos] = '\0';

    *length = write_pos;
    fclose(f);
    return buffer;
}
