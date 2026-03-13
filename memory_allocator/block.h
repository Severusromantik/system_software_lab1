#ifndef BLOCK_H
#define BLOCK_H

#include <stdbool.h>
#include <stddef.h>

#define BLOCK_SIZE_MASK (~(size_t)0x7)
#define BLOCK_BUSY_MASK 0x1
#define BLOCK_FIRST_MASK 0x2
#define BLOCK_LAST_MASK 0x4

typedef struct {
    size_t prev_size;
    size_t size_status;
    size_t offset;    
} block_header_t;

static inline size_t block_get_size(block_header_t* block) { return block->size_status & BLOCK_SIZE_MASK; }
static inline bool block_is_busy(block_header_t* block) { return block->size_status & BLOCK_BUSY_MASK; }
static inline bool block_is_first(block_header_t* block) { return block->size_status & BLOCK_FIRST_MASK; }
static inline bool block_is_last(block_header_t* block) { return block->size_status & BLOCK_LAST_MASK; }
static inline size_t block_get_prev_size(block_header_t* block) { return block->prev_size; }
static inline size_t block_get_offset(block_header_t* block) { return block->offset; }

static inline void block_set_size(block_header_t* block, size_t size) {
    block->size_status = (block->size_status & ~BLOCK_SIZE_MASK) | (size & BLOCK_SIZE_MASK);
}
static inline void block_set_busy(block_header_t* block, bool busy) {
    if (busy) block->size_status |= BLOCK_BUSY_MASK;
    else block->size_status &= ~BLOCK_BUSY_MASK;
}
static inline void block_set_first(block_header_t* block, bool first) {
    if (first) block->size_status |= BLOCK_FIRST_MASK;
    else block->size_status &= ~BLOCK_FIRST_MASK;
}
static inline void block_set_last(block_header_t* block, bool last) {
    if (last) block->size_status |= BLOCK_LAST_MASK;
    else block->size_status &= ~BLOCK_LAST_MASK;
}
static inline void block_set_prev_size(block_header_t* block, size_t size) { block->prev_size = size; }
static inline void block_set_offset(block_header_t* block, size_t offset) { block->offset = offset; }

static inline block_header_t* block_next(block_header_t* block) {
    if (block_is_last(block)) return NULL;
    return (block_header_t*)((char*)block + block_get_size(block));
}

static inline block_header_t* block_prev(block_header_t* block) {
    if (block_is_first(block)) return NULL;
    return (block_header_t*)((char*)block - block_get_prev_size(block));
}

static inline void* block_to_payload(block_header_t* block) { return (void*)(block + 1); }
static inline block_header_t* payload_to_block(void* payload) { return (block_header_t*)payload - 1; }

bool block_split(block_header_t* block, size_t size);
block_header_t* block_merge(block_header_t* block);

#endif


