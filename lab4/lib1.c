#include "contract.h"
#include <limits.h>
#include <stdlib.h>

// Алгоритм Евклида: gcd(a, b) = gcd(b, a % b).
int gcd(int a, int b) {
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}

// Перевод из десятичной системы в двоичную.
char *convert(int x) {
    // long long позволяет безопасно взять модуль даже от INT_MIN.
    unsigned int n = x < 0 ? (unsigned int)(-(long long)x) : (unsigned int)x;
    char digits[sizeof(int) * CHAR_BIT + 2];
    int len = 0;

    // Остатки от деления дают цифры в обратном порядке.
    // do while нужен, чтобы и для нуля получить хотя бы одну цифру.
    do {
        digits[len++] = '0' + n % 2;
        n /= 2;
    } while (n != 0);

    if (x < 0) {
        digits[len++] = '-';
    }

    // malloc выделяет len + 1 байт; последний байт — '\0'.
    // Возвращает адрес выделенной памяти или NULL при ошибке.
    char *result = malloc((size_t)len + 1);
    if (result == NULL) {
        return NULL;
    }

    // Переворачиваем последовательность цифр.
    for (int i = 0; i < len; i++) {
        result[i] = digits[len - 1 - i];
    }
    result[len] = '\0';

    return result;
}
