/*
 * 实验2 - 生产者-消费者（有限缓冲区）
 *
 * 同步原语：互斥锁 mutex 保护缓冲区与 count/in/out；
 *           条件变量 not_full：缓冲区满时生产者等待；
 *           条件变量 not_empty：缓冲区空时消费者等待。
 * 注意：判断条件必须用 while，防止虚假唤醒。
 *
 * 编译运行：gcc -Wall -pthread -o exp2_producer_consumer exp2_producer_consumer.c
 *          ./exp2_producer_consumer
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BUFFER_SIZE 10       /* 环形缓冲区槽位数 */
#define NUM_PRODUCERS 2      /* 生产者线程数（可改） */
#define NUM_CONSUMERS 2      /* 消费者线程数（可改） */
#define ITEMS_PER_PRODUCER 20 /* 每个生产者放入的“产品”数量 */

/* 共享缓冲区：in 为生产者下标，out 为消费者下标，count 为当前元素个数 */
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
        int item = (int)(id * 10000 + i); /* 用编号区分不同生产者产生的数据 */

        pthread_mutex_lock(&mutex);
        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex); /* 满则睡，释放 mutex */
        }
        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;
        count++;
        pthread_cond_signal(&not_empty); /* 可能唤醒正在等“非空”的消费者 */
        pthread_mutex_unlock(&mutex);

        printf("Producer %ld produced %d\n", id, item);
        usleep(10000); /* 仅模拟生产耗时，非题意必须 */
    }
    return NULL;
}

static void *consumer(void *arg) {
    long id = (long)arg;
    int consumed = 0;
    /* 总产量可被消费者数整除时，每个消费者平均消费件数 */
    int target = (NUM_PRODUCERS * ITEMS_PER_PRODUCER) / NUM_CONSUMERS;

    while (consumed < target) {
        pthread_mutex_lock(&mutex);
        while (count == 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }
        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        count--;
        pthread_cond_signal(&not_full); /* 可能唤醒正在等“非满”的生产者 */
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
