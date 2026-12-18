#ifndef SHARED_H
#define SHARED_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#define BUFSIZE 128

// Оба процесса видят эту структуру через mmap. Поля заполняет родитель.
struct shared_buffer {
    size_t length;      // Число байт в порции. 0 означает конец ввода.
    char data[BUFSIZE]; // Сырые байты ввода. Длину читаем из length.
};

static inline void write_error(const char *message) {
    // write отправляет strlen(message) байт из message в STDERR_FILENO.
    // Возвращает число записанных байт или -1 с errno. Здесь результат
    // пропускаем, поскольку уже выводим сообщение об ошибке.
    (void)write(STDERR_FILENO, message, strlen(message));
}

static inline void write_system_error(const char *operation) {
    // Запоминаем errno до вывода. strerror лишь превращает код в текст.
    int error = errno;
    write_error(operation);
    write_error(" failed: ");
    write_error(strerror(error));
    write_error("\n");
}

#endif
