#include "fpgrowth_c.h"
#include <stdio.h>
#include <string.h>

// Node implementation
Node* node_create(int item, int count, Node* parent) {
    Node* node = (Node*)malloc(sizeof(Node));
    node->item = item;
    node->count = count;
    node->parent = parent;
    node->children = NULL;
    node->num_children = 0;
    node->children_capacity = 0;
    return node;
}

void node_destroy(Node* node) {
    for (size_t i = 0; i < node->num_children; i++) {
        node_destroy(node->children[i]);
    }
    if (node->children != NULL) {
        free(node->children);
    }
    free(node);
}

void node_add_child(Node* parent, Node* child) {
    if (parent->num_children >= parent->children_capacity) {
        parent->children_capacity = parent->children_capacity == 0 ? 4 : parent->children_capacity * 2;
        parent->children = (Node**)realloc(parent->children, sizeof(Node*) * parent->children_capacity);
    }
    parent->children[parent->num_children++] = child;
}

// NodeLink implementation
NodeLink* nodelink_create(Node* node) {
    NodeLink* link = (NodeLink*)malloc(sizeof(NodeLink));
    link->node = node;
    link->next = NULL;
    return link;
}

void nodelink_destroy(NodeLink* link) {
    NodeLink* current = link;
    while (current != NULL) {
        NodeLink* temp = current;
        current = current->next;
        free(temp);
    }
}

void nodelink_add(NodeLink** head, Node* node) {
    NodeLink* new_link = nodelink_create(node);
    if (*head == NULL) {
        *head = new_link;
    } else {
        NodeLink* current = *head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = new_link;
    }
}

// PatternBaseArray implementation
PatternBaseArray* patternbase_array_create() {
    PatternBaseArray* arr = (PatternBaseArray*)malloc(sizeof(PatternBaseArray));
    arr->capacity = 16;
    arr->size = 0;
    arr->data = (PatternBaseEntry*)malloc(sizeof(PatternBaseEntry) * arr->capacity);
    return arr;
}

void patternbase_array_destroy(PatternBaseArray* arr) {
    for (size_t i = 0; i < arr->size; i++) {
        intarray_destroy(arr->data[i].items);
    }
    free(arr->data);
    free(arr);
}

void patternbase_array_add(PatternBaseArray* arr, IntArray* items, int count) {
    if (arr->size >= arr->capacity) {
        arr->capacity *= 2;
        arr->data = (PatternBaseEntry*)realloc(arr->data, sizeof(PatternBaseEntry) * arr->capacity);
    }
    arr->data[arr->size].items = items;
    arr->data[arr->size].count = count;
    arr->size++;
}

// FPTree implementation
FPTree* fptree_create(int min_support, Database* db) {
    FPTree* tree = (FPTree*)malloc(sizeof(FPTree));
    tree->root = node_create(-1, 0, NULL);
    tree->db = db;
    tree->min_support = min_support;
    tree->header_table = NULL;
    tree->header_table_size = 0;
    tree->global_item_order = hashmap_create();
    return tree;
}

FPTree* fptree_create_empty(int min_support) {
    FPTree* tree = (FPTree*)malloc(sizeof(FPTree));
    tree->root = node_create(-1, 0, NULL);
    tree->db = NULL;
    tree->min_support = min_support;
    tree->header_table = NULL;
    tree->header_table_size = 0;
    tree->global_item_order = hashmap_create();
    return tree;
}

void fptree_destroy(FPTree* tree) {
    node_destroy(tree->root);
    
    for (size_t i = 0; i < tree->header_table_size; i++) {
        nodelink_destroy(tree->header_table[i].node_link);
    }
    if (tree->header_table != NULL) {
        free(tree->header_table);
    }
    
    hashmap_destroy(tree->global_item_order);
    free(tree);
}

// Comparison function for sorting header table entries by frequency
static int compare_frequency_desc(const void* a, const void* b) {
    HeaderTableEntry* entry_a = (HeaderTableEntry*)a;
    HeaderTableEntry* entry_b = (HeaderTableEntry*)b;
    return entry_b->frequency - entry_a->frequency;
}

// Comparison function for sorting header table entries by global order
static HashMap* global_order_for_sort = NULL;

static int compare_by_global_order(const void* a, const void* b) {
    HeaderTableEntry* entry_a = (HeaderTableEntry*)a;
    HeaderTableEntry* entry_b = (HeaderTableEntry*)b;
    
    int found_a, found_b;
    int order_a = hashmap_get(global_order_for_sort, entry_a->item, &found_a);
    int order_b = hashmap_get(global_order_for_sort, entry_b->item, &found_b);
    
    if (found_a && found_b) {
        return order_a - order_b;
    }
    // Fallback to frequency
    return entry_b->frequency - entry_a->frequency;
}

