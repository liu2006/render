CC := cc
CFLAGS := -Wall -Wextra -g -O0 -std=c23
LDLIBS := -lvulkan -lglfw

BUILD_DIR := build
BIN_DIR := $(BUILD_DIR)/bin
OBJ_DIR := $(BUILD_DIR)/objects
SRC_DIR := src
SRC := $(wildcard $(SRC_DIR)/*.c) 
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))
TARGET := $(BIN_DIR)/demo

.DEFAULT_GOAL := $(TARGET)

$(OBJ_DIR)/%.o : $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(COMPILE.c) $(OUTPUT_OPTION) $<

$(TARGET) : $(OBJS) | $(BIN_DIR)
	$(CC) -o $@ $^ $(LDLIBS)

$(OBJ_DIR): | $(BUILD_DIR)
	mkdir $@

$(BIN_DIR): | $(BUILD_DIR)
	mkdir $@

$(BUILD_DIR):
	mkdir $@

.PHONY: run clean

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

