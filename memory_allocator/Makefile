CC = gcc

# Прапорці компіляції: 
# -Wall -Wextra (попередження), -g (дебаг), -O2 (оптимізація)
CFLAGS = -Wall -Wextra -g -O2

# Назва фінального файлу
TARGET = my_allocator

# Список об'єктних файлів (ті ж назви, що й .c, але з розширенням .o)
OBJ = main.o allocator.o block.o kernel.o list.o

all: $(TARGET)

# Правило для збірки фінальної програми
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)
	@echo "\n>>> Збірка завершена! Запуск через ./$(TARGET) <<<\n"

# Правило для перетворення .c у .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Очищення проекту: видаляє всі тимчасові файли та бінарник
clean:
	rm -f $(OBJ) $(TARGET)
	rm -f allocator_step8 allocator_test manual_test test_allocator tree_allocator stage1_complete allocator_final
	@echo "\n>>> Директорія очищена. <<<\n"

# Правило для повної перезбірки
rebuild: clean all
