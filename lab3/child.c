// Открывает объявления POSIX-функций в системных заголовках.
#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <fcntl.h>
#include <limits.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include "shared.h"

#define OUTPUT_FILE "output.txt"

static int current_num = 0;        // Уже прочитанные цифры текущего числа.
static bool has_digit = false;     // Прочитана хотя бы одна цифра текущего числа.
static bool is_first_num = true;   // Первое число будет делимым, остальные — делителями.


static int finish_number(double *res) {
    if (!has_digit) {
        return 0;
    }
    if (is_first_num) {
        *res = current_num;
        is_first_num = false;
    } else {
        if (current_num == 0) {
            write_error("error: division by zero\n");
            return -1;
        }
        *res /= current_num;
    }
    current_num = 0;
    has_digit = false;
    return 0;
}

static int div_from_arr(const char *arr, size_t bytes_count, double *res) {
    for (size_t i = 0; i < bytes_count; i++) {
        unsigned char c = (unsigned char)arr[i];
        if (isdigit(c)) {
            int digit = c - '0';
            // Проверяем, поместится ли current_num * 10 + digit в int.
            if (current_num > (INT_MAX - digit) / 10) {
                write_error("error: number is too large\n");
                return -1;
            }
            current_num = current_num * 10 + digit;
            has_digit = true;
        } else if (isspace(c)) {
            if (finish_number(res) == -1) {
                return -1;
            }
        } else {
            write_error("error: invalid character in input\n");
            return -1;
        }
    }
    return 0;
}

static int write_result(double res) {
    int res_int = (int)res;
    double res_frac = res - res_int;
    char res_str[64];
    
    int length = snprintf(res_str, sizeof(res_str), "%d.", res_int);
    if (length < 0 || (size_t)length > sizeof(res_str) - 7) {
        write_error("error: could not format result\n");
        return -1;
    }
    for (int i = 0; i < 6; i++) {
        res_frac *= 10;
        res_str[length++] = (char)('0' + (int)res_frac % 10);
    }
    res_str[length++] = '\n';

    int fd = open(OUTPUT_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd == -1) {
        write_system_error(OUTPUT_FILE);
        return -1;
    }

    ssize_t count = write(fd, res_str, (size_t)length);
    if (count == -1) {
        write_system_error("write result");
    } else if (count != length) {
        write_error("error: could not write result\n");
    }
    
    close(fd);
    return count == length ? 0 : -1;
}

static int send_reply(sem_t *reply) {
    if (sem_post(reply) == -1) {
        write_system_error("sem_post");
        return -1;
    }
    return 0;
}

static int process_input(const struct shared_buffer *buf, sem_t *request, sem_t *reply) {
    // Первый ответ сообщает родителю, что все объекты открыты.
    if (send_reply(reply) == -1) {
        return -1;
    }

    double res = 0;
    while (sem_wait(request) == 0) {
        if (buf->length == 0) {
            // Маркер конца ввода. Учитываем число без завершающего пробела,
            // записываем результат и возвращаем статус через завершение процесса.
            if (finish_number(&res) == -1) {
                return -1;
            }
            return write_result(res);
        }
        if (buf->length > sizeof(buf->data)) {
            write_error("error: invalid buffer length\n");
            return -1;
        }
        // Родитель сможет перезаписать буфер только после нашего подтверждения.
        if (div_from_arr(buf->data, buf->length, &res) == -1 || send_reply(reply) == -1) {
            return -1;
        }
    }
    write_system_error("sem_wait");
    return -1;
}

static int run_with_semaphores(const struct shared_buffer *buf,
                               const char *request_name, const char *reply_name) {
    sem_t *request = sem_open(request_name, 0);
    if (request == SEM_FAILED) {
        write_system_error("sem_open request");
        return EXIT_FAILURE;
    }

    int result = EXIT_FAILURE;
    // Точно так же открываем семафор подтверждения по имени reply_name.
    // Результат — sem_t * при успехе или SEM_FAILED с errno.
    sem_t *reply = sem_open(reply_name, 0);
    if (reply == SEM_FAILED) {
        write_system_error("sem_open reply");
    } else {
        if (process_input(buf, request, reply) == 0) {
            result = EXIT_SUCCESS;
        }
        sem_close(reply);
    }
    sem_close(request);
    return result;
}

int main(int argc, char *argv[]) {
    // argv[0] — имя программы. Остальные три аргумента — имена памяти и семафоров.
    if (argc != 4) {
        write_error("usage: child shm_name request_name reply_name\n");
        return EXIT_FAILURE;
    }

    int fd = shm_open(argv[1], O_RDONLY, 0);
    if (fd == -1) {
        write_system_error("shm_open");
        return EXIT_FAILURE;
    }
    int result = EXIT_FAILURE;
    struct shared_buffer *buf = mmap(NULL, sizeof(*buf), PROT_READ, MAP_SHARED, fd, 0);
    if (buf == MAP_FAILED) {
        write_system_error("mmap");
    } else {
        result = run_with_semaphores(buf, argv[2], argv[3]);
        munmap(buf, sizeof(*buf));
    }
    close(fd);
    return result;
}
