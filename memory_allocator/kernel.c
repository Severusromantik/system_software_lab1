#include "kernel.h"
#include <sys/mman.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

void* sys_get_memory(size_t size) {
    void* ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED) return NULL;
    return ptr;
}

void sys_free_memory(void* ptr, size_t size) {
    if (ptr != NULL) munmap(ptr, size);
}

void sys_release_pages(void* ptr, size_t size) {
    if (size < 4096) return;
    
    memset(ptr, 0xAA, size);
    
    madvise(ptr, size, MADV_DONTNEED);
}
