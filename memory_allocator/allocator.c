#include "allocator.h"
#include "block.h"
#include "kernel.h"
#include "config.h"
#include "list.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define PAGE_SIZE 4096
#define REALLOC_THRESHOLD 0.8

typedef struct arena_header {
    struct arena_header* next;
    struct arena_header* prev;
    size_t size;
} arena_header_t;

static arena_header_t* arenas_list = NULL;
static free_node_t* free_list_head = NULL;

static void try_release_pages(block_header_t* block) {
    if (block_is_busy(block)) return;

    size_t payload_ptr = (size_t)block_to_payload(block);
    size_t payload_size = block_get_size(block) - sizeof(block_header_t);

    size_t page_start = (payload_ptr + PAGE_SIZE - 1) & ~(size_t)(PAGE_SIZE - 1);

    size_t page_end = (payload_ptr + payload_size) & ~(size_t)(PAGE_SIZE - 1);

    if (page_start < page_end) {
        sys_release_pages((void*)page_start, page_end - page_start);
    }
}

static bool create_new_arena(size_t required_payload) {
    size_t h_size = ALIGN(sizeof(arena_header_t));
    size_t total = (required_payload + h_size > DEFAULT_ARENA_SIZE) 
                   ? (required_payload + h_size) : DEFAULT_ARENA_SIZE;

    void* raw = sys_get_memory(total);
    if (!raw) return false;

    arena_header_t* arena = (arena_header_t*)raw;
    arena->size = total;
    arena->next = arenas_list;
    arena->prev = NULL;
    if (arenas_list) arenas_list->prev = arena;
    arenas_list = arena;

    block_header_t* first = (block_header_t*)((char*)raw + h_size);
    first->size_status = 0;
    block_set_size(first, total - h_size);
    block_set_first(first, true);
    block_set_last(first, true);
    block_set_busy(first, false);
    block_set_prev_size(first, 0);
    block_set_offset(first, h_size + sizeof(block_header_t)); 

    list_add(&free_list_head, first);
    return true;
}

void* mem_alloc(size_t size) {
    if (size == 0) return NULL;
    size_t total_size = ALIGN(size + sizeof(block_header_t));

    while (true) {
        free_node_t* curr = free_list_head;
        block_header_t* best = NULL;
        size_t min_diff = SIZE_MAX;

        while (curr) {
            block_header_t* b = node_to_block(curr);
            if (block_get_size(b) >= total_size) {
                size_t d = block_get_size(b) - total_size;
                if (d < min_diff) { min_diff = d; best = b; }
                if (d == 0) break;
            }
            curr = curr->next;
        }

        if (best) {
            list_remove(&free_list_head, best);
            size_t old_offset = block_get_offset(best);
            if (block_split(best, total_size)) {
                block_header_t* rem = block_next(best);
                block_set_offset(rem, old_offset + total_size); 
                list_add(&free_list_head, rem);
            }
            block_set_busy(best, true);
            return block_to_payload(best);
        }
        if (!create_new_arena(total_size)) return NULL;
    }
}

void mem_free(void* ptr) {
    if (!ptr) return;
    block_header_t* block = payload_to_block(ptr);
    block_set_busy(block, false);

    if (!block_is_last(block)) {
        block_header_t* next = block_next(block);
        if (!block_is_busy(next)) {
            list_remove(&free_list_head, next);
            block_merge(block);
        }
    }
    if (!block_is_first(block)) {
        block_header_t* prev = block_prev(block);
        if (!block_is_busy(prev)) {
            list_remove(&free_list_head, prev);
            block = block_merge(prev);
        }
    }

    if (block_is_first(block) && block_is_last(block)) {
        size_t h_size = ALIGN(sizeof(arena_header_t));
        arena_header_t* arena = (arena_header_t*)((char*)block - h_size);
        if (arena->prev) arena->prev->next = arena->next;
        else arenas_list = arena->next;
        if (arena->next) arena->next->prev = arena->prev;
        sys_free_memory(arena, arena->size);
    } else {
        try_release_pages(block); 
        list_add(&free_list_head, block);
    }
}

void* mem_realloc(void* ptr, size_t size) {
    if (!ptr) return mem_alloc(size);
    if (size == 0) { mem_free(ptr); return NULL; }
    block_header_t* block = payload_to_block(ptr);
    size_t cur_sz = block_get_size(block);
    size_t req_sz = ALIGN(size + sizeof(block_header_t));

    if (req_sz <= cur_sz && req_sz >= (size_t)(cur_sz * REALLOC_THRESHOLD)) return ptr;
    
    if (cur_sz > DEFAULT_ARENA_SIZE && req_sz < DEFAULT_ARENA_SIZE/2) {
        void* n = mem_alloc(size);
        if (n) { memcpy(n, ptr, size); mem_free(ptr); return n; }
    }

    if (req_sz <= cur_sz) {
        if (block_split(block, req_sz)) {
            block_header_t* r = block_next(block);
            block_set_busy(r, true);
            mem_free(block_to_payload(r));
        }
        return ptr;
    }

    block_header_t* nx = block_next(block);
    if (nx && !block_is_busy(nx) && (cur_sz + block_get_size(nx) >= req_sz)) {
        list_remove(&free_list_head, nx);
        block_merge(block);
        if (block_split(block, req_sz)) {
            block_header_t* r = block_next(block);
            block_set_busy(r, true);
            mem_free(block_to_payload(r));
        }
        return ptr;
    }

    void* n = mem_alloc(size);
    if (n) {
        size_t old_d = cur_sz - sizeof(block_header_t);
        memcpy(n, ptr, old_d < size ? old_d : size);
        mem_free(ptr);
    }
    return n;
}

void mem_show() {
    printf("\n=== FINAL ALLOCATOR STATE  ===\n");
    arena_header_t* a = arenas_list;
    if(!a) printf("All memory released.\n");
    while (a) {
        printf("Arena [%p] Size: %zu\n", (void*)a, a->size);
        block_header_t* b = (block_header_t*)((char*)a + ALIGN(sizeof(arena_header_t)));
        while (b) {
            printf("  Block [%s] Size: %-6zu Offset: %-6zu\n", 
                   block_is_busy(b) ? "BUSY" : "FREE", block_get_size(b), block_get_offset(b));
            b = block_next(b);
        }
        a = a->next;
    }
}
