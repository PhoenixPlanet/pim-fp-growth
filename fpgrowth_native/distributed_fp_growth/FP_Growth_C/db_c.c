#include "db_c.h"

// Hash function
static unsigned int hash(int key) {
    return (unsigned int)key % HASH_TABLE_SIZE;
}

// HashMap implementation
HashMap* hashmap_create() {
    HashMap* map = (HashMap*)malloc(sizeof(HashMap));
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        map->buckets[i] = NULL;
    }
    return map;
}

void hashmap_destroy(HashMap* map) {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode* node = map->buckets[i];
        while (node != NULL) {
            HashNode* temp = node;
            node = node->next;
            free(temp);
        }
    }
    free(map);
}

void hashmap_put(HashMap* map, int key, int value) {
    unsigned int index = hash(key);
    HashNode* node = map->buckets[index];
    
    while (node != NULL) {
        if (node->key == key) {
            node->value = value;
            return;
        }
        node = node->next;
    }
    
    HashNode* new_node = (HashNode*)malloc(sizeof(HashNode));
    new_node->key = key;
    new_node->value = value;
    new_node->next = map->buckets[index];
    map->buckets[index] = new_node;
}

int hashmap_get(HashMap* map, int key, int* found) {
    unsigned int index = hash(key);
    HashNode* node = map->buckets[index];
    
    while (node != NULL) {
        if (node->key == key) {
            *found = 1;
            return node->value;
        }
        node = node->next;
    }
    
    *found = 0;
    return 0;
}

void hashmap_increment(HashMap* map, int key) {
    int found;
    int value = hashmap_get(map, key, &found);
    if (found) {
        hashmap_put(map, key, value + 1);
    } else {
        hashmap_put(map, key, 1);
    }
}

void hashmap_clear(HashMap* map) {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode* node = map->buckets[i];
        while (node != NULL) {
            HashNode* temp = node;
            node = node->next;
            free(temp);
        }
        map->buckets[i] = NULL;
    }
}

// IntPairArray implementation
IntPairArray* intpair_array_create() {
    IntPairArray* arr = (IntPairArray*)malloc(sizeof(IntPairArray));
    arr->capacity = 16;
    arr->size = 0;
    arr->data = (IntPair*)malloc(sizeof(IntPair) * arr->capacity);
    return arr;
}

void intpair_array_destroy(IntPairArray* arr) {
    free(arr->data);
    free(arr);
}

void intpair_array_add(IntPairArray* arr, int first, int second) {
    if (arr->size >= arr->capacity) {
        arr->capacity *= 2;
        arr->data = (IntPair*)realloc(arr->data, sizeof(IntPair) * arr->capacity);
    }
    arr->data[arr->size].first = first;
    arr->data[arr->size].second = second;
    arr->size++;
}

// IntArray implementation
IntArray* intarray_create() {
    IntArray* arr = (IntArray*)malloc(sizeof(IntArray));
    arr->capacity = 16;
    arr->size = 0;
    arr->data = (int*)malloc(sizeof(int) * arr->capacity);
    return arr;
}

void intarray_destroy(IntArray* arr) {
    free(arr->data);
    free(arr);
}

void intarray_add(IntArray* arr, int value) {
    if (arr->size >= arr->capacity) {
        arr->capacity *= 2;
        arr->data = (int*)realloc(arr->data, sizeof(int) * arr->capacity);
    }
    arr->data[arr->size++] = value;
}

void intarray_clear(IntArray* arr) {
    arr->size = 0;
}

// IntArrayArray implementation
IntArrayArray* intarray_array_create() {
    IntArrayArray* arr = (IntArrayArray*)malloc(sizeof(IntArrayArray));
    arr->capacity = 16;
    arr->size = 0;
    arr->data = (IntArray*)malloc(sizeof(IntArray) * arr->capacity);
    return arr;
}

void intarray_array_destroy(IntArrayArray* arr) {
    for (size_t i = 0; i < arr->size; i++) {
        free(arr->data[i].data);
    }
    free(arr->data);
    free(arr);
}

void intarray_array_add(IntArrayArray* arr, IntArray* int_arr) {
    if (arr->size >= arr->capacity) {
        arr->capacity *= 2;
        arr->data = (IntArray*)realloc(arr->data, sizeof(IntArray) * arr->capacity);
    }
    // Deep copy the IntArray
    arr->data[arr->size].capacity = int_arr->size;
    arr->data[arr->size].size = int_arr->size;
    arr->data[arr->size].data = (int*)malloc(sizeof(int) * int_arr->size);
    memcpy(arr->data[arr->size].data, int_arr->data, sizeof(int) * int_arr->size);
    arr->size++;
}

// Database implementation
Database* database_create(const char* file_path) {
    Database* db = (Database*)malloc(sizeof(Database));
    db->file_path = (char*)malloc(strlen(file_path) + 1);
    strcpy(db->file_path, file_path);
    
    db->file = fopen(file_path, "r");
    if (db->file == NULL) {
        fprintf(stderr, "Could not open file: %s\n", file_path);
        free(db->file_path);
        free(db);
        return NULL;
    }
    
    db->min_support = 0;
    db->item_count = hashmap_create();
    return db;
}

void database_destroy(Database* db) {
    if (db->file != NULL) {
        fclose(db->file);
    }
    free(db->file_path);
    hashmap_destroy(db->item_count);
    free(db);
}

void database_seek_to_start(Database* db) {
    fseek(db->file, 0, SEEK_SET);
}

IntPairArray* database_scan_for_frequent_items(Database* db, int min_support) {
    char line[4096];
    
    db->min_support = min_support;
    database_seek_to_start(db);
    hashmap_clear(db->item_count);
    
    while (fgets(line, sizeof(line), db->file) != NULL) {
        char* token = strtok(line, " \t\n");
        while (token != NULL) {
            int item = atoi(token);
            hashmap_increment(db->item_count, item);
            token = strtok(NULL, " \t\n");
        }
    }
    
    IntPairArray* frequent_items = intpair_array_create();
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode* node = db->item_count->buckets[i];
        while (node != NULL) {
            if (node->value >= min_support) {
                intpair_array_add(frequent_items, node->key, node->value);
            }
            node = node->next;
        }
    }
    
    return frequent_items;
}

// Comparison function for qsort
static HashMap* global_item_count = NULL;

static int compare_items_by_count(const void* a, const void* b) {
    int item_a = *(int*)a;
    int item_b = *(int*)b;
    
    int found_a, found_b;
    int count_a = hashmap_get(global_item_count, item_a, &found_a);
    int count_b = hashmap_get(global_item_count, item_b, &found_b);
    
    if (count_b != count_a) {
        return count_b - count_a;  // Descending order
    }
    return 0;
}

IntArrayArray* database_get_all_filtered_transactions(Database* db) {
    database_seek_to_start(db);
    IntArrayArray* transactions = intarray_array_create();
    char line[4096];
    
    global_item_count = db->item_count;
    
    while (fgets(line, sizeof(line), db->file) != NULL) {
        IntArray* items = intarray_create();
        char* token = strtok(line, " \t\n");
        
        while (token != NULL) {
            int item = atoi(token);
            int found;
            int count = hashmap_get(db->item_count, item, &found);
            if (found && count >= db->min_support) {
                intarray_add(items, item);
            }
            token = strtok(NULL, " \t\n");
        }
        
        // Sort items by frequency
        if (items->size > 0) {
            qsort(items->data, items->size, sizeof(int), compare_items_by_count);
            intarray_array_add(transactions, items);
        } else {
            intarray_destroy(items);
        }
    }
    
    return transactions;
}
