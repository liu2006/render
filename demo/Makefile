CC := cc 
CFLAGS := -Wall -Wextra -g -O0 -std=c23
LDLIBS := -lvulkan -lglfw

BUILD_DIR := build
BIN_DIR := $(BUILD_DIR)/bin
OBJ_DIR := $(BUILD_DIR)/obj
ASM_DIR := $(BUILD_DIR)/asm
SRC_DIR := src

SRC := $(wildcard $(SRC_DIR)/*.c) 
OBJ := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))
ASM := $(patsubst $(SRC_DIR)/%.c,$(ASM_DIR)/%.s,$(SRC))

TARGET := $(BIN_DIR)/demo

.DEFAULT_GOAL := $(TARGET)

$(ASM_DIR)/%.s : $(SRC_DIR)/%.c | $(ASM_DIR)
	$(CC) $(CFLAGS) -S -o $@ $<

$(OBJ_DIR)/%.o : $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(TARGET) : $(OBJ) | $(BIN_DIR)
	$(CC) -o $@ $^ $(LDLIBS)

$(ASM_DIR): | $(BUILD_DIR)
	mkdir $@

$(OBJ_DIR): | $(BUILD_DIR)
	mkdir $@

$(BIN_DIR): | $(BUILD_DIR)
	mkdir $@

$(BUILD_DIR):
	mkdir $@

.PHONY: run clean asm

asm: $(ASM)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

