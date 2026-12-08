CC := cc
CFLAGS := -Wall -Wextra -g -O0 -std=c23
CPPFLAGS := -Isrc -Iinclude -Ivendor/glfw/include -Ivendor/vulkan/x86_64/include
LDFLAGS := -Lvendor/vulkan/x86_64/lib/VulkanLoader/lib -Lvendor/glfw/lib64
LDLIBS := -lglfw3 -lvulkan -lm

BUILD_DIR := build
BIN_DIR := $(BUILD_DIR)/bin
OBJ_DIR := $(BUILD_DIR)/obj
SRC := $(wildcard src/*.c)
OBJ := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(SRC))
TARGET := $(BIN_DIR)/render

$(OBJ_DIR)/%.o : src/%.c | $(OBJ_DIR)
	$(CC) -c $< -o $@ $(CFLAGS) $(CPPFLAGS)

$(TARGET) : $(OBJ) | $(BIN_DIR)
	$(CC) -o $@ $^ $(LDFLAGS) $(LDLIBS)

$(BIN_DIR): 
	mkdir -p $@

$(OBJ_DIR):
	mkdir -p $@

.PHONY: clean 

clean:
	rm -r $(BUILD_DIR)

