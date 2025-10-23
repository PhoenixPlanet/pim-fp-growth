#ifndef DB_H
#define DB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Simple hash map implementation for item counts
#define HASH_TABLE_SIZE 10000

typedef struct HashNode {
    int key;
    int value;
    struct HashNode* next;
} HashNode;

typedef struct {
    HashNode* buckets[HASH_TABLE_SIZE];
} HashMap;

// Dynamic array for integer pairs
typedef struct {
    int first;
    int second;
} IntPair;

typedef struct {
    IntPair* data;
    size_t size;
    size_t capacity;
} IntPairArray;

// Dynamic array for integer arrays
typedef struct {
    int* data;
    size_t size;
    size_t capacity;
} IntArray;

typedef struct {
    IntArray* data;
    size_t size;
    size_t capacity;
} IntArrayArray;

// Database structure
typedef struct {
    char* file_path;
    FILE* file;
    int min_support;
    HashMap* item_count;
} Database;

// Function declarations
Database* database_create(const char* file_path);
void database_destroy(Database* db);
void database_seek_to_start(Database* db);
IntPairArray* database_scan_for_frequent_items(Database* db, int min_support);
IntArrayArray* database_get_all_filtered_transactions(Database* db);

// HashMap functions
HashMap* hashmap_create();
void hashmap_destroy(HashMap* map);
void hashmap_put(HashMap* map, int key, int value);
int hashmap_get(HashMap* map, int key, int* found);
void hashmap_increment(HashMap* map, int key);
void hashmap_clear(HashMap* map);

// IntPairArray functions
IntPairArray* intpair_array_create();
void intpair_array_destroy(IntPairArray* arr);
void intpair_array_add(IntPairArray* arr, int first, int second);

// IntArray functions
IntArray* intarray_create();
void intarray_destroy(IntArray* arr);
void intarray_add(IntArray* arr, int value);
void intarray_clear(IntArray* arr);

// IntArrayArray functions
IntArrayArray* intarray_array_create();
void intarray_array_destroy(IntArrayArray* arr);
void intarray_array_add(IntArrayArray* arr, IntArray* int_arr);

#endif
