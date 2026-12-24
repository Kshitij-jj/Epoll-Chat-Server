CC = gcc
CFLAGS = -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined
INCLUDE = -Iinclude -Isrc -Itests
SRC_DIR = src
TEST_DIR = tests
INCLUDE_DIR = include

# for tests
test_buf: $(TEST_DIR)/test_buf.c $(SRC_DIR)/buf.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_buf.c $(SRC_DIR)/buf.c -o $(TEST_DIR)/test_buf 

test_msg: $(TEST_DIR)/test_msg.c $(SRC_DIR)/msg.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_msg.c $(SRC_DIR)/msg.c -o $(TEST_DIR)/test_msg

test_ring: $(TEST_DIR)/test_ring.c 
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_ring.c  $(SRC_DIR)/ring.c -o $(TEST_DIR)/test_ring

test_client: $(TEST_DIR)/test_client.c $(SRC_DIR)/client.c $(SRC_DIR)/buf.c $(SRC_DIR)/ring.c $(SRC_DIR)/msg.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_client.c $(SRC_DIR)/client.c  $(SRC_DIR)/buf.c $(SRC_DIR)/ring.c  $(SRC_DIR)/msg.c -o $(TEST_DIR)/test_client
	
test_pending: $(TEST_DIR)/test_pending.c $(SRC_DIR)/pending.c $(SRC_DIR)/client.c $(SRC_DIR)/buf.c $(SRC_DIR)/ring.c $(SRC_DIR)/msg.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_pending.c $(SRC_DIR)/pending.c $(SRC_DIR)/client.c $(SRC_DIR)/buf.c $(SRC_DIR)/ring.c $(SRC_DIR)/msg.c -o $(TEST_DIR)/test_pending

test_server: $(SRC_DIR)/server.c $(TEST_DIR)/test_server.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_server.c $(SRC_DIR)/server.c -o $(TEST_DIR)/test_server