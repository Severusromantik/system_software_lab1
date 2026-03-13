#include "allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

#define MAX_PTRS 100
#define ITERATIONS 10000

void run_stress_test() {
    printf("\n  Запуск автоматичного стрес-тесту (%d ітерацій)\n", ITERATIONS);
    
    void* ptrs[MAX_PTRS] = {NULL};
    size_t sizes[MAX_PTRS] = {0};
    srand(time(NULL));

    for (int i = 0; i < ITERATIONS; i++) {
        int idx = rand() % MAX_PTRS;

        if (ptrs[idx] == NULL) {
            sizes[idx] = (rand() % 20480) + 16;
            ptrs[idx] = mem_alloc(sizes[idx]);
            
            if (ptrs[idx]) {
                memset(ptrs[idx], (uint8_t)(idx + 1), sizes[idx]);
            }
        } else {
            if (rand() % 100 < 30) {
                size_t old_size = sizes[idx];
                sizes[idx] = (rand() % 30000) + 16;
                void* new_p = mem_realloc(ptrs[idx], sizes[idx]);
                
                if (new_p) {
                    ptrs[idx] = new_p;
                    
                    uint8_t expected = (uint8_t)(idx + 1);
                    uint8_t* data = (uint8_t*)ptrs[idx];
                    size_t check_len = (old_size < sizes[idx]) ? old_size : sizes[idx];
                    
                    for (size_t j = 0; j < check_len; j++) {
                        if (data[j] != expected) {
                            printf("Помилка цілісності на ітерації %d (блок %d)\n", i, idx);
                            exit(1);
                        }
                    }
                    
                    memset(ptrs[idx], expected, sizes[idx]);
                }
            } else {
                
                mem_free(ptrs[idx]);
                ptrs[idx] = NULL;
                sizes[idx] = 0;
            }
        }

        if (i % 2500 == 0) {
            printf("Виконано %d ітерацій... OK\n", i);
        }
    }

    
    for (int i = 0; i < MAX_PTRS; i++) {
        if (ptrs[i]) mem_free(ptrs[i]);
    }
    printf("Стрес-тест завершено успішно!\n");
}

int main() {
    printf(" Тестування алокатора: Фінальний крок (10) \n");

    printf("\n[ТЕСТ 1] Робота зі сторінками пам'яті (madvise)...\n");

    void* large_p = mem_alloc(64 * 1024);
    if (large_p) {
        memset(large_p, 0x11, 64 * 1024);
        printf("Виділено 64 КБ. Зараз при звільненні ядро має отримати сигнал MADV_DONTNEED.\n");
        mem_show();
        
        mem_free(large_p);
        printf("Блок звільнено.\n");
        mem_show();
    }

    printf("\n[ТЕСТ 2] Перевірка логіки 'Великий блок -> Малий'...\n");
    void* p_huge = mem_alloc(512 * 1024); 
    mem_show();
    
    printf("Стискаємо 512 КБ до 100 байт (має відбутися переїзд у дефолтну арену)...\n");
    p_huge = mem_realloc(p_huge, 100);
    mem_show();
    mem_free(p_huge);

    run_stress_test();

    printf("\n Результат перевірки \n");
    mem_show();

    return 0;
}


