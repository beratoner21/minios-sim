CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pthread
CPPFLAGS = -D_POSIX_C_SOURCE=200809L
SOURCES = $(wildcard src/*.c src/sync/*.c src/deadlock/*.c src/sched/*.c src/mem/*.c src/run/*.c)
HEADERS = $(wildcard src/*.h src/sync/*.h src/deadlock/*.h src/sched/*.h src/mem/*.h src/run/*.h src/common/*.h)

minios: $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@

.PHONY: test clean tsan
test: minios
	python3 tests/run.py
	python3 tests/b1.py
	python3 tests/b2.py
	python3 tests/b3.py
	python3 tests/b4.py
	python3 tests/diagnostics.py
	python3 tests/c1.py
	python3 tests/c2.py
	python3 tests/mlfq.py
	python3 tests/alloc.py
	python3 tests/page.py
	python3 tests/kernel.py

minios-tsan: $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -g -O1 -fsanitize=thread -fno-pie -no-pie $(SOURCES) -o $@

tsan: minios-tsan
	MINIOS=./minios-tsan TSAN_OPTIONS=halt_on_error=1 python3 tests/b1.py --safe
	MINIOS=./minios-tsan TSAN_OPTIONS=halt_on_error=1 python3 tests/b2.py --safe
	MINIOS=./minios-tsan TSAN_OPTIONS=halt_on_error=1 python3 tests/b3.py --safe
	MINIOS=./minios-tsan TSAN_OPTIONS=halt_on_error=1 python3 tests/b4.py --safe

clean:
	rm -f minios minios-tsan
