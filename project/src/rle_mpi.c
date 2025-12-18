#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>
#include "../include/rle.h"

#define MASTER 0

/**
 * Compression RLE distribuée avec MPI
 * Chaque processus compresse un bloc de l'image
 * Le master collecte et assemble tous les résultats
 */
char* compress_rle_mpi(const char *input, int input_length, int *output_length, 
                       int rank, int size) {
    if (!input || input_length <= 0) {
        *output_length = 0;
        return NULL;
    }

    // Calcul de la taille du bloc pour ce processus
    int block_size = (input_length + size - 1) / size;
    int start = rank * block_size;
    int end = (start + block_size > input_length) ? input_length : start + block_size;
    int local_size = end - start;

    if (local_size <= 0) {
        *output_length = 0;
        return NULL;
    }

    // Extraction du bloc local
    char *local_input = (char *)malloc(local_size + 1);
    if (!local_input) {
        *output_length = 0;
        return NULL;
    }
    memcpy(local_input, input + start, local_size);
    local_input[local_size] = '\0';

    // Compression locale du bloc avec la fonction séquentielle
    int local_compressed_length;
    char *local_compressed = compress_rle(local_input, &local_compressed_length);
    free(local_input);

    if (!local_compressed) {
        *output_length = 0;
        return NULL;
    }

    // Le master collecte tous les résultats
    if (rank == MASTER) {
        // Allocation pour stocker les longueurs de tous les processus
        int *all_lengths = (int *)malloc(size * sizeof(int));
        if (!all_lengths) {
            free(local_compressed);
            *output_length = 0;
            return NULL;
        }

        // Collecte des longueurs
        MPI_Gather(&local_compressed_length, 1, MPI_INT, 
                   all_lengths, 1, MPI_INT, MASTER, MPI_COMM_WORLD);

        // Calcul de la taille totale
        int total_length = 0;
        for (int i = 0; i < size; i++) {
            total_length += all_lengths[i];
        }

        // Allocation du buffer final
        char *final_compressed = (char *)malloc(total_length + 1);
        if (!final_compressed) {
            free(all_lengths);
            free(local_compressed);
            *output_length = 0;
            return NULL;
        }

        int offset = 0;

        // Copie du bloc du master
        if (local_compressed_length > 0) {
            memcpy(final_compressed + offset, local_compressed, local_compressed_length);
            offset += local_compressed_length;
        }

        // Réception des blocs des autres processus
        for (int i = 1; i < size; i++) {
            if (all_lengths[i] > 0) {
                char *temp_buffer = (char *)malloc(all_lengths[i]);
                if (temp_buffer) {
                    MPI_Recv(temp_buffer, all_lengths[i], MPI_CHAR,
                             i, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    memcpy(final_compressed + offset, temp_buffer, all_lengths[i]);
                    offset += all_lengths[i];
                    free(temp_buffer);
                }
            }
        }

        final_compressed[total_length] = '\0';
        *output_length = total_length;

        free(all_lengths);
        free(local_compressed);
        return final_compressed;
    } else {
        // Les workers envoient leurs longueurs au master
        MPI_Gather(&local_compressed_length, 1, MPI_INT, 
                   NULL, 0, MPI_INT, MASTER, MPI_COMM_WORLD);
        
        // Les workers envoient leurs résultats compressés au master
        if (local_compressed_length > 0) {
            MPI_Send(local_compressed, local_compressed_length, MPI_CHAR,
                     MASTER, 0, MPI_COMM_WORLD);
        }

        free(local_compressed);
        *output_length = 0;
        return NULL;
    }
}

/**
 * Décompression RLE distribuée avec MPI
 * Le master distribue les blocs compressés aux processus
 * Chaque processus décompresse son bloc localement
 */
char* decompress_rle_mpi(const char *compressed, int compressed_length,
                         int *output_length, int rank, int size) {
    if (!compressed || compressed_length <= 0) {
        *output_length = 0;
        return NULL;
    }

    // Calcul de la taille du bloc pour ce processus
    int block_size = (compressed_length + size - 1) / size;
    int start = rank * block_size;
    int end = (start + block_size > compressed_length) ? compressed_length : start + block_size;
    int local_size = end - start;

    if (local_size <= 0) {
        *output_length = 0;
        return NULL;
    }

    // Extraction du bloc local compressé
    char *local_compressed = (char *)malloc(local_size + 1);
    if (!local_compressed) {
        *output_length = 0;
        return NULL;
    }
    memcpy(local_compressed, compressed + start, local_size);
    local_compressed[local_size] = '\0';

    // Décompression locale avec la fonction séquentielle
    int local_decompressed_length;
    char *local_decompressed = decompress_rle(local_compressed, &local_decompressed_length);
    free(local_compressed);

    if (!local_decompressed) {
        *output_length = 0;
        return NULL;
    }

    // Collection des résultats par le master
    if (rank == MASTER) {
        // Allocation pour les longueurs
        int *all_lengths = (int *)malloc(size * sizeof(int));
        if (!all_lengths) {
            free(local_decompressed);
            *output_length = 0;
            return NULL;
        }

        // Collecte des longueurs
        MPI_Gather(&local_decompressed_length, 1, MPI_INT,
                   all_lengths, 1, MPI_INT, MASTER, MPI_COMM_WORLD);

        // Calcul de la taille totale
        int total_length = 0;
        for (int i = 0; i < size; i++) {
            total_length += all_lengths[i];
        }

        // Allocation du buffer final
        char *final_decompressed = (char *)malloc(total_length + 1);
        if (!final_decompressed) {
            free(all_lengths);
            free(local_decompressed);
            *output_length = 0;
            return NULL;
        }

        int offset = 0;

        // Copie du bloc du master
        if (local_decompressed_length > 0) {
            memcpy(final_decompressed + offset, local_decompressed, local_decompressed_length);
            offset += local_decompressed_length;
        }

        // Réception des blocs des autres processus
        for (int i = 1; i < size; i++) {
            if (all_lengths[i] > 0) {
                char *temp_buffer = (char *)malloc(all_lengths[i]);
                if (temp_buffer) {
                    MPI_Recv(temp_buffer, all_lengths[i], MPI_CHAR,
                             i, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    memcpy(final_decompressed + offset, temp_buffer, all_lengths[i]);
                    offset += all_lengths[i];
                    free(temp_buffer);
                }
            }
        }

        final_decompressed[total_length] = '\0';
        *output_length = total_length;

        free(all_lengths);
        free(local_decompressed);
        return final_decompressed;
    } else {
        // Les workers envoient leurs longueurs
        MPI_Gather(&local_decompressed_length, 1, MPI_INT,
                   NULL, 0, MPI_INT, MASTER, MPI_COMM_WORLD);
        
        // Les workers envoient leurs résultats décompressés
        if (local_decompressed_length > 0) {
            MPI_Send(local_decompressed, local_decompressed_length, MPI_CHAR,
                     MASTER, 1, MPI_COMM_WORLD);
        }

        free(local_decompressed);
        *output_length = 0;
        return NULL;
    }
}

/**
 * Version simplifiée pour un seul appel depuis main_mpi.c
 * Utilisée directement par les robots workers
 */
char* compress_rle_simple(const char *input, int *output_length) {
    return compress_rle(input, output_length);
}