void fptree_build_tree(FPTree* tree) {
    IntPairArray* frequent_items = database_scan_for_frequent_items(tree->db, tree->min_support);
    
    // Sort by frequency (descending)
    for (size_t i = 0; i < frequent_items->size - 1; i++) {
        for (size_t j = 0; j < frequent_items->size - i - 1; j++) {
            if (frequent_items->data[j].second < frequent_items->data[j + 1].second) {
                IntPair temp = frequent_items->data[j];
                frequent_items->data[j] = frequent_items->data[j + 1];
                frequent_items->data[j + 1] = temp;
            }
        }
    }
    
    // Build header table and global item order
    hashmap_clear(tree->global_item_order);
    tree->header_table_size = frequent_items->size;
    tree->header_table = (HeaderTableEntry*)malloc(sizeof(HeaderTableEntry) * tree->header_table_size);
    
    for (size_t i = 0; i < frequent_items->size; i++) {
        tree->header_table[i].item = frequent_items->data[i].first;
        tree->header_table[i].frequency = frequent_items->data[i].second;
        tree->header_table[i].node_link = NULL;
        hashmap_put(tree->global_item_order, frequent_items->data[i].first, (int)i);
    }
    
    intpair_array_destroy(frequent_items);
    
    // Build tree from transactions
    IntArrayArray* transactions = database_get_all_filtered_transactions(tree->db);
    
    for (size_t t = 0; t < transactions->size; t++) {
        IntArray* items = &transactions->data[t];
        Node* current_node = tree->root;
        
        for (size_t i = 0; i < items->size; i++) {
            int item = items->data[i];
            int found = 0;
            
            for (size_t c = 0; c < current_node->num_children; c++) {
                if (current_node->children[c]->item == item) {
                    current_node->children[c]->count++;
                    current_node = current_node->children[c];
                    found = 1;
                    break;
                }
            }
            
            if (!found) {
                Node* new_node = node_create(item, 1, current_node);
                node_add_child(current_node, new_node);
                current_node = new_node;
                
                // Add to header table node link
                for (size_t h = 0; h < tree->header_table_size; h++) {
                    if (tree->header_table[h].item == item) {
                        nodelink_add(&tree->header_table[h].node_link, new_node);
                        break;
                    }
                }
            }
        }
    }
    
    intarray_array_destroy(transactions);
}

