CC := cc
CFLAGS := -Wall -Wextra -g -O0 -std=c23
CPPFLAGS := -Isrc -Iinclude -Ivendor/glfw/include -Ivendor/vulkan/x86_64/include
LDFLAGS := -Lvendor/vulkan/x86_64/lib/VulkanLoader/lib -Lvendor/glfw/lib64
LDLIBS := -lglfw3 -lvulkan -lm

BUILD_DIR := build
BIN_DIR := $(BUILD_DIR)/bin
OBJ_DIR := $(BUILD_DIR)/obj
SRC_DIR := src

SRC := $(wildcard $(SRC_DIR)/*.c)
OBJ := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))
HEAD := $(wildcard $(SRC_DIR)/*.h)
TARGET := $(BIN_DIR)/render

.DEFAULT_GOAL := $(TARGET)

$(OBJ_DIR)/%.o : $(SRC_DIR)/%.c $(HEAD) | $(OBJ_DIR)
	$(CC) -o $@ -c $< $(CFLAGS) $(CPPFLAGS)

$(TARGET) : $(OBJ) | $(BIN_DIR)
	$(CC) -o $@ $^ $(LDFLAGS) $(LDLIBS)

$(BIN_DIR): 
	mkdir -p $@

$(OBJ_DIR):
	mkdir -p $@

.PHONY: run clean 

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)


