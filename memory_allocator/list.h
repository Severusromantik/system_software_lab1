#ifndef LIST_H
#define LIST_H

#include "block.h"

typedef struct free_node {
    struct free_node* next;
    struct free_node* prev;
} free_node_t;

static inline free_node_t* block_to_node(block_header_t* block) {
    return (free_node_t*)block_to_payload(block);
}

static inline block_header_t* node_to_block(free_node_t* node) {
    return payload_to_block((void*)node);
}

void list_add(free_node_t** head, block_header_t* block);
void list_remove(free_node_t** head, block_header_t* block);

#endif
