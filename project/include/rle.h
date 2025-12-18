#ifndef RLE_H
#define RLE_H

// Fonctions séquentielles
char* compress_rle(const char *input, int *output_length);
char* decompress_rle(const char *compressed, int *output_length);

// Fonctions OpenMP
char* compress_rle_openmp(const char *input, int *output_length, int num_threads);
char* decompress_rle_openmp(const char *compressed, int *output_length, int num_threads);

// Fonctions MPI
char* compress_rle_mpi(const char *input, int input_length, int *output_length, 
                       int rank, int size);
char* decompress_rle_mpi(const char *compressed, int compressed_length,
                         int *output_length, int rank, int size);
char* compress_rle_simple(const char *input, int *output_length);

#endif
