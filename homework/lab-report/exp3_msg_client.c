/*
 * 实验3 - 消息队列：客户进程
 *
 * 协议约定（与服务器配套）：
 *   - 公用键 MSG_KEY，客户 msgget(..., IPC_CREAT) 创建队列（须先于服务器或至少先创建队列）。
 *   - 客户发送：mtype = 1，mtext = 客户 pid 字符串（服务器按类型 1 接收）。
 *   - 服务器回复：mtype = 客户 pid，mtext = 服务器 pid；客户用 msgrcv(..., 本进程 pid) 只收自己的回复。
 *
 * 建议：终端1 先运行客户（发送后会阻塞在接收），终端2 再运行服务器。
 *
 * 编译：gcc -Wall -o exp3_msg_client exp3_msg_client.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

#define MSG_KEY 0x12340001 /* 与服务器相同，双方才能打开同一队列 */
#define MAX_TEXT 256

struct my_msg {
    long mtype;           /* 消息类型：正整数，msgrcv 可按类型筛选 */
    char mtext[MAX_TEXT]; /* 正文：本实验传 pid 字符串 */
};

int main(void) {
    key_t key = (key_t)MSG_KEY;
    int msgqid = msgget(key, 0666 | IPC_CREAT);
    if (msgqid == -1) {
        perror("msgget client");
        return 1;
    }

    struct my_msg msg;
    pid_t pid = getpid();

    /* 类型 1：实验规定的“客户发给服务器”的消息类型 */
    msg.mtype = 1L;
    snprintf(msg.mtext, sizeof(msg.mtext), "%d", (int)pid);

    /* msgsnd 第三个参数为 mtext 字节数，不含 mtype */
    if (msgsnd(msgqid, &msg, strlen(msg.mtext) + 1, 0) == -1) {
        perror("msgsnd");
        return 1;
    }

    /* 只接收“类型 == 自己 pid”的消息，避免读到发给其他客户的回复 */
    ssize_t n = msgrcv(msgqid, &msg, sizeof(msg.mtext), (long)pid, 0);
    if (n == -1) {
        perror("msgrcv");
        return 1;
    }

    printf("Client receives a message from %s!\n", msg.mtext);
    return 0;
}
