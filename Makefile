CC      ?= cc
CFLAGS  ?= -O2 -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic

PROGRAMS = programWithRead programWithFread benchmark

all: $(PROGRAMS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Test files like the ones in the report: 1 KB and 100 MB of text
files: small.txt big.txt

small.txt:
	base64 -w 100 /dev/urandom | head -c 1000 > $@

big.txt:
	base64 -w 100 /dev/urandom | head -c 100000000 > $@

bench: benchmark files
	./benchmark small.txt
	@echo
	./benchmark big.txt

test: programWithRead programWithFread
	./test.sh

clean:
	rm -f $(PROGRAMS) small.txt big.txt

.PHONY: all files bench test clean
