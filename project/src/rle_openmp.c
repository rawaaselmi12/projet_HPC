#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
#include "../include/rle.h"

RLEResult compress_rle_openmp(const char *data, int length, int num_threads) {
    if (length == 0) {
        RLEResult result = {NULL, 0};
        return result;
    }

    omp_set_num_threads(num_threads);
    int block_size = (length + num_threads - 1) / num_threads;
    
    RLEPair **local_results = malloc(num_threads * sizeof(RLEPair*));
    int *local_sizes = calloc(num_threads, sizeof(int));
    int *local_capacities = malloc(num_threads * sizeof(int));

    for (int i = 0; i < num_threads; i++) {
        local_capacities[i] = block_size;
        local_results[i] = malloc(local_capacities[i] * sizeof(RLEPair));
    }

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        int start = tid * block_size;
        int end = (start + block_size < length) ? start + block_size : length;

        if (start < length) {
            char current = data[start];
            int count = 1;

            for (int i = start + 1; i < end; i++) {
                if (data[i] == current) {
                    count++;
                } else {
                    if (local_sizes[tid] >= local_capacities[tid]) {
                        local_capacities[tid] *= 2;
                        local_results[tid] = realloc(local_results[tid], 
                                                     local_capacities[tid] * sizeof(RLEPair));
                    }
                    local_results[tid][local_sizes[tid]].value = current;
                    local_results[tid][local_sizes[tid]].count = count;
                    local_sizes[tid]++;
                    current = data[i];
                    count = 1;
                }
            }

            if (local_sizes[tid] >= local_capacities[tid]) {
                local_capacities[tid] *= 2;
                local_results[tid] = realloc(local_results[tid], 
                                             local_capacities[tid] * sizeof(RLEPair));
            }
            local_results[tid][local_sizes[tid]].value = current;
            local_results[tid][local_sizes[tid]].count = count;
            local_sizes[tid]++;
        }
    }

    int total_size = 0;
    for (int i = 0; i < num_threads; i++) {
        total_size += local_sizes[i];
    }

    RLEPair *merged = malloc(total_size * sizeof(RLEPair));
    int merged_count = 0;

    for (int i = 0; i < num_threads; i++) {
        for (int j = 0; j < local_sizes[i]; j++) {
            if (merged_count > 0 && 
                merged[merged_count - 1].value == local_results[i][j].value) {
                merged[merged_count - 1].count += local_results[i][j].count;
            } else {
                merged[merged_count++] = local_results[i][j];
            }
        }
    }

    for (int i = 0; i < num_threads; i++) {
        free(local_results[i]);
    }
    free(local_results);
    free(local_sizes);
    free(local_capacities);

    merged = realloc(merged, merged_count * sizeof(RLEPair));
    RLEResult result = {merged, merged_count};
    return result;
}

char* decompress_rle_openmp(RLEResult compressed, int num_threads) {
    if (compressed.size == 0) {
        return NULL;
    }

    int total_length = 0;
    for (int i = 0; i < compressed.size; i++) {
        total_length += compressed.pairs[i].count;
    }

    char *result = malloc((total_length + 1) * sizeof(char));
    omp_set_num_threads(num_threads);

    int *positions = malloc(compressed.size * sizeof(int));
    positions[0] = 0;
    for (int i = 1; i < compressed.size; i++) {
        positions[i] = positions[i-1] + compressed.pairs[i-1].count;
    }

    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < compressed.size; i++) {
        int pos = positions[i];
        char value = compressed.pairs[i].value;
        int count = compressed.pairs[i].count;
        
        for (int j = 0; j < count; j++) {
            result[pos + j] = value;
        }
    }

    result[total_length] = '\0';
    free(positions);
    return result;
}

void free_rle_result(RLEResult result) {
    if (result.pairs != NULL) {
        free(result.pairs);
    }
}
