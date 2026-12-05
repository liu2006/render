CC = cc
CFLAGS = -Wall -Wextra -g -O0 
CPPFLAGS = -Iinclude -Isrc -Ivendor/glfw/include -Ivendor/vulkan/x86_64/include
LDFLAGS = -Lvendor/vulkan/x86_64/lib/VulkanLoader/lib -Lvendor/glfw/lib64
LDLIBS = -lglfw3 -lvulkan -lm

SRC = $(wildcard src/*.c)
BUILD_DIR = build
TARGET = $(BUILD_DIR)/render

$(TARGET) : $(SRC) | $(BUILD_DIR)
	$(CC) -o $@ $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $^ $(LDLIBS)

$(BUILD_DIR):
	mkdir -p $@

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)

