CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude -pthread
LDFLAGS = -pthread

SRC_DIR = src
INC_DIR = include
EXAMPLES_DIR = examples
BUILD_DIR = build
LIB_DIR = $(BUILD_DIR)/lib
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = $(BUILD_DIR)/bin

LIB_NAME = libraknet.a
LIB_PATH = $(LIB_DIR)/$(LIB_NAME)

SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

EXAMPLE_SOURCES = $(wildcard $(EXAMPLES_DIR)/*.c)
EXAMPLE_BINS = $(EXAMPLE_SOURCES:$(EXAMPLES_DIR)/%.c=$(BIN_DIR)/%)

.PHONY: all clean examples lib dirs

all: dirs lib examples

dirs:
	@mkdir -p $(OBJ_DIR) $(LIB_DIR) $(BIN_DIR)

lib: dirs $(LIB_PATH)

$(LIB_PATH): $(OBJECTS)
	ar rcs $@ $^
	@echo "Built library: $@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

examples: lib $(EXAMPLE_BINS)

$(BIN_DIR)/%: $(EXAMPLES_DIR)/%.c $(LIB_PATH)
	$(CC) $(CFLAGS) $< -L$(LIB_DIR) -lraknet $(LDFLAGS) -o $@
	@echo "Built example: $@"

clean:
	rm -rf $(BUILD_DIR)

install: lib
	@mkdir -p /usr/local/lib /usr/local/include
	cp $(LIB_PATH) /usr/local/lib/
	cp $(INC_DIR)/raknet.h /usr/local/include/
	@echo "Installed to /usr/local"

uninstall:
	rm -f /usr/local/lib/$(LIB_NAME)
	rm -f /usr/local/include/raknet.h
	@echo "Uninstalled from /usr/local"
