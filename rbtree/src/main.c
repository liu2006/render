#define STRTOOLS_IMPLEMENTATION
#include "tools.h"

enum {
    BUFFER_SIZE = 256,
    BUCKET_COUNT = 26
};

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    bool result = false;
    const char *home = getenv("HOME");
    HashTable table = {};
    
    char inputPath[BUFFER_SIZE];
    snprintf(inputPath, sizeof(inputPath), "%s/Downloads/shakespeare.txt", home);
    
    char outputPath[BUFFER_SIZE];
    snprintf(outputPath, sizeof(outputPath), "%s/Programming/probe/render/rbtree/data/shakespeare.txt", home);

    struct timespec startTime, currentTime;

    clock_gettime(CLOCK_MONOTONIC, &startTime);

    if (!stringFormat(inputPath, outputPath)) {
	result = false;
	goto clean;
    }

    StringArray strings = {};
    if (!stringArrayCreate(outputPath, &strings)) {
	result = false;
	goto clean;
    }

    table.capacity = BUCKET_COUNT;
    table.buckets = calloc(table.capacity, sizeof(*table.buckets));
    if (!table.buckets) {
	result = false;
	logMessage(POP_ERROR, "Failed to allocate memory\n");
	goto clean;
    }
    
    for (size_t i = 0; i < strings.count; ++i) {
	Node *newNode = malloc(sizeof(*newNode));
	if (!newNode) {
	    result = false;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	newNode->value = strings.items[i];
	newNode->key = hash(strings.items[i]);
	newNode->next = nullptr;
	if (!hashTableInsert(&table, newNode)) {
	    result = false;
	    goto clean;
	}
    }

    /* ============================================ */
    Sqlite sqlite = {};

    if (sqliteCreate(&sqlite, &table) != SQLITE_OK) {
	result = false;
	goto clean;
    }; 
    /* ============================================ */
    
    /* char tokenPath[BUFFER_SIZE]; */
    /* snprintf(tokenPath, sizeof(tokenPath), "%s/Programming/probe/render/rbtree/data/tokens.txt", home); */
    
    /* if (!hashTableDump(tokenPath, &table)) { */
    /* 	result = false; */
    /* 	goto clean; */
    /* } */
    clock_gettime(CLOCK_MONOTONIC, &currentTime);
    float elapsed = currentTime.tv_sec - startTime.tv_sec + (currentTime.tv_nsec - startTime.tv_nsec) * 1e-9;
    printf("Run time: %f\n", elapsed);
    logMessage(POP_INFO, "Token count: [%zu]\n", table.count);
    result = true;
 clean:
    hashTableDestory(&table);
    return result ? 0 : 1;
}
