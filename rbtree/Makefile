CC = cc
CFLAGS = -Wall -Wextra -g -O0
CPPFLAGS = -Iinclude

BUILD_DIR = build
SRC = $(wildcard src/*.c)
TARGET = hash

$(BUILD_DIR)/$(TARGET) : $(SRC) | $(BUILD_DIR) 
	$(CC) -o $@ $(CFLAGS) $(CPPFLAGS) $^ 

$(BUILD_DIR) :
	mkdir -p $@

.PHONY : clean
clean:
	rm -r $(BUILD_DIR)
