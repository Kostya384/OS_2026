#include "contract.h"
#include "input.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
    const char help[] = "1 a b - gcd; 2 x - convert; Ctrl+D - exit\n";
    // write(fd, buf, count): записывает count байт из buf в fd.
    // Возвращает число записанных байт или -1 при ошибке.
    if (write(STDOUT_FILENO, help, sizeof(help) - 1) < 0) {
        return EXIT_FAILURE;
    }

    int command, a, b;
    int status;
    while ((status = read_command(&command, &a, &b)) != 0) {
        if (status == -2) {
            return EXIT_FAILURE;
        }
        if (status == -1 || command == 0) {
            const char msg[] = "Invalid command\n";
            if (write(STDERR_FILENO, msg, sizeof(msg) - 1) < 0) {
                return EXIT_FAILURE;
            }
            continue;
        }

        char buffer[128];
        int len;
        if (command == 1) {
            // Обычный вызов функции из библиотеки, указанной при сборке.
            len = snprintf(buffer, sizeof(buffer), "gcd = %d\n", gcd(a, b));
        } else {
            char *result = convert(a);
            if (result == NULL) {
                return EXIT_FAILURE;
            }

            // snprintf только формирует строку в памяти.
            len = snprintf(buffer, sizeof(buffer), "convert = %s\n", result);
            // Освобождаем строку, выделенную внутри библиотеки.
            free(result);
        }
        if (write(STDOUT_FILENO, buffer, (size_t)len) < 0) {
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
