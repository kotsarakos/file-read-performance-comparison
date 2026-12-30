/*
 * Reads bytes from a file one at a time with the read() system call.
 *
 *   ./programWithRead <file> <sequential|irregular> [count]
 *
 * sequential  reads the first count bytes in order (default 1000)
 * irregular   reads the first byte, then the last, then the second, then the
 *             one before the last, and so on, count times each (default 500)
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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
    int file = open(argv[1], O_RDONLY);
    if (file == -1) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }

    struct stat st;
    if (fstat(file, &st) == -1) {
        perror("Error reading the file size");
        close(file);
        return EXIT_FAILURE;
    }

    char buffer;
    long bytes = 0;
    unsigned long sum = 0;   // adds up the bytes, so both programs can be compared

    if (sequential) {
        // Sequential method: read count bytes, one at a time, in order
        for (long i = 0; i < count; ++i) {
            ssize_t n = read(file, &buffer, 1);
            if (n == -1) {
                perror("read");
                close(file);
                return EXIT_FAILURE;
            }
            if (n == 0) {
                break;   // end of file
            }
            bytes++;
            sum += (unsigned char) buffer;
        }
    } else {
        // Irregular method: one byte from the start, one from the end, count times.
        // Stop early on a file too small to have count bytes at each end.
        for (long i = 0; i < count && i < st.st_size; ++i) {
            const off_t where[2] = { i, st.st_size - 1 - i };
            for (int k = 0; k < 2; ++k) {
                if (lseek(file, where[k], SEEK_SET) == -1 || read(file, &buffer, 1) != 1) {
                    perror("Error reading the file");
                    close(file);
                    return EXIT_FAILURE;
                }
                bytes++;
                sum += (unsigned char) buffer;
            }
        }
    }

    close(file);
    printf("read(): %ld bytes, %s, checksum %lu\n", bytes, argv[2], sum);
    return EXIT_SUCCESS;
}
