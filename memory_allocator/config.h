#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>

#define ALIGNMENT 32
#define ALIGN(x) (((x) + (ALIGNMENT) - 1) & ~((size_t)(ALIGNMENT) - 1))

#define DEFAULT_ARENA_SIZE (64 * 1024)

#endif

