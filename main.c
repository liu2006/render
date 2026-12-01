#define TOOLS_IMPLEMENTATION
#include "tools.h"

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

uint32_t hash(const char *value)
{
    uint32_t key = 2166136261u;
    for (uint32_t i = 0, n = strlen(value); i < n; ++i) {
	key ^= (unsigned char)value[i];
	key *= 16777619u;
    }
    return key;
}

bool hashTableResize(HashTable *table)
{
    if (table->count < table->capacity && table->capacity != 0)
	return true;
    
    size_t newCapacity = table->capacity ? table->capacity + 1 : 26;
    Node **tempBuckets = calloc(newCapacity, sizeof(*tempBuckets));
    if (!tempBuckets) {
	fprintf(stderr, "Failed to realloc memory\n");
	return false;
    }

    size_t newCount = 0;
    for (size_t i = 0; i < table->capacity; ++i) {
	Node *current = table->buckets[i];
	while (current != NULL) {
	    Node *next = current->next;
	    size_t index = current->key % newCapacity;
	    Node **ptr = &tempBuckets[index];
	    while (*ptr != NULL && (*ptr)->key <= current->key)
		ptr = &(*ptr)->next;

	    current->next = *ptr;
	    *ptr = current;
	    
	    newCount++;
	    current = next;
	}
	free(table->buckets);
	table->buckets = tempBuckets;
	table->capacity = newCapacity;
	table->count = newCount;
	return true;
    }
    
    if (table->buckets != NULL) {
	memcpy(tempBuckets, table->buckets, sizeof(*tempBuckets) * table->capacity);
	free(table->buckets);
	table->buckets = tempBuckets;
	table->capacity = newCapacity;	    
    }
    table->buckets = tempBuckets;
    table->capacity = newCapacity;

    return true;
}

int main(int argc, const char *argv[])
{
    (void)argc;
    (void)argv;

    const char *inputPath = "/home/liu/Downloads/shakespeare.txt"; 
    const char *outputPath = "/home/liu/Programming/probe/rbTree/shakespeare.txt"; 
    if (!stringFormat(inputPath, outputPath)) return 1;

    FILE *file = fopen(outputPath, "r");
    if (!file) {
	fprintf(stderr, "Failed to open file: <%s>\n", outputPath);
	return 1;
    }
    CharBuffer buffer = {0};
    StringArray strings = {0};
    stringArrayCreate(file, &buffer, &strings);
    printf("\x1b[32m[INFO]\x1b[0m Token count: %zu\n", strings.count);

    HashTable table = {0};
    
    for (size_t i = 0; i < strings.count; ++i) {
	Node *tempNode = malloc(sizeof(*tempNode));
	if (!tempNode) {
	    fprintf(stderr, "Failed to malloc memory\n");
	    return 1;
	}
	tempNode->value = strings.items[i];
	tempNode->key = hash(strings.items[i]);
	tempNode->next = NULL;
	
	uint32_t index = tempNode->key % 26;
	if (table.buckets[index] == NULL) {
	    if (!hashTableResize(&table)) return 1;
	    table.buckets[index] = tempNode;
	    table.count++;
	} else if (tempNode->key < table.buckets[index]->key) {
	    tempNode->next = table.buckets[index];
	    table.buckets[index] = tempNode;
	    /* if (!hashTableResize(&table, tempNode, index)) return 1; */
 	} else {
	    for (Node *current = table.buckets[index]; current != NULL; current = current->next) {
		if (current->next == NULL) {
		    /* if (!hashTableResize(&table, tempNode, index)) return 1;		    		     */
		    current->next = tempNode;
		    break;
		}
		if (tempNode->key < current->next->key) {
		    tempNode->next = current->next;
		    current->next = tempNode;
		    /* if (!hashTableResize(&table, tempNode, index)) return 1; */
		    break;
		}
	    }
	}
    }
    
    return 0;
}

