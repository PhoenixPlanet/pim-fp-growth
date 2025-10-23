#include <mram.h>
#include <stdint.h>
#include <sysdef.h>
#include <stddef.h>
#include <defs.h>
#include <barrier.h>
#include <alloc.h>
#include <vmutex.h>
#include <mutex.h>

#include "param.h"
#include "common.h"

int main() {
    const sysname_t id = me();

    if (id == 0) {
        mem_reset();
        cache_sets = init_cache();
    }
    barrier_wait(&barrier);
    
    for (int i = id; i < k_elepos_size; i += NR_TASKLETS) {
        candidate_entry_t candidate;
        elepos_entry_t entry;
        fp_array_entry_t fp_item;
        //Read ElePos Entry
        get_k_elepos_item(i, &entry);
        if (entry.item == 0) {
            continue; // Skip if item is 0 (root)
        }
        get_fp_array_item(entry.pos, &fp_item); // Get the corresponding FPArrayEntry
        uint32_t suffix_idx = fp_item.parent_pos;
        get_fp_array_item(fp_item.parent_pos, &fp_item); // Get the parent FPArrayEntry
        
        int candidate_idx = 0;
        while (fp_item.item != 0) {
            //Create candidate itemsets
            candidate.prefix_item = entry.item;
            candidate.suffix_item = fp_item.item;
            candidate.suffix_item_pos = suffix_idx;
            candidate.support = entry.support;

            set_candidate_item(entry.candidate_start_idx + candidate_idx++, &candidate);

            suffix_idx = fp_item.parent_pos;
            get_fp_array_item(fp_item.parent_pos, &fp_item); // Get the next parent
        }
    }
}