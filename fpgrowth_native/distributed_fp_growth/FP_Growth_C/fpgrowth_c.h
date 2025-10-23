#ifndef FPGROWTH_H
#define FPGROWTH_H

#include <stdlib.h>
#include "db_c.h"

// Node structure for FP-Tree
typedef struct Node {
    int item;
    int count;
    struct Node* parent;
    struct Node** children;
    size_t num_children;
    size_t children_capacity;
} Node;

// Node link list
typedef struct NodeLink {
    Node* node;
    struct NodeLink* next;
} NodeLink;

// Header table entry
typedef struct {
    int item;
    int frequency;
    NodeLink* node_link;
} HeaderTableEntry;

// Pattern base entry (for conditional pattern base)
typedef struct {
    IntArray* items;
    int count;
} PatternBaseEntry;

typedef struct {
    PatternBaseEntry* data;
    size_t size;
    size_t capacity;
} PatternBaseArray;

// FPTree structure
typedef struct {
    Node* root;
    Database* db;
    int min_support;
    HeaderTableEntry* header_table;
    size_t header_table_size;
    HashMap* global_item_order;
} FPTree;

// Node functions
Node* node_create(int item, int count, Node* parent);
void node_destroy(Node* node);
void node_add_child(Node* parent, Node* child);

// NodeLink functions
NodeLink* nodelink_create(Node* node);
void nodelink_destroy(NodeLink* link);
void nodelink_add(NodeLink** head, Node* node);

// PatternBaseArray functions
PatternBaseArray* patternbase_array_create();
void patternbase_array_destroy(PatternBaseArray* arr);
void patternbase_array_add(PatternBaseArray* arr, IntArray* items, int count);

// FPTree functions
FPTree* fptree_create(int min_support, Database* db);
FPTree* fptree_create_empty(int min_support);
void fptree_destroy(FPTree* tree);
void fptree_build_tree(FPTree* tree);
void fptree_build_conditional_tree(FPTree* tree, PatternBaseArray* pattern_base, int min_support);
void fptree_build_conditional_tree_with_order(FPTree* tree, PatternBaseArray* pattern_base, int min_support, HashMap* global_order);
void fptree_mine_pattern(FPTree* tree, IntArray* prefix_path, IntArrayArray* frequent_itemsets);
void fptree_delete_tree(FPTree* tree);

#endif
