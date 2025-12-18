#ifndef RLE_H
#define RLE_H

// Compression RLE pour tableaux d'entiers
int rle_compress(int *input, int size, int *output);

// Compression/décompression RLE pour chaînes de caractères
char* compress_rle(const char *input, int *output_length);
char* decompress_rle(const char *compressed, int *output_length);

// Fonctions MPI (si définies ailleurs)
char* compress_rle_mpi(const char *input, int input_length, int *output_length,
                       int rank, int size);
char* decompress_rle_mpi(const char *compressed, int compressed_length,
                         int *output_length, int rank, int size);
char* compress_rle_simple(const char *input, int *output_length);

#endif // RLE_H
