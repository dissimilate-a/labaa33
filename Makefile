# Makefile для проекта наследования описателей
# Компилятор
CXX = g++

# Флаги компиляции
CXXFLAGS = -std=c++11 -Wall -Wextra -O2

# Целевые файлы
TARGET = handle_inheritance_demo
MAIN_OBJ = main.o

# Правило по умолчанию
all: $(TARGET)

# Компиляция основного исполняемого файла
$(TARGET): $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(MAIN_OBJ)

# Компиляция main.cpp
main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c main.cpp

# Очистка
clean:
	rm -f *.o $(TARGET)

# Установка (копирование в системную папку)
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

# Удаление установленного файла
uninstall:
	rm -f /usr/local/bin/$(TARGET)

# Запуск программы
run: $(TARGET)
	./$(TARGET)

# Отладочная сборка
debug: CXXFLAGS += -g -DDEBUG
debug: $(TARGET)

# Сборка с дополнительными предупреждениями
strict: CXXFLAGS += -Werror -pedantic
strict: $(TARGET)

# Показать помощь
help:
	@echo "Доступные команды:"
	@echo "  all      - Собрать проект (по умолчанию)"
	@echo "  clean    - Удалить скомпилированные файлы"
	@echo "  run      - Собрать и запустить программу"
	@echo "  debug    - Собрать с отладочной информацией"
	@echo "  strict   - Собрать с строгими предупреждениями"
	@echo "  install  - Установить в систему"
	@echo "  uninstall- Удалить из системы"
	@echo "  help     - Показать эту справку"

# Файлы для очистки
.PHONY: all clean install uninstall run debug strict help