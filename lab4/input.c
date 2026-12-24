#include "input.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>

// Переводит очередное число из строки в int.
// strtol работает с памятью, а не читает из stdin.
static int parse_int(char **p, int *value) {
    char *end;
    errno = 0;
    long n = strtol(*p, &end, 10);

    if (end == *p || errno == ERANGE || n < INT_MIN || n > INT_MAX) {
        return 0;
    }
    // Между числами должен быть пробел (или конец строки).
    if (*end != '\0' && !isspace((unsigned char)*end)) {
        return 0;
    }

    *value = (int)n;
    *p = end;
    return 1;
}

int read_command(int *command, int *a, int *b) {
    char line[128];
    size_t len = 0;
    char c;
    ssize_t n;
    int too_long = 0;

    // read(fd, buf, count) читает не более count байт.
    // STDIN_FILENO — дескриптор 0, &c — адрес одного символа.
    // Возвращает число прочитанных байт, 0 при EOF, -1 при ошибке.
    // Читаем до перевода строки, не захватывая следующую команду.
    while ((n = read(STDIN_FILENO, &c, 1)) > 0 && c != '\n') {
        if (len < sizeof(line) - 1) {
            line[len++] = c;
        } else {
            too_long = 1;
        }
    }

    if (n < 0) {
        return -2;
    }
    if (n == 0 && len == 0) {
        return 0;
    }

    line[len] = '\0';
    char *p = line;

    if (too_long || !parse_int(&p, command)) {
        return -1;
    }

    if (*command == 1) {
        if (!parse_int(&p, a) || !parse_int(&p, b) || *a <= 0 || *b <= 0) {
            return -1;
        }
    } else if (*command == 2) {
        if (!parse_int(&p, a)) {
            return -1;
        }
    } else if (*command != 0) {
        return -1;
    }

    // После последнего аргумента допускаются только пробельные символы.
    while (isspace((unsigned char)*p)) {
        p++;
    }
    return *p == '\0' ? 1 : -1;
}
