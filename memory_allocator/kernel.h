#ifndef KERNEL_H
#define KERNEL_H

#include <stddef.h>

void* sys_get_memory(size_t size);
void sys_free_memory(void* ptr, size_t size);
void sys_release_pages(void* ptr, size_t size); 

#endif


