CC := cc
CFLAGS := -Wall -Wextra -g -O0 -std=c23
CPPFLAGS := -Iinclude
LDFLAGS := -lglfw -lvulkan

BUILD_DIR := build
BIN_DIR := $(BUILD_DIR)/bin
OBJ_DIR := $(BUILD_DIR)/obj
ASM_DIR := $(BUILD_DIR)/asm
SRC_DIR := src
INC_DIR := include

TARGET := $(BIN_DIR)/game
.DEFAULT_GOAL := $(TARGET)

SRC := $(wildcard $(SRC_DIR)/*.c)
HDR := $(wildcard $(SRC_DIR)/*.h $(INC_DIR)/*.h)
OBJ := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))
ASM := $(patsubst $(SRC_DIR)/%.c,$(ASM_DIR)/%.s,$(SRC))

$(OBJ_DIR)/%.o : $(SRC_DIR)/%.c $(HDR) | $(OBJ_DIR)
	$(CC) -c -o $@ $(CFLAGS) $(CPPFLAGS) $<

$(ASM_DIR)/%.s : $(SRC_DIR)/%.c | $(ASM_DIR)
	$(CC) -S -o $@ $(CFLAGS) $(CPPFLAGS) $<

$(TARGET) : $(OBJ) | $(BIN_DIR)
	$(CC) -o $@ $^ $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $@
$(OBJ_DIR):
	mkdir -p $@
$(ASM_DIR):
	mkdir -p $@

.PHONY: clean asm

asm: $(ASM)

clean:
	rm -rf $(BUILD_DIR)
