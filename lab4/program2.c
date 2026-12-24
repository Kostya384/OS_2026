#include "input.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(void) {
    const char help[] = "0 - switch; 1 a b - gcd; 2 x - convert; Ctrl+D - exit\n";
    if (write(STDOUT_FILENO, help, sizeof(help) - 1) < 0) {
        return EXIT_FAILURE;
    }

    int library = 1;
    const char *names[] = {"./libfirst.so", "./libsecond.so"};

    // Внешний цикл отвечает за выбор и загрузку библиотеки.
    while (1) {
        // dlopen(path, flags) загружает shared object в текущий процесс.
        // RTLD_NOW — разрешить необходимые символы сразу при загрузке.
        // Возвращает дескриптор (handle) библиотеки или NULL при ошибке.
        void *handle = dlopen(names[library - 1], RTLD_NOW);
        if (handle == NULL) {
            const char *error = dlerror(); // Текст ошибки загрузчика.
            if (error != NULL) {
                ssize_t written = write(STDERR_FILENO, error, strlen(error));
                (void)written; // При выводе ошибки не обрабатываем ошибки вывода.
            }
            return EXIT_FAILURE;
        }

        // dlsym(handle, name) ищет символ в загруженной библиотеке.
        // Возвращает адрес символа (void *) или NULL при ошибке.
        // На POSIX можно привести результат к указателю на функцию.
        int (*gcd_ptr)(int, int) = (int (*)(int, int))dlsym(handle, "gcd");
        char *(*convert_ptr)(int) = (char *(*)(int))dlsym(handle, "convert");

        // Для наших обычных функций достаточно проверить NULL.
        if (gcd_ptr == NULL || convert_ptr == NULL) {
            const char msg[] = "dlsym failed\n";
            ssize_t written = write(STDERR_FILENO, msg, sizeof(msg) - 1);
            (void)written;
            dlclose(handle);
            return EXIT_FAILURE;
        }

        char buffer[128];
        int len = snprintf(buffer, sizeof(buffer), "Library %d: %s\n",
                           library, names[library - 1]);
        if (write(STDOUT_FILENO, buffer, (size_t)len) < 0) {
            dlclose(handle);
            return EXIT_FAILURE;
        }

        // Внутренний цикл выполняет команды текущей библиотеки.
        int command, a, b;
        int status;
        while ((status = read_command(&command, &a, &b)) != 0) {
            if (status == -2) {
                break;
            }
            if (status == -1) {
                const char msg[] = "Invalid command\n";
                if (write(STDERR_FILENO, msg, sizeof(msg) - 1) < 0) {
                    status = -2;
                    break;
                }
                continue;
            }

            // 0 завершает внутренний цикл, но не всю программу.
            if (command == 0) {
                break;
            }
            if (command == 1) {
                len = snprintf(buffer, sizeof(buffer), "gcd = %d\n", gcd_ptr(a, b));
            } else {
                char *result = convert_ptr(a);
                if (result == NULL) {
                    status = -2;
                    break;
                }
                len = snprintf(buffer, sizeof(buffer), "convert = %s\n", result);
                free(result);
            }
            if (write(STDOUT_FILENO, buffer, (size_t)len) < 0) {
                status = -2;
                break;
            }
        }

        // dlclose(handle) освобождает ссылку на библиотеку.
        // Возвращает 0 при успехе, ненулевое значение при ошибке.
        // После закрытия старые указатели на функции больше не используем.
        if (dlclose(handle) != 0) {
            return EXIT_FAILURE;
        }

        if (status <= 0) {
            return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
        }

        // Команда 0: 1 превращается в 2, а 2 — в 1.
        // На следующей итерации получим новые адреса функций.
        library = 3 - library;
    }
}
