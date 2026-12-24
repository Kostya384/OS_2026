CC = gcc
CFLAGS = -std=c11 -Wall -Wextra

all: libfirst.so libsecond.so program1 program2

libfirst.so: lib1.c contract.h
	$(CC) $(CFLAGS) -fPIC -shared lib1.c -o $@

libsecond.so: lib2.c contract.h
	$(CC) $(CFLAGS) -fPIC -shared lib2.c -o $@

program1: program1.c input.c input.h contract.h libfirst.so
	$(CC) $(CFLAGS) program1.c input.c -L. -lfirst -Wl,-rpath,'$$ORIGIN' -o $@

program2: program2.c input.c input.h
	$(CC) $(CFLAGS) program2.c input.c -ldl -o $@

clean:
	rm -f program1 program2 libfirst.so libsecond.so

.PHONY: all clean
