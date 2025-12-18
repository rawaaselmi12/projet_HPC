#define _POSIX_C_SOURCE 200809L
#include "../include/rle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Fonction existante (gardez-la)
int rle_compress(int *input, int size, int *output) {
    int out_idx = 0;
    for (int i = 0; i < size; ) {
        int value = input[i];
        int run = 1;
        while (i + run < size && input[i + run] == value)
            run++;
        output[out_idx++] = value;
        output[out_idx++] = run;
        i += run;
    }
    return out_idx; // taille compressée
}

/**
 * Compression RLE pour chaînes de caractères
 * Format de sortie: "caractère compteur caractère compteur ..."
 * Exemple: "AAABBC" -> "A3B2C1"
 */
char* compress_rle(const char *input, int *output_length) {
    if (!input || !output_length) {
        if (output_length) *output_length = 0;
        return NULL;
    }

    int input_len = strlen(input);
    if (input_len == 0) {
        *output_length = 0;
        return strdup("");
    }

    // Allocation maximale possible (chaque caractère différent)
    // Format: char + count (max 10 chiffres) + espace
    char *output = (char *)malloc(input_len * 12 + 1);
    if (!output) {
        *output_length = 0;
        return NULL;
    }

    int out_pos = 0;
    int i = 0;

    while (i < input_len) {
        char current = input[i];
        int count = 1;

        // Compter les répétitions
        while (i + count < input_len && input[i + count] == current) {
            count++;
        }

        // Écrire le caractère et son compteur
        out_pos += sprintf(output + out_pos, "%c%d", current, count);

        i += count;
    }

    output[out_pos] = '\0';
    *output_length = out_pos;

    // Réallocation pour économiser la mémoire
    char *final_output = (char *)realloc(output, out_pos + 1);
    return final_output ? final_output : output;
}

/**
 * Décompression RLE pour chaînes de caractères
 * Format d'entrée: "caractère compteur caractère compteur ..."
 * Exemple: "A3B2C1" -> "AAABBC"
 */
char* decompress_rle(const char *compressed, int *output_length) {
    if (!compressed || !output_length) {
        if (output_length) *output_length = 0;
        return NULL;
    }

    int compressed_len = strlen(compressed);
    if (compressed_len == 0) {
        *output_length = 0;
        return strdup("");
    }

    // Estimation de la taille maximale décompressée
    int estimated_size = compressed_len * 10;
    char *output = (char *)malloc(estimated_size + 1);
    if (!output) {
        *output_length = 0;
        return NULL;
    }

    int out_pos = 0;
    int i = 0;

    while (i < compressed_len) {
        // Lire le caractère
        char current = compressed[i++];

        // Lire le compteur
        int count = 0;
        while (i < compressed_len && compressed[i] >= '0' && compressed[i] <= '9') {
            count = count * 10 + (compressed[i] - '0');
            i++;
        }

        // Vérifier si on a besoin de plus d'espace
        if (out_pos + count >= estimated_size) {
            estimated_size = out_pos + count + 1000;
            char *new_output = (char *)realloc(output, estimated_size + 1);
            if (!new_output) {
                free(output);
                *output_length = 0;
                return NULL;
            }
            output = new_output;
        }

        // Écrire le caractère count fois
        for (int j = 0; j < count; j++) {
            output[out_pos++] = current;
        }
    }

    output[out_pos] = '\0';
    *output_length = out_pos;

    // Réallocation pour économiser la mémoire
    char *final_output = (char *)realloc(output, out_pos + 1);
    return final_output ? final_output : output;
}
