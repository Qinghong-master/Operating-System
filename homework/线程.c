/*
 * 实验2 - 生产者-消费者（有限缓冲区）
 * 与 lab-report/exp2_producer_consumer.c 逻辑一致，便于单文件提交或查看。
 *
 * 同步：mutex 保护共享缓冲区；not_full / not_empty 实现阻塞与唤醒。
 * 编译运行：gcc -Wall -pthread -o 线程 线程.c && ./线程
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BUFFER_SIZE 10
#define NUM_PRODUCERS 2
#define NUM_CONSUMERS 2
#define ITEMS_PER_PRODUCER 20

static int buffer[BUFFER_SIZE];
static int count = 0;
static int in = 0;
static int out = 0;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

static void *producer(void *arg) {
    long id = (long)arg;
    for (int i = 0; i < ITEMS_PER_PRODUCER; i++) {
        int item = (int)(id * 10000 + i);

        pthread_mutex_lock(&mutex);
        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }
        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;
        count++;
        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);

        printf("Producer %ld produced %d\n", id, item);
        usleep(10000);
    }
    return NULL;
}

static void *consumer(void *arg) {
    long id = (long)arg;
    int consumed = 0;
    int target = (NUM_PRODUCERS * ITEMS_PER_PRODUCER) / NUM_CONSUMERS;

    while (consumed < target) {
        pthread_mutex_lock(&mutex);
        while (count == 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }
        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        count--;
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);

        printf("Consumer %ld consumed %d\n", id, item);
        consumed++;
        usleep(15000);
    }
    return NULL;
}

int main(void) {
    pthread_t prod[NUM_PRODUCERS];
    pthread_t cons[NUM_CONSUMERS];

    for (long i = 0; i < NUM_PRODUCERS; i++) {
        if (pthread_create(&prod[i], NULL, producer, (void *)(i + 1)) != 0) {
            perror("pthread_create producer");
            return 1;
        }
    }
    for (long i = 0; i < NUM_CONSUMERS; i++) {
        if (pthread_create(&cons[i], NULL, consumer, (void *)(i + 1)) != 0) {
            perror("pthread_create consumer");
            return 1;
        }
    }

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(prod[i], NULL);
    }
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(cons[i], NULL);
    }

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_empty);
    pthread_cond_destroy(&not_full);
    printf("All threads finished.\n");
    return 0;
}
