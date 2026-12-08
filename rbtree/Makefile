CC := cc
CFLAGS := -Wall -Wextra -Wpedantic -ggdb3 -O0 -std=c23
CPPFLAGS := -Iinclude
LDLIBS := -lsqlite3

BUILDDIR := build
BINDIR := $(BUILDDIR)/bin
SRC := $(wildcard src/*.c)
TARGET = $(BINDIR)/hash

$(TARGET) : $(SRC) | $(BINDIR) 
	$(CC) -o $@ $(CFLAGS) $(CPPFLAGS) $^ $(LDLIBS)

$(BINDIR) :
	mkdir -p $@

.PHONY : clean run

clean:
	rm -rf $(BINDIR)

run: $(TARGET)
	./$(TARGET)
