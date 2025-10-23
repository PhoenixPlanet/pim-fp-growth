#include "fpgrowth_c.h"
#include "db_c.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Usage: %s <data_file> <min_support>\n", argv[0]);
        return 1;
    }
    
    char* db_path = argv[1];
    int min_support = atoi(argv[2]);
    
    printf("Creating database...\n");
    Database* db = database_create(db_path);
    if (db == NULL) {
        return 1;
    }
    
    printf("Creating FP-Tree...\n");
    FPTree* fp_tree = fptree_create(min_support, db);
    
    printf("Building tree...\n");
    fptree_build_tree(fp_tree);
    
    printf("Mining patterns... header_table_size=%zu\n", fp_tree->header_table_size);
    fflush(stdout);
    IntArrayArray* frequent_itemsets = intarray_array_create();
    IntArray* prefix_path = intarray_create();
    printf("About to call fptree_mine_pattern\n");
    fflush(stdout);
    fptree_mine_pattern(fp_tree, prefix_path, frequent_itemsets);
    printf("Finished mining\n");
    fflush(stdout);
    
    for (size_t i = 0; i < frequent_itemsets->size; i++) {
        IntArray* itemset = &frequent_itemsets->data[i];
        for (size_t j = 0; j < itemset->size; j++) {
            printf("%d ", itemset->data[j]);
        }
        printf("\n");
    }
    
    intarray_destroy(prefix_path);
    intarray_array_destroy(frequent_itemsets);
    fptree_destroy(fp_tree);
    database_destroy(db);
    
    return 0;
}
