/*
 * Reads bytes from a file one at a time with fread() from the C library.
 *
 *   ./programWithFread <file> <sequential|irregular> [count]
 *
 * sequential  reads the first count bytes in order (default 1000)
 * irregular   reads the first byte, then the last, then the second, then the
 *             one before the last, and so on, count times each (default 500)
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Parses a positive count, or returns 0 if s is not one */
static long parse_count(const char *s) {
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || n <= 0) {
        return 0;
    }
    return n;
}

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s <filename> <sequential|irregular> [count]\n", argv[0]);
        return EXIT_FAILURE;
    }

    int sequential = strcmp(argv[2], "sequential") == 0;
    if (!sequential && strcmp(argv[2], "irregular") != 0) {
        fprintf(stderr, "Invalid mode. Use 'sequential' or 'irregular'\n");
        return EXIT_FAILURE;
    }

    long count = sequential ? 1000 : 500;
    if (argc == 4 && (count = parse_count(argv[3])) == 0) {
        fprintf(stderr, "count must be a positive number\n");
        return EXIT_FAILURE;
    }

    // Load from the command line the file that we want
    FILE *file = fopen(argv[1], "rb");   // open in binary mode
    if (file == NULL) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }

    // The file size, for the irregular method
    long size = -1;
    if (fseek(file, 0, SEEK_END) == 0) {
        size = ftell(file);
    }
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        perror("Error reading the file size");
        fclose(file);
        return EXIT_FAILURE;
    }

    unsigned char buffer;
    long bytes = 0;
    unsigned long sum = 0;   // adds up the bytes, so both programs can be compared

    if (sequential) {
        // Sequential method: read count bytes, one at a time, in order
        for (long i = 0; i < count; ++i) {
            if (fread(&buffer, 1, 1, file) != 1) {
                if (ferror(file)) {
                    perror("fread");
                    fclose(file);
                    return EXIT_FAILURE;
                }
                break;   // end of file
            }
            bytes++;
            sum += buffer;
        }
    } else {
        // Irregular method: one byte from the start, one from the end, count times.
        // Stop early on a file too small to have count bytes at each end.
        for (long i = 0; i < count && i < size; ++i) {
            const long where[2] = { i, size - 1 - i };
            for (int k = 0; k < 2; ++k) {
                if (fseek(file, where[k], SEEK_SET) != 0 || fread(&buffer, 1, 1, file) != 1) {
                    perror("Error reading the file");
                    fclose(file);
                    return EXIT_FAILURE;
                }
                bytes++;
                sum += buffer;
            }
        }
    }

    fclose(file);
    printf("fread(): %ld bytes, %s, checksum %lu\n", bytes, argv[2], sum);
    return EXIT_SUCCESS;
}
