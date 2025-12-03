CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11
BUILD_DIR = ../build

all: $(BUILD_DIR) state_sort state_search clear_state

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

state_sort: $(BUILD_DIR)
	$(CC) $(CFLAGS) state_sort.c -o $(BUILD_DIR)/Quest_1

state_search: $(BUILD_DIR)
	$(CC) $(CFLAGS) state_search.c -o $(BUILD_DIR)/Quest_2

clear_state: $(BUILD_DIR)
	$(CC) $(CFLAGS) clear_state.c -o $(BUILD_DIR)/Quest_3

clean:
	rm -f $(BUILD_DIR)/Quest_1 $(BUILD_DIR)/Quest_2 $(BUILD_DIR)/Quest_3

.PHONY: all state_sort state_search clear_state clean
