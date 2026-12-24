#include "contract.h"
#include <limits.h>
#include <stdlib.h>

// Наивный алгоритм: проверяем возможные общие делители.
int gcd(int a, int b) {
    int min = a < b ? a : b;

    // НОД не может быть больше меньшего из двух чисел.
    // Первый общий делитель при переборе сверху вниз — наибольший.
    for (int i = min; i > 0; i--) {
        if (a % i == 0 && b % i == 0) {
            return i;
        }
    }
    return 0;
}

// Перевод из десятичной системы в троичную.
char *convert(int x) {
    unsigned int n = x < 0 ? (unsigned int)(-(long long)x) : (unsigned int)x;
    char digits[sizeof(int) * CHAR_BIT + 2];
    int len = 0;

    // Всё как в двоичной системе, но делим на 3.
    do {
        digits[len++] = '0' + n % 3;
        n /= 3;
    } while (n != 0);

    if (x < 0) {
        digits[len++] = '-';
    }

    char *result = malloc((size_t)len + 1);
    if (result == NULL) {
        return NULL;
    }

    for (int i = 0; i < len; i++) {
        result[i] = digits[len - 1 - i];
    }
    result[len] = '\0';

    return result;
}
