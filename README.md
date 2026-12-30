<p align="center">
  <img src="assets/banner.svg" alt="read against fread, 1000 bytes from a 100 MB file. Sequential: read 136 microseconds with 1000 system calls, fread 6 microseconds with 1. Irregular: read 210 microseconds, fread 275 microseconds, both with 1000 system calls" width="100%">
</p>

<p align="center">
  <img alt="C" src="https://img.shields.io/badge/C-C11-818cf8?style=flat-square&labelColor=0a0d1f&logo=c&logoColor=white">
  <img alt="Linux" src="https://img.shields.io/badge/Linux-POSIX-22d3ee?style=flat-square&labelColor=0a0d1f&logo=linux&logoColor=white">
  <img alt="Build" src="https://img.shields.io/badge/build-make-34d399?style=flat-square&labelColor=0a0d1f">
  <img alt="Tests" src="https://img.shields.io/badge/tests-15%20passing-6366f1?style=flat-square&labelColor=0a0d1f">
</p>

How much does it cost to read a file one byte at a time? This project reads
the same bytes two ways, with the `read()` system call and with `fread()` from
the C standard library, under two access patterns, and measures the time and
the number of system calls each one makes.

Made for the Operating Systems course at Harokopio University of Athens. The
original report, in Greek, is in [`docs/`](docs/).

## Contents

- [The two patterns](#the-two-patterns)
- [Results](#results)
- [Why](#why)
- [Build and run](#build-and-run)
- [Tests](#tests)
- [Project layout](#project-layout)

## The two patterns

| Pattern | What it reads | Default |
| --- | --- | --- |
| `sequential` | the first bytes of the file, in order, one per call | 1000 bytes |
| `irregular` | the first byte, then the last, then the second, then the one before the last, and so on, with a seek before every read | 500 steps, 1000 bytes |

`programWithRead` does this with `open`, `lseek` and `read`, and
`programWithFread` does it with `fopen`, `fseek` and `fread`. Both print how
many bytes they read and a checksum of them, so you can see that the two
programs read exactly the same data.

## Results

`./benchmark` runs each case 200 times inside one process and reports the
median time of one run, together with the read system calls that run made.

**1000 bytes from a 100 MB file**

| Pattern | API | Time | `read` syscalls |
| --- | --- | ---: | ---: |
| sequential | `read()` | 136 µs | 1000 |
| sequential | `fread()` | 6 µs | 1 |
| irregular | `read()` | 210 µs | 1000 |
| irregular | `fread()` | 275 µs | 1000 |

**1000 bytes from a 1 KB file**

| Pattern | API | Time | `read` syscalls |
| --- | --- | ---: | ---: |
| sequential | `read()` | 126 µs | 1000 |
| sequential | `fread()` | 6 µs | 1 |
| irregular | `read()` | 201 µs | 1000 |
| irregular | `fread()` | 83 µs | 1 |

Measured on Linux 6.6 (WSL2) with GCC 13 and `-O2`, with the files in the page
cache. Your numbers will differ, but the shape should not.

The original report timed each program with the shell's `time` command. That
measures the whole process, including starting it and loading the C library,
and only to the millisecond, so every case came out at 1 to 8 ms and the
differences could not be seen. Timing inside the program is what makes them
visible.

## Why

**Every `read()` is a trip into the kernel.** Reading one byte per call means
1000 system calls for 1000 bytes, and each one costs far more than copying the
byte.

**`fread()` reads ahead.** The first call fills a buffer, 4 KB by default, with
one `read`, and the next 999 calls take their byte from memory. That is why
the sequential case is about 20 times faster.

**A seek throws the buffer away.** In the irregular pattern every byte comes
after an `fseek`. Counting the system calls with `gdb` shows that `fseek` makes
an `lseek` system call every time. On the 1 KB file the whole file fits in the
buffer, so there is only one `read`, and `fread()` still wins. On the 100 MB
file each seek jumps out of the buffer, so `fread()` reads a new 4 KB block for
every single byte. It makes as many system calls as `read()` and copies 4096
times more data, so it ends up slower.

So buffering helps when you read in order, and costs you when you jump around.

## Build and run

```bash
make                # builds programWithRead, programWithFread and benchmark
make files          # makes small.txt (1 KB) and big.txt (100 MB) of random text
make bench          # runs the benchmark on both files
```

The programs on their own:

```bash
./programWithRead  big.txt sequential         # 1000 bytes
./programWithFread big.txt irregular          # 500 steps
./programWithFread big.txt sequential 5000    # any count

./benchmark big.txt [count] [runs]            # defaults: 1000 bytes, 200 runs
```

```
$ ./programWithRead big.txt irregular        # the checksum depends on your random file
read(): 1000 bytes, irregular, checksum 84738
```

The system call counts come from `/proc/self/io`, so they need Linux. The
programs themselves build on any POSIX system.

## Tests

```bash
make test
```

`test.sh` checks both programs on small files whose checksums are known in
advance, that the irregular method's first step reads the last byte of the
file, that `read()` and `fread()` read the same bytes from random data, and
that bad arguments are rejected.

## Project layout

```
programWithRead.c     the two patterns with read() and lseek()
programWithFread.c    the two patterns with fread() and fseek()
benchmark.c           times both, counts the system calls
test.sh               the tests
Makefile              build, test files, benchmark
docs/                 the original report and its screenshots, in Greek
assets/banner.svg     the banner above
```

<br>

<p align="center">
  <sub>Made by <a href="https://github.com/kotsarakos"><b>Konstantinos Kotsaras</b></a> · <a href="https://kotsaras.dev">kotsaras.dev</a></sub>
</p>
