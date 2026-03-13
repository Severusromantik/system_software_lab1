#include "block.h"
#include "config.h"

bool block_split(block_header_t* block, size_t size) {
    size_t old_total_size = block_get_size(block);
    
    if (old_total_size >= size + sizeof(block_header_t) + ALIGNMENT) {
        bool was_last = block_is_last(block);
        
        block_set_size(block, size);
        block_set_last(block, false); 

        block_header_t* next_block = (block_header_t*)((char*)block + size);
        
        next_block->size_status = 0; 
        block_set_size(next_block, old_total_size - size);
        block_set_prev_size(next_block, size);
        block_set_busy(next_block, false);
        block_set_first(next_block, false);
        block_set_last(next_block, was_last);

        if (!was_last) {
            block_header_t* after_next = (block_header_t*)((char*)next_block + block_get_size(next_block));
            block_set_prev_size(after_next, block_get_size(next_block));
        }
        return true;
    }
    return false;
}

block_header_t* block_merge(block_header_t* block) {
    if (block_is_last(block)) return block;

    block_header_t* next = block_next(block);

    if (next && !block_is_busy(next)) {
        size_t new_size = block_get_size(block) + block_get_size(next);
        bool next_was_last = block_is_last(next);
        
        block_set_size(block, new_size);
        block_set_last(block, next_was_last);
        
        if (!next_was_last) {
            block_header_t* after_next = block_next(block);
            block_set_prev_size(after_next, new_size);
        }
    }
    return block;
}

