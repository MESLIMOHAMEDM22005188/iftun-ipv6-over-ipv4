CC ?= gcc
CFLAGS ?= -Wall -Wextra -Wpedantic -O2
LDFLAGS ?=

.PHONY: all clean
all: test_iftun

test_iftun: test_iftun.o tunalloc.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

test_iftun.o: test_iftun.c tunalloc.h
	$(CC) $(CFLAGS) -c -o $@ $<

tunalloc.o: tunalloc.c tunalloc.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f test_iftun *.o
