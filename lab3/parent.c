#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "shared.h"

static int wait_for_reply(sem_t *reply) {
    if (sem_wait(reply) == -1) {
        write_system_error("sem_wait");
        return -1;
    }
    return 0;
}

static int send_data(struct shared_buffer *buf, sem_t *request, sem_t *reply, const char *data, size_t length) {
    buf->length = length;
    if (length > 0) {
        memcpy(buf->data, data, length);
    }

    if (sem_post(request) == -1) {
        write_system_error("sem_post");
        return -1;
    }
    if (length == 0) {
        return 0; 
    }
    return wait_for_reply(reply);
}

static int send_input(struct shared_buffer *buf, sem_t *request, sem_t *reply) {
    char input[BUFSIZE];
    bool line_start = true; // В текущей строке ещё нет символов.

    while (1) {
        
        ssize_t count = read(STDIN_FILENO, input, sizeof(input));
        if (count == -1) {
            write_system_error("read");
            return -1;
        }
        if (count == 0) {
            break;
        }

        // read может вернуть часть строки или сразу несколько строк. Ищем
        // пустую строку ('\n' или '\r\n') и передаём только байты до неё.
        // Флаги живут между вызовами read, поэтому граница порций не мешает поиску.
        size_t length = 0;
        for (; length < (size_t)count; length++) {
            char c = input[length];
            if (c == '\n' && line_start) {
                break;
            }
            line_start = c == '\n';
        }
        if (length > 0 && send_data(buf, request, reply, input, length) == -1) {
            return -1;
        }
        if (length < (size_t)count) {
            break;
        }
    }

    // Нулевая длина означает конец ввода.
    return send_data(buf, request, reply, NULL, 0);
}

static int run_child(struct shared_buffer *buf, sem_t *request, sem_t *reply, char *shm_name, char *request_name, char *reply_name) {

    pid_t child = fork();
    if (child == -1) {
        write_system_error("fork");
        return EXIT_FAILURE;
    }
    if (child == 0) {
        char *args[] = {"child", shm_name, request_name, reply_name, NULL};
        execv("./child", args);
        write_system_error("execv ./child");
        _exit(EXIT_FAILURE);
    }

    int result = EXIT_FAILURE;
    if (wait_for_reply(reply) == 0 && send_input(buf, request, reply) == 0) {
        result = EXIT_SUCCESS;
    } else {
        // kill посылает SIGTERM процессу с PID child, чтобы он вышел из ожидания.
        (void)kill(child, SIGTERM);
    }

    int child_status;
    if (waitpid(child, &child_status, 0) == -1) {
        write_system_error("waitpid");
        result = EXIT_FAILURE;
    } else if (result == EXIT_SUCCESS &&
               (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0)) {
        write_error("error: child failed\n");
        result = EXIT_FAILURE;
    }
    return result;
}

static int run_with_semaphores(struct shared_buffer *buf, char *shm_name, char *request_name, char *reply_name) {
    sem_t *request = sem_open(request_name, O_CREAT | O_EXCL, 0600, 0u);
    if (request == SEM_FAILED) {
        write_system_error("sem_open request");
        return EXIT_FAILURE;
    }

    int result = EXIT_FAILURE;

    sem_t *reply = sem_open(reply_name, O_CREAT | O_EXCL, 0600, 0u);
    if (reply == SEM_FAILED) {
        write_system_error("sem_open reply");
    } else {
        result = run_child(buf, request, reply, shm_name, request_name, reply_name);

        sem_close(reply);
        sem_unlink(reply_name);
    }

    sem_close(request);
    sem_unlink(request_name);
    return result;
}

int main(void) {
    char shm_name[80], request_name[80], reply_name[80];
    
    long pid = (long)getpid();

    snprintf(shm_name, sizeof(shm_name), "/lab3_%ld_shm", pid);
    snprintf(request_name, sizeof(request_name), "/lab3_%ld_request", pid);
    snprintf(reply_name, sizeof(reply_name), "/lab3_%ld_reply", pid);

    int fd = shm_open(shm_name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd == -1) {
        write_system_error("shm_open");
        return EXIT_FAILURE;
    }

    int result = EXIT_FAILURE;

    if (ftruncate(fd, sizeof(struct shared_buffer)) == -1) {
        write_system_error("ftruncate");
    } else {
        struct shared_buffer *buf = mmap(NULL, sizeof(*buf), PROT_READ | PROT_WRITE,
                                         MAP_SHARED, fd, 0);
        if (buf == MAP_FAILED) {
            write_system_error("mmap");
        } else {
            result = run_with_semaphores(buf, shm_name, request_name, reply_name);
            munmap(buf, sizeof(*buf));
        }
    }
    close(fd);
    shm_unlink(shm_name);
    return result;
}
