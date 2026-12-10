CC := cc
CFLAGS := -Wall -Wextra -g -O0 -std=c23
LDLIBS := -lvulkan -lglfw

TARGET := main

.DEFAULT_GOAL := $(TARGET)

OBJS := $(patsubst %.c,%.o,$(wildcard *.c))

%.o : %.c
	$(COMPILE.c) $(OUTPUT_OPTION) $<

$(TARGET) : $(OBJS)
	$(CC) -o $@ $^ $(LDLIBS)

.PHONY: run clean

clean:
	rm -rf $(TARGET) $(OBJS)

run: $(TARGET)
	./$(TARGET)

