#ifndef PARAM_H
#define PARAM_H

// PIM
#ifndef NR_DPUS
#define NR_DPUS 64
#endif
#ifndef NR_TASKLETS
#define NR_TASKLETS 16
#endif

#define DPU_FP_GROWTH "dpu_fp_growth"

#define BLOCK_SIZE (1024)
#define MRAM_MAX (64ull << 20)
#define MRAM_RESERVED (1ull << 20)
#define MRAM_FP_ARRAY_SZ (16ull << 20)
#define MRAM_FP_ELEPOS_SZ (1ull << 19)

#define ALIGN_DOWN(BYTES, ALIGN) ((BYTES) - ((BYTES) % (ALIGN)))
#define MRAM_AVAILABLE ALIGN_DOWN(MRAM_MAX - MRAM_RESERVED, 8)

#ifndef NR_DB_ITEMS
#define NR_DB_ITEMS 1024
#endif

#define DPU_CONFIG "backend=simulator"

#define NR_THREADS 4

#endif