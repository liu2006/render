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
    bool result;
    const char *home = getenv("HOME");
    HashTable table = {0};
    
    char inputPath[BUFFER_SIZE];
    snprintf(inputPath, sizeof(inputPath), "%s/Downloads/shakespeare.txt", home);
    
    char outputPath[BUFFER_SIZE];
    snprintf(outputPath, sizeof(outputPath), "%s/Programming/probe/rbtree/build/shakespeare.txt", home);

    if (!stringFormat(inputPath, outputPath)) {
	result = false;
	goto clean; 
    }

    StringArray strings = {0};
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
	newNode->next = NULL;
	if (!hashTableInsert(&table, newNode)) {
	    result = false;
	    goto clean;
	}
    }

    char tokenPath[BUFFER_SIZE];
    snprintf(tokenPath, sizeof(tokenPath), "%s/Programming/probe/rbtree/build/tokens.txt", home);
    if (!hashTableDump(tokenPath, &table)) {
	result = false;
	goto clean;
    }
    logMessage(POP_INFO, "Token count: [%zu]\n", table.count);
    result = true;
 clean:
    hashTableDestory(&table);
    return result ? 0 : 1;
}
