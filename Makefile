CC      = gcc
CFLAGS  = -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined
INCLUDE = -Iinclude -Isrc -Itests
HEADERS = $(wildcard include/*.h)
OBJS    = obj/main.o obj/server.o obj/client.o obj/pending.o obj/ring.o obj/buf.o obj/msg.o

.PHONY: all tests clean

all: bin/server



bin/server: $(OBJS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(OBJS) -o bin/server

obj/main.o: src/main.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/main.c -o obj/main.o

obj/server.o: src/server.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/server.c -o obj/server.o

obj/client.o: src/client.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/client.c -o obj/client.o

obj/pending.o: src/pending.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/pending.c -o obj/pending.o

obj/ring.o: src/ring.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/ring.c -o obj/ring.o

obj/buf.o: src/buf.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/buf.c -o obj/buf.o

obj/msg.o: src/msg.c $(HEADERS)
	mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -c src/msg.c -o obj/msg.o



tests: bin/test_buf bin/test_msg bin/test_ring bin/test_client bin/test_pending bin/test_server

bin/test_buf: tests/test_buf.c src/buf.c $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(INCLUDE) tests/test_buf.c src/buf.c -o bin/test_buf

bin/test_msg: tests/test_msg.c src/msg.c $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(INCLUDE) tests/test_msg.c src/msg.c -o bin/test_msg

bin/test_ring: tests/test_ring.c src/ring.c $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(INCLUDE) tests/test_ring.c src/ring.c -o bin/test_ring

bin/test_client: tests/test_client.c src/client.c src/buf.c src/ring.c src/msg.c $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(INCLUDE) tests/test_client.c src/client.c src/buf.c src/ring.c src/msg.c -o bin/test_client

bin/test_pending: tests/test_pending.c src/pending.c src/client.c src/buf.c src/ring.c src/msg.c $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(INCLUDE) tests/test_pending.c src/pending.c src/client.c src/buf.c src/ring.c src/msg.c -o bin/test_pending

bin/test_server: tests/test_server.c src/server.c src/pending.c src/client.c src/buf.c src/ring.c src/msg.c $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) $(INCLUDE) tests/test_server.c src/server.c src/pending.c src/client.c src/buf.c src/ring.c src/msg.c -o bin/test_server

bin/test_all: tests/test_all.c
	mkdir -p bin
	$(CC) $(CFLAGS) tests/test_all.c -o bin/test_all

clean:
	rm -rf obj bin