CC ?= gcc
CFLAGS ?= -Wall -Wextra -Wpedantic -O2
LDFLAGS ?=

.PHONY: all clean
all: test_iftun tunnel64d

test_iftun: test_iftun.o tunalloc.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

tunnel64d: tunnel64d.o tunalloc.o extremite.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

test_iftun.o: test_iftun.c tunalloc.h
	$(CC) $(CFLAGS) -c -o $@ $<

tunalloc.o: tunalloc.c tunalloc.h
	$(CC) $(CFLAGS) -c -o $@ $<

tunnel64d.o: tunnel64d.c tunalloc.h extremite.h
	$(CC) $(CFLAGS) -c -o $@ $<

extremite.o: extremite.c extremite.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f test_iftun tunnel64d *.o
