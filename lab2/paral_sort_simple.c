#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include "array.h"

int NUM_THRDS = 1;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int N = ARR_SIZE;

struct timespec start, end;

typedef struct{
    volatile int *is_done;
    int left;
    int right;
    int id;           // id потока начиная с нуля
    pthread_mutex_t *lock;
}pair_arr;

void* duo_compare(void *strct_) {
    pair_arr * strct = (pair_arr*)strct_; 
    if (arr[strct->left] > arr[strct->right]) {
        int t = arr[strct->left];
        arr[strct->left] = arr[strct->right];
        arr[strct->right] = t;
    }
    pthread_mutex_lock(strct->lock);  //------------------
    (strct->is_done)[strct->id] = 1;
    pthread_mutex_unlock(strct->lock);//------------------
    return NULL;
}

void print_arr(int *arr, int cnt) {
    for (int i = 0; i < cnt; i++ ){
        printf("%d ",arr[i]);
    }
    printf("\n");
}

void print_d(double res) {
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

    write(STDOUT_FILENO,res_str,i+1);
}

int main(int argc, char *argv[]) {
    
    if (argc == 2) {
        char * enptr = NULL;
        NUM_THRDS = strtol(argv[1],&enptr,10);
    }

    pthread_t *threads__p = calloc(NUM_THRDS, sizeof(pthread_t));
    volatile int *is_done = calloc(NUM_THRDS,sizeof(int));
    pair_arr *pair = malloc(NUM_THRDS*sizeof(pair_arr));
    
    int n_t = 0;                                        //количество потоков - 1
    clock_gettime(CLOCK_MONOTONIC, &start);
    //Размер сливаемых блоков
    for (int p = 1; p < N; p *= 2) {
        // Дистанция сравнения
        for (int k = p; k >= 1; k /= 2) {
            n_t = 0;
            // Начало каждой группы сравнения внутри блока
            for (int j = k % p; j + k < 2 * p; j += 2 * k) {
                // Проход по всем элементам внутри группы
                for (int m = 0; m < k; m++) {
                    // Прыжки по всем блокам в массиве
                    for (int i = 0; i < N; i += 2 * p) {

                        int left = i + j + m;
                        int right = i + j + k + m;
                        pair_arr pair_buf = {is_done, left, right,n_t, &lock};
                        pair[n_t] = pair_buf;
                        
                        if(n_t+1 < NUM_THRDS && n_t+1 <= N/2) {

                            pthread_create(threads__p + n_t, NULL, duo_compare, &pair[n_t]);
                            n_t++;
                        }
                        else if (n_t+1 == NUM_THRDS) {
                            
                            int not_losing_pair = 0;
                            while (!not_losing_pair){
                                for(int b = 0; b <= n_t; b++) {

                                    pthread_mutex_lock(&lock);   //---------------------------------------------
                                    if (threads__p[b] == 0 || is_done[b] == 1) {
                                        if (threads__p[b] != 0) {
                                            pthread_join(threads__p[b], NULL);
                                        }
                                        not_losing_pair = 1;
                                        pair[b] = pair[n_t];
                                        pair[b].id = b;
                                        is_done[b] = 0;
                                        pthread_create(threads__p + b, NULL, duo_compare, &pair[b]);
                                        pthread_mutex_unlock(&lock);
                                        break;
                                    }
                                    pthread_mutex_unlock(&lock);
                                }
                            }
                        }
                    }
                }
            }
            for(int q = 0; q < NUM_THRDS; q++) {
                if (threads__p[q]) {
                    pthread_join(*(threads__p + q), NULL);
                    is_done[q] = 0;
                    threads__p[q] = 0;
                }
            }
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed_ms = (double)(end.tv_sec - start.tv_sec) * 1000.0 + (double)(end.tv_nsec - start.tv_nsec) / 1000000.0;

    //printf("%f\n",elapsed_ms);
    free((void *)is_done);
    free(pair);
    free(threads__p);

    print_d(elapsed_ms);
    return 0;
}
