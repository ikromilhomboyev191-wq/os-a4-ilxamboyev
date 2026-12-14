# Makefile - CPU rejalashtirish simulyatori (OS, 4-topshiriq)
CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -O2
SRC     = src/main.c src/sched.c
HDR     = src/sched.h

.PHONY: all run test debug clean

all: oss

oss: $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC)

run: oss
	./oss examples/processes.txt

test_sched: tests/test_sched.c src/sched.c $(HDR)
	$(CC) $(CFLAGS) -o $@ tests/test_sched.c src/sched.c -lm

test: test_sched
	./test_sched

# Xotira xatolarini tekshirish uchun (AddressSanitizer + UBSan)
debug: $(SRC) $(HDR)
	$(CC) -std=c11 -Wall -Wextra -g -fsanitize=address,undefined -o oss_debug $(SRC)

clean:
	rm -f oss oss_debug test_sched
