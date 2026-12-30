/*
 * Times read() against fread() inside one process, for both access patterns.
 *
 *   ./benchmark <file> [count] [runs]
 *
 * Each of the four cases runs `runs` times (default 200). The table shows the
 * median time of one run and how many read system calls one run made, taken
 * from /proc/self/io. Timing inside the program avoids what `time` measures:
 * starting the process, loading libc and opening the file, which take longer
 * than the reads themselves.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum api { API_READ, API_FREAD };
enum pattern { SEQUENTIAL, IRREGULAR };

struct result {
    double median_us;
    long syscalls;
    unsigned long checksum;
};

static long parse_positive(const char *s) {
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    return (errno == 0 && end != s && *end == '\0' && n > 0) ? n : 0;
}

/* Read system calls made by this process so far, or -1 if not on Linux */
static long read_syscalls(void) {
    FILE *io = fopen("/proc/self/io", "r");
    if (io == NULL) {
        return -1;
    }
    char line[128];
    long value = -1;
    while (fgets(line, sizeof line, io) != NULL) {
        if (sscanf(line, "syscr: %ld", &value) == 1) {
            break;
        }
    }
    fclose(io);
    return value;
}

static double now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

static void fail(const char *what) {
    perror(what);
    exit(EXIT_FAILURE);
}

/* One run: open the file, read the bytes of the pattern one by one, close it */
static unsigned long run_once(const char *path, enum api api, enum pattern pattern, long count, off_t size) {
    unsigned long sum = 0;
    unsigned char byte;

    if (api == API_READ) {
        int fd = open(path, O_RDONLY);
        if (fd == -1) fail("open");
        if (pattern == SEQUENTIAL) {
            for (long i = 0; i < count; ++i) {
                ssize_t n = read(fd, &byte, 1);
                if (n == -1) fail("read");
                if (n == 0) break;
                sum += byte;
            }
        } else {
            for (long i = 0; i < count && i < size; ++i) {
                const off_t where[2] = { i, size - 1 - i };
                for (int k = 0; k < 2; ++k) {
                    if (lseek(fd, where[k], SEEK_SET) == -1 || read(fd, &byte, 1) != 1) fail("read");
                    sum += byte;
                }
            }
        }
        close(fd);
    } else {
        FILE *f = fopen(path, "rb");
        if (f == NULL) fail("fopen");
        if (pattern == SEQUENTIAL) {
            for (long i = 0; i < count; ++i) {
                if (fread(&byte, 1, 1, f) != 1) {
                    if (ferror(f)) fail("fread");
                    break;
                }
                sum += byte;
            }
        } else {
            for (long i = 0; i < count && i < size; ++i) {
                const long where[2] = { i, (long) size - 1 - i };
                for (int k = 0; k < 2; ++k) {
                    if (fseek(f, where[k], SEEK_SET) != 0 || fread(&byte, 1, 1, f) != 1) fail("fread");
                    sum += byte;
                }
            }
        }
        fclose(f);
    }
    return sum;
}

static int compare_doubles(const void *a, const void *b) {
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}

static struct result measure(const char *path, enum api api, enum pattern pattern, long count, long runs, off_t size) {
    struct result r;
    double *times = malloc(sizeof *times * runs);
    if (times == NULL) fail("malloc");

    // Count the system calls of one run on its own, then time the runs.
    // Reading /proc/self/io is itself a read system call, so take off what
    // two readings in a row count.
    long first = read_syscalls();
    long overhead = read_syscalls() - first;
    long before = read_syscalls();
    r.checksum = run_once(path, api, pattern, count, size);
    long after = read_syscalls();
    r.syscalls = (first < 0 || after < 0) ? -1 : after - before - overhead;

    for (long i = 0; i < runs; ++i) {
        double start = now_us();
        run_once(path, api, pattern, count, size);
        times[i] = now_us() - start;
    }
    qsort(times, runs, sizeof *times, compare_doubles);
    r.median_us = times[runs / 2];
    free(times);
    return r;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 4) {
        fprintf(stderr, "Usage: %s <file> [count] [runs]\n", argv[0]);
        return EXIT_FAILURE;
    }
    long count = argc > 2 ? parse_positive(argv[2]) : 1000;
    long runs = argc > 3 ? parse_positive(argv[3]) : 200;
    if (count == 0 || runs == 0) {
        fprintf(stderr, "count and runs must be positive numbers\n");
        return EXIT_FAILURE;
    }

    struct stat st;
    if (stat(argv[1], &st) == -1) fail(argv[1]);

    printf("File: %s (%lld bytes), %ld runs each, median of one run\n\n",
           argv[1], (long long) st.st_size, runs);
    printf("%-11s %-8s %8s %12s %10s\n", "pattern", "api", "bytes", "time (us)", "syscalls");

    const char *pattern_names[] = { "sequential", "irregular" };
    const char *api_names[] = { "read()", "fread()" };
    for (int p = SEQUENTIAL; p <= IRREGULAR; ++p) {
        // The irregular pattern reads two bytes per step, so it takes half the steps
        long steps = p == SEQUENTIAL ? count : count / 2;
        long bytes = p == SEQUENTIAL ? (count < st.st_size ? count : (long) st.st_size)
                                     : 2 * (steps < st.st_size ? steps : (long) st.st_size);
        struct result res[2];
        for (int a = API_READ; a <= API_FREAD; ++a) {
            res[a] = measure(argv[1], a, p, steps, runs, st.st_size);
            printf("%-11s %-8s %8ld %12.1f %10ld\n", pattern_names[p], api_names[a], bytes, res[a].median_us, res[a].syscalls);
        }
        if (res[API_READ].checksum != res[API_FREAD].checksum) {
            fprintf(stderr, "read() and fread() read different bytes in the %s pattern\n", pattern_names[p]);
            return EXIT_FAILURE;
        }
    }
    printf("\nsyscalls counts the read system calls of one run, from /proc/self/io.\n");
    return EXIT_SUCCESS;
}
