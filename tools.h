#ifndef TOOLS_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <stdint.h>
    
typedef struct CharBuffer {
    char *items;
    size_t count;
    size_t capacity;
} CharBuffer;

typedef struct strings {
    char **items;
    size_t count;
    size_t capacity;
} StringArray;

bool stringFormat(const char *inputPath, const char *outputPath);
bool stringAppend(StringArray *strings, char *str);
bool charAppend(CharBuffer *buffer, char ch);
bool stringArrayCreate(FILE *file, CharBuffer *buffer, StringArray *strings);

#if defined(TOOLS_IMPLEMENTATION)
    bool stringFormat(const char *inputPath, const char *outputPath)
    {
	FILE *inputFile = fopen(inputPath, "r");
	if (!inputFile) {
	    fprintf(stderr, "Failed to open file: <%s>\n", inputPath);
	    return false;
	}
    
	FILE *outputFile = fopen(outputPath, "w");
	if (!outputFile) {
	    fprintf(stderr, "Failed to open file: <%s>\n", outputPath);
	    return false;
	}
    
	bool nextString = false;
	for (int ch; (ch = fgetc(inputFile)) != EOF;) {
	    int uppercase = toupper((unsigned char)ch);
	    if ((uppercase < 'A' || uppercase > 'Z')) {
		if (isspace(ch) && !nextString) {
		    fputc('\0', outputFile);
		    nextString = true;
		}
		continue;
	    }
	    fputc(ch, outputFile);
	    nextString = false;
	}
	fclose(inputFile);
	fclose(outputFile);
	return true;
    }
    bool stringAppend(StringArray *strings, char *str)
    {
	if (strings->count >= strings->capacity) {
	    size_t newCapacity = strings->capacity ? strings->capacity * 2 : 256;
	    char **temp = realloc(strings->items, sizeof(*strings->items) * newCapacity);
	    if (!temp) {
		fprintf(stderr, "Failed to realloc memory\n");
		return false;
	    }
	    strings->items = temp;
	    strings->capacity = newCapacity;
	}
	char *copy = strdup(str);
	if (!copy) {
	    fprintf(stderr, "Failed to duplicate string\n");
	    return false;
	}
	strings->items[strings->count++] = copy;
	return true;
    }

    bool charAppend(CharBuffer *buffer, char ch)
    {
	if (buffer->count >= buffer->capacity) {
	    size_t newCapacity = buffer->capacity ? buffer->capacity * 2 : 256;
	    char *temp = realloc(buffer->items, sizeof(*buffer->items) * newCapacity);
	    if (!temp) {
		fprintf(stderr, "Failed to realloc memory\n");
		return false;
	    }
	    buffer->items = temp;
	    buffer->capacity = newCapacity;
	}
	buffer->items[buffer->count++] = ch;
	return true;
    }

    bool stringArrayCreate(FILE *file, CharBuffer *buffer, StringArray *strings)
    {
	for (int ch; (ch = fgetc(file)) != EOF;) {
	    if (ch == '\0') {
		if (!charAppend(buffer, (char)ch)) return false;
		if (!stringAppend(strings, buffer->items)) return false;
		buffer->count = 0;
		continue;
	    }
	    if (!charAppend(buffer, (char)ch)) return false;
	}
	if (buffer->count > 0) {
	    if (!charAppend(buffer, '\0')) return false;
	    if (!stringAppend(strings, buffer->items)) return false;
	}
	return true;
    }
#endif
    
#endif