void fptree_build_conditional_tree_with_order(FPTree* tree, PatternBaseArray* pattern_base, int min_support, HashMap* global_order) {
    // Count items in pattern base
    HashMap* item_count = hashmap_create();
    
    for (size_t i = 0; i < pattern_base->size; i++) {
        IntArray* transaction = pattern_base->data[i].items;
        int count = pattern_base->data[i].count;
        
        for (size_t j = 0; j < transaction->size; j++) {
            int item = transaction->data[j];
            int found;
            int current_count = hashmap_get(item_count, item, &found);
            if (found) {
                hashmap_put(item_count, item, current_count + count);
            } else {
                hashmap_put(item_count, item, count);
            }
        }
    }
    
    // Build header table
    size_t max_items = pattern_base->size * 10;  // Estimate
    HeaderTableEntry* temp_header = (HeaderTableEntry*)malloc(sizeof(HeaderTableEntry) * max_items);
    size_t header_count = 0;
    
    for (int h = 0; h < HASH_TABLE_SIZE; h++) {
        HashNode* node = item_count->buckets[h];
        while (node != NULL) {
            if (node->value >= min_support) {
                temp_header[header_count].item = node->key;
                temp_header[header_count].frequency = node->value;
                temp_header[header_count].node_link = NULL;
                header_count++;
            }
            node = node->next;
        }
    }
    
    tree->header_table_size = header_count;
    tree->header_table = (HeaderTableEntry*)malloc(sizeof(HeaderTableEntry) * header_count);
    memcpy(tree->header_table, temp_header, sizeof(HeaderTableEntry) * header_count);
    free(temp_header);
    
    // Sort by global order
    global_order_for_sort = global_order;
    qsort(tree->header_table, tree->header_table_size, sizeof(HeaderTableEntry), compare_by_global_order);
    
    // Store global order
    hashmap_clear(tree->global_item_order);
    for (int h = 0; h < HASH_TABLE_SIZE; h++) {
        HashNode* node = global_order->buckets[h];
        while (node != NULL) {
            hashmap_put(tree->global_item_order, node->key, node->value);
            node = node->next;
        }
    }
    
    // Build tree from pattern base
    for (size_t i = 0; i < pattern_base->size; i++) {
        IntArray* transaction = pattern_base->data[i].items;
        int count = pattern_base->data[i].count;
        
        // Filter items
        IntArray* filtered_items = intarray_create();
        for (size_t j = 0; j < transaction->size; j++) {
            int item = transaction->data[j];
            int found;
            int item_cnt = hashmap_get(item_count, item, &found);
            if (found && item_cnt >= min_support) {
                intarray_add(filtered_items, item);
            }
        }
        
        // Sort by global order
        for (size_t a = 0; a < filtered_items->size - 1; a++) {
            for (size_t b = 0; b < filtered_items->size - a - 1; b++) {
                int found_a, found_b;
                int order_a = hashmap_get(global_order, filtered_items->data[b], &found_a);
                int order_b = hashmap_get(global_order, filtered_items->data[b + 1], &found_b);
                
                if (found_a && found_b && order_a > order_b) {
                    int temp = filtered_items->data[b];
                    filtered_items->data[b] = filtered_items->data[b + 1];
                    filtered_items->data[b + 1] = temp;
                }
            }
        }
        
        // Insert into tree
        Node* current_node = tree->root;
        for (size_t j = 0; j < filtered_items->size; j++) {
            int item = filtered_items->data[j];
            int found = 0;
            
            for (size_t c = 0; c < current_node->num_children; c++) {
                if (current_node->children[c]->item == item) {
                    current_node->children[c]->count += count;
                    current_node = current_node->children[c];
                    found = 1;
                    break;
                }
            }
            
            if (!found) {
                Node* new_node = node_create(item, count, current_node);
                node_add_child(current_node, new_node);
                current_node = new_node;
                
                // Add to header table
                for (size_t h = 0; h < tree->header_table_size; h++) {
                    if (tree->header_table[h].item == item) {
                        nodelink_add(&tree->header_table[h].node_link, new_node);
                        break;
                    }
                }
            }
        }
        
        intarray_destroy(filtered_items);
    }
    
    hashmap_destroy(item_count);
}

void fptree_build_conditional_tree(FPTree* tree, PatternBaseArray* pattern_base, int min_support) {
    // Count items in pattern base
    HashMap* item_count = hashmap_create();
    
    for (size_t i = 0; i < pattern_base->size; i++) {
        IntArray* transaction = pattern_base->data[i].items;
        int count = pattern_base->data[i].count;
        
        for (size_t j = 0; j < transaction->size; j++) {
            int item = transaction->data[j];
            int found;
            int current_count = hashmap_get(item_count, item, &found);
            if (found) {
                hashmap_put(item_count, item, current_count + count);
            } else {
                hashmap_put(item_count, item, count);
            }
        }
    }
    
    // Build header table
    size_t max_items = pattern_base->size * 10;
    HeaderTableEntry* temp_header = (HeaderTableEntry*)malloc(sizeof(HeaderTableEntry) * max_items);
    size_t header_count = 0;
    
    for (int h = 0; h < HASH_TABLE_SIZE; h++) {
        HashNode* node = item_count->buckets[h];
        while (node != NULL) {
            if (node->value >= min_support) {
                temp_header[header_count].item = node->key;
                temp_header[header_count].frequency = node->value;
                temp_header[header_count].node_link = NULL;
                header_count++;
            }
            node = node->next;
        }
    }
    
    tree->header_table_size = header_count;
    tree->header_table = (HeaderTableEntry*)malloc(sizeof(HeaderTableEntry) * header_count);
    memcpy(tree->header_table, temp_header, sizeof(HeaderTableEntry) * header_count);
    free(temp_header);
    
    // Sort by frequency
    qsort(tree->header_table, tree->header_table_size, sizeof(HeaderTableEntry), compare_frequency_desc);
    
    // Build tree from pattern base
    for (size_t i = 0; i < pattern_base->size; i++) {
        IntArray* transaction = pattern_base->data[i].items;
        int count = pattern_base->data[i].count;
        
        // Filter and sort items
        IntArray* filtered_items = intarray_create();
        for (size_t j = 0; j < transaction->size; j++) {
            int item = transaction->data[j];
            int found;
            int item_cnt = hashmap_get(item_count, item, &found);
            if (found && item_cnt >= min_support) {
                intarray_add(filtered_items, item);
            }
        }
        
        // Sort by frequency
        for (size_t a = 0; a < filtered_items->size - 1; a++) {
            for (size_t b = 0; b < filtered_items->size - a - 1; b++) {
                int found_a, found_b;
                int count_a = hashmap_get(item_count, filtered_items->data[b], &found_a);
                int count_b = hashmap_get(item_count, filtered_items->data[b + 1], &found_b);
                
                if (count_a < count_b) {
                    int temp = filtered_items->data[b];
                    filtered_items->data[b] = filtered_items->data[b + 1];
                    filtered_items->data[b + 1] = temp;
                }
            }
        }
        
        // Insert into tree
        Node* current_node = tree->root;
        for (size_t j = 0; j < filtered_items->size; j++) {
            int item = filtered_items->data[j];
            int found = 0;
            
            for (size_t c = 0; c < current_node->num_children; c++) {
                if (current_node->children[c]->item == item) {
                    current_node->children[c]->count += count;
                    current_node = current_node->children[c];
                    found = 1;
                    break;
                }
            }
            
            if (!found) {
                Node* new_node = node_create(item, count, current_node);
                node_add_child(current_node, new_node);
                current_node = new_node;
                
                // Add to header table
                for (size_t h = 0; h < tree->header_table_size; h++) {
                    if (tree->header_table[h].item == item) {
                        nodelink_add(&tree->header_table[h].node_link, new_node);
                        break;
                    }
                }
            }
        }
        
        intarray_destroy(filtered_items);
    }
    
    hashmap_destroy(item_count);
}

