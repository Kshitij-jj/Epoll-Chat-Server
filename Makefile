CC = gcc
CFLAGS = -Wall -Wextra
INCLUDE = -Iinclude -Isrc
SRC_DIR = src
TEST_DIR = tests
INCLUDE_DIR = include


# for tests
test_buf: $(TEST_DIR)/test_buf.c $(SRC_DIR)/buf.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_buf.c $(SRC_DIR)/buf.c -o $(TEST_DIR)/test_buf 

test_msg: $(TEST_DIR)/test_msg.c $(SRC_DIR)/msg.c
	$(CC) $(CFLAGS) $(INCLUDE) $(TEST_DIR)/test_msg.c $(SRC_DIR)/msg.c -o $(TEST_DIR)/test_msg
