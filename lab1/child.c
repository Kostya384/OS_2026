#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>

#define BUFSIZE 128
#define FILE_NAME_SIZE 100

void exit_with_msg(char *msg) {
    close(STDOUT_FILENO);
    write(STDERR_FILENO,msg,strlen(msg));
    exit(EXIT_FAILURE);
}

static long long current_num = 0;   // Переменная для сборки многозначного числа
static bool has_digit = false;       // Флаг, собираем ли мы сейчас число
static bool is_first_num = true;    // Флаг, является ли число самым первым (делимым)

int div_from_arr(char *arr, int bytes_count, double *res) {
    for (int i = 0; i < bytes_count; i++) {
        if (isdigit((unsigned char)arr[i])) {
            current_num = current_num * 10 + (arr[i] - '0');
            has_digit = true;
        } 
        else if (isspace((unsigned char)arr[i])) {
            if (has_digit) {
                if (is_first_num) {
                    *res = (int)current_num;
                    is_first_num = false;
                } else {
                    if (current_num == 0) {
                        return -1;
                    }
                    *res /= (int)current_num;
                }
                current_num = 0;
                has_digit = false;
            }
        }
        else {return -1;}
    }    
    return 0;
}

int main(void) {
    char buf[BUFSIZE];

    char file_name[FILE_NAME_SIZE+1];
    int b_read;

    if((b_read = read(STDIN_FILENO,file_name,FILE_NAME_SIZE)) < 0) {
        exit_with_msg("error: failed to read from the STDIN_FILENO\n");
    }
    if (file_name[b_read-1] == '\n') {
        file_name[b_read-1] = '\0';
    }
    else {file_name[b_read] = '\0';}



    double res = 0;
    b_read = 0;
    int code = 0;
    while((b_read = read(STDIN_FILENO,buf,BUFSIZE)) != 0) {
        if (div_from_arr(buf, b_read, &res) == -1) {
            exit_with_msg("error: division failed\n");
        }
        write(STDOUT_FILENO,&code, sizeof(code));
    }

    int fd =  creat(file_name,0600);
    if (fd < 0) {close(fd);exit_with_msg("error: the file cannot be created\n");}

    long res_int = res;
    double res_frac = res - (int)res;
    char res_str[64];

    int i = 0;
    if (res_int == 0) {res_str[i] = '0';i++;}
    while(res_int){
        res_str[i] = (res_int % 10) + '0';
        res_int /= 10;
        i++;
    }
    for(int j = 0; j < i/2; j++) {
        char t = res_str[j];
        res_str[j] = res_str[i-j-1];
        res_str[i-j-1] = t;
    }
    res_str[i] = '.';
    i++;
    for(int j = 0; j < 6; j++) {
        res_frac *= 10;
        res_str[i] = ((int)res_frac % 10) + '0';
        i++;
    }
    res_str[i] = '\n';

    if (write(fd, res_str, i+1) == -1) {
        close(fd);
        exit_with_msg("error: couldn't write the result to a file\n");
    }
    close(fd);
    return 0;
}