void fptree_mine_pattern(FPTree* tree, IntArray* prefix_path, IntArrayArray* frequent_itemsets) {
    printf("Entered fptree_mine_pattern\n");
    fflush(stdout);
    
    // Check if tree or header_table is NULL
    if (tree == NULL) {
        printf("tree is NULL\n");
        return;
    }
    if (tree->header_table == NULL) {
        printf("header_table is NULL\n");
        return;
    }
    
    printf("Starting loop, size=%zu\n", tree->header_table_size);
    fflush(stdout);
    
    // Process header table in forward order (most frequent to least frequent)
    for (size_t e = 0; e < tree->header_table_size; e++) {
        printf("Loop iteration %zu\n", e);
        fflush(stdout);
        HeaderTableEntry* entry = &tree->header_table[e];
        printf("Got entry\n");
        int item = entry->item;
        printf("Got item %d\n", item);
        
        // Create new prefix path
        IntArray* new_prefix_path = intarray_create();
        printf("Created new_prefix_path\n");
        for (size_t i = 0; i < prefix_path->size; i++) {
            intarray_add(new_prefix_path, prefix_path->data[i]);
        }
        printf("Copied prefix_path\n");
        intarray_add(new_prefix_path, item);
        printf("Added item to prefix_path\n");
        
        // Add to frequent itemsets (deep copy happens here)
        printf("About to add to frequent_itemsets\n");
        fflush(stdout);
        intarray_array_add(frequent_itemsets, new_prefix_path);
        printf("Added to frequent_itemsets\n");
        fflush(stdout);
        
        // Build conditional pattern base
        printf("Creating conditional_pattern_base\n");
        fflush(stdout);
        PatternBaseArray* conditional_pattern_base = patternbase_array_create();
        printf("Created conditional_pattern_base\n");
        fflush(stdout);
        
        NodeLink* link = entry->node_link;
        while (link != NULL && link->node != NULL) {
            Node* node = link->node;
            Node* current = node->parent;
            IntArray* path = intarray_create();
            
            while (current != NULL && current->item != -1) {
                intarray_add(path, current->item);
                current = current->parent;
            }
            
            // Reverse path
            for (size_t i = 0; i < path->size / 2; i++) {
                int temp = path->data[i];
                path->data[i] = path->data[path->size - 1 - i];
                path->data[path->size - 1 - i] = temp;
            }
            
            if (path->size > 0) {
                patternbase_array_add(conditional_pattern_base, path, node->count);
            } else {
                intarray_destroy(path);
            }
            
            link = link->next;
        }
        
        if (conditional_pattern_base->size > 0) {
            FPTree* conditional_tree = fptree_create_empty(tree->min_support);
            fptree_build_conditional_tree_with_order(conditional_tree, conditional_pattern_base, tree->min_support, tree->global_item_order);
            fptree_mine_pattern(conditional_tree, new_prefix_path, frequent_itemsets);
            fptree_destroy(conditional_tree);
        }
        
        // Free the new_prefix_path after use
        intarray_destroy(new_prefix_path);
        patternbase_array_destroy(conditional_pattern_base);
    }
}

void fptree_delete_tree(FPTree* tree) {
    fptree_destroy(tree);
}
