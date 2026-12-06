CC := cc
CFLAGS := -Wall -Wextra -g -O0 
CPPFLAGS := -Iinclude -Isrc -Ivendor/glfw/include -Ivendor/vulkan/x86_64/include
LDFLAGS := -Lvendor/vulkan/x86_64/lib/VulkanLoader/lib -Lvendor/glfw/lib64
LDLIBS := -lglfw -lvulkan -lm

BUILDDIR := build
BINDIR := $(BUILDDIR)/bin
SRC := $(wildcard src/*.c)
TARGET := $(BINDIR)/render

$(TARGET) : $(SRC) | $(BINDIR)
	$(CC) -o $@ $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $^ $(LDLIBS)

$(BINDIR):
	mkdir -p $@

.PHONY: clean run

clean:
	rm -r $(BUILDDIR)

