#ifndef STRTOOLS_H_

#include <sqlite3.h>
#include <time.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <stdint.h>

typedef enum LogLevel : int8_t {
    POP_INFO = 0,
    POP_ERROR = 1
} LogLevel;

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

typedef struct Node {
    uint32_t key;
    const char *value;
    struct Node *next;
} Node;

typedef struct HashTable {
    Node **buckets;
    size_t count;
    size_t capacity;
} HashTable;

typedef struct Sqlite {
    sqlite3 *db;
    int result;
} Sqlite;

void logMessageImpl(LogLevel level, const char *file, int line, const char *format, ...);
bool stringFormat(const char *inputPath, const char *outputPath);
bool stringAppend(StringArray *strings, char *string);
bool charAppend(CharBuffer *buffer, char ch);
bool stringArrayCreate(const char *inputPath, StringArray *strings);
uint32_t hash(const char *value);
bool hashTableInsert(HashTable *table, Node *newNode);
bool hashTableDump(const char *inputPath, HashTable *table);
void hashTableDestory(HashTable *table);
int sqliteCreate(Sqlite *sqlite, HashTable *table);

#define logMessage(level, ...)\
logMessageImpl(level, __FILE__, __LINE__, __VA_ARGS__);

#if defined(STRTOOLS_IMPLEMENTATION)
    void logMessageImpl(LogLevel level, const char *file, int line, const char *format, ...)
    {
	if (level != POP_ERROR && level != POP_INFO) {
	    logMessage(POP_ERROR, "Invaild log level\n");
	    return;
	}
	const char *const LevelName[] = {
	    [POP_INFO] = "INFO", 
	    [POP_ERROR] = "ERROR"
	};
	FILE *stream = nullptr;
    
	if (level == POP_ERROR) {
	    stream = stderr;
	    fprintf(stream, "\x1b[31m[%s] %s:%d: \x1b[0m", LevelName[level], file, line);
	    fflush(stream);
	}
	else {
	    stream = stdout;
	    fprintf(stdout, "\x1b[32m[%s] \x1b[0m", LevelName[level]);
	    fflush(stream);
	}
    
	va_list args;
	va_start(args, format); 
	vfprintf(stream, format, args);
	fflush(stream);
	va_end(args);
    }

    bool stringFormat(const char *inputPath, const char *outputPath)
    {
	FILE *inputFile = fopen(inputPath, "r");
	bool result;
	if (!inputFile) {
	    result = false;
	    logMessage(POP_ERROR, "Failed to open file: <%s>\n", inputPath);
	    goto clean;
	}
    
	FILE *outputFile = fopen(outputPath, "w");
	if (!outputFile) {
	    result = false;
	    logMessage(POP_ERROR, "Failed to open file: <%s>\n", outputPath);
	    goto clean;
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
	result = true;
 clean:
	if (outputFile)
	    fclose(outputFile);
	
	if (inputFile)
	    fclose(inputFile);
	
	return result;
    }

    bool stringAppend(StringArray *strings, char *string)
    {
	if (strings->count >= strings->capacity) {
	    size_t newCapacity = strings->capacity ? strings->capacity * 2 : 1024;
	    char **newMem = realloc(strings->items, sizeof(*strings->items) * newCapacity);
	    if (!newMem) {
		logMessage(POP_ERROR, "Failed to realloc memory\n");
		return false;
	    }
	    strings->items = newMem;
	    strings->capacity = newCapacity;
	}
	char *strCopy = malloc(strlen(string) + 1);
	if (!strCopy) {
	    logMessage(POP_ERROR, "Failed to allocate memory\n");
	    return false;
	}
	memcpy(strCopy, string, strlen(string) + 1);
	
	strings->items[strings->count++] = strCopy;
	return true;
    }

    bool charAppend(CharBuffer *buffer, char ch)
    {
	if (buffer->count >= buffer->capacity) {
	    size_t newCapacity = buffer->capacity ? buffer->capacity * 2 : 1024;
	    char *temp = realloc(buffer->items, sizeof(*buffer->items) * newCapacity);
	    if (!temp) {
		logMessage(POP_ERROR, "Failed to realloc memory\n");
		return false;
	    }
	    buffer->items = temp;
	    buffer->capacity = newCapacity;
	}
	buffer->items[buffer->count++] = ch;
	return true;
    }

    bool stringArrayCreate(const char *inputPath, StringArray *strings)
    {
	FILE *file = fopen(inputPath, "r");
	bool result; 
	if (!file) {
	    result = false;
	    logMessage(POP_ERROR, "Failed to open file: <%s>\n", inputPath);
	    goto clean;
	}
	
	CharBuffer buffer = {0};
	for (int ch; (ch = fgetc(file)) != EOF;) {
	    if (ch == '\0') {
		if (!charAppend(&buffer, (char)ch)) {
		    result = false;
		    goto clean;
		}
		if (!stringAppend(strings, buffer.items)) {
		    result = false;
		    goto clean;
		}
		buffer.count = 0;
		continue;
	    }
	    if (!charAppend(&buffer, (char)ch)) {
		result = false;
		goto clean;
	    }
	}
	if (buffer.count > 0) {
	    if (!charAppend(&buffer, '\0')) {
		result = false;
		goto clean;
	    }
	    if (!stringAppend(strings, buffer.items)) {
		result = false;
		goto clean;
	    }
	}
	result = true;
 clean:
	fclose(file);
	return result;
    }

    uint32_t hash(const char *value)
    {
	uint32_t key = 2166136261u;
	for (uint32_t i = 0, n = strlen(value); i < n; ++i) {
	    key ^= (unsigned char)value[i];
	    key *= 16777619u;
	}
	return key;
    }

    bool hashTableInsert(HashTable *table, Node *newNode)
    {
	size_t index = newNode->key % table->capacity;
	if (table->buckets[index] == nullptr) {
	    table->buckets[index] = newNode;
	    table->count++;
	} else if (newNode->key < table->buckets[index]->key) {
	    newNode->next = table->buckets[index];
	    table->buckets[index] = newNode;
	    table->count++;
	} else {
	    for (Node *ptr = table->buckets[index]; ptr != nullptr; ptr = ptr->next) {
		if (ptr->next == nullptr) {
		    ptr->next = newNode;
		    table->count++;
		    break;
		}
		if (newNode->key < ptr->next->key) {
		    newNode->next = ptr->next;
		    ptr->next = newNode;
		    table->count++;
		    break;
		}
	    }
	}
	return true;
    }

    bool hashTableDump(const char *inputPath, HashTable *table)
    {
	FILE *file = fopen(inputPath, "w");
	if (!file) {
	    logMessage(POP_ERROR, "Failed to open file: <%s>\n", inputPath);
	    return false;
	}
	for (size_t i = 0; i < table->capacity; ++i) {
	    fprintf(file, "Bucket [%c]\n", (int)i + 'A');
	    for (Node *current = table->buckets[i]; current != nullptr; current = current->next) {
		fprintf(file, "%u -> %s\n", current->key, current->value);
	    }
	}
	fclose(file);
	return true;
    }
    void hashTableDestory(HashTable *table)
    {
	for (size_t i = 0; i < table->capacity; ++i) {
	    Node *current = table->buckets[i];
	    while (current != nullptr) {
		Node *next = current->next;
		free(current);
		current = next;
	    }
	}
	free(table->buckets);
    }

    int sqliteCreate(Sqlite *sqlite, HashTable *table)
    {
	sqlite3_stmt *stmt = nullptr;
	
	sqlite->result = sqlite3_open("token.db", &sqlite->db);
	if (sqlite->result != SQLITE_OK) {
	    logMessage(POP_ERROR, "Failed to open database: %s\n", sqlite3_errmsg(sqlite->db));
	    goto clean;
	}
	const char *sql =
	    "CREATE TABLE IF NOT EXISTS token ("
		"id INTEGER PRIMARY KEY, "
		"key INTEGER, "
		"value TEXT)";
    
	sqlite->result = sqlite3_exec(sqlite->db, sql, nullptr, nullptr, nullptr);
	if (sqlite->result != SQLITE_OK) {
	    logMessage(POP_ERROR, "Failed to execute SQL: %s\n", sqlite3_errmsg(sqlite->db));
	    goto clean;
	}
	sql = "INSERT INTO token (key, value) VALUES (?, ?);";
    
	sqlite->result = sqlite3_prepare_v2(sqlite->db, sql, -1, &stmt, nullptr);
	if (sqlite->result != SQLITE_OK) {
	    logMessage(POP_ERROR, "Failed to prepare: %s\n", sqlite3_errmsg(sqlite->db));
	    goto clean;
	}
    
	for (size_t i = 0; i < table->capacity; ++i) {
	    logMessage(POP_INFO, "Bucket: %zu\n", i);
	    for (Node *current = table->buckets[i]; current != nullptr; current = current->next) {
		sqlite->result = sqlite3_bind_int64(stmt, 1, (sqlite3_int64)current->key);
		if (sqlite->result != SQLITE_OK) {
		    logMessage(POP_ERROR, "Failed to bind: %s\n", sqlite3_errmsg(sqlite->db));
		    goto clean;
		}
	    
		sqlite->result = sqlite3_bind_text(stmt, 2, current->value, -1, SQLITE_TRANSIENT);
		if (sqlite->result != SQLITE_OK) {
		    logMessage(POP_ERROR, "Failed to bind: %s\n", sqlite3_errmsg(sqlite->db));
		    goto clean;
		}

		sqlite->result = sqlite3_step(stmt);
		if (sqlite->result != SQLITE_DONE) {
		    logMessage(POP_ERROR, "Failed to step: %s\n", sqlite3_errmsg(sqlite->db));
		    goto clean;
		}

		sqlite->result = sqlite3_reset(stmt);
		if (sqlite->result != SQLITE_OK) {
		    logMessage(POP_ERROR, "Failed to reset: %s\n", sqlite3_errmsg(sqlite->db));
		    goto clean;
		}
	    }
	}

	sqlite->result = SQLITE_OK;

 clean:
	sqlite3_finalize(stmt);
	sqlite3_close(sqlite->db);
	return sqlite->result;
    }
#endif
    
#endif
