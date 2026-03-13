#include "list.h"
#include <stddef.h>

void list_add(free_node_t** head, block_header_t* block) {
    free_node_t* node = block_to_node(block);
    node->prev = NULL;
    node->next = *head;

    if (*head != NULL) {
        (*head)->prev = node;
    }
    *head = node;
}

void list_remove(free_node_t** head, block_header_t* block) {
    free_node_t* node = block_to_node(block);

    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        *head = node->next;
    }

    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
    
    node->next = NULL;
    node->prev = NULL;
}

