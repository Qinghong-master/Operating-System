/*
 * 实验3 - 消息队列：服务器进程
 *
 * 行为：接入已存在的队列（客户 IPC_CREAT）；循环接收类型 1 的消息并打印客户 pid；
 *       再向类型为「客户 pid」的队列发送正文为「本服务器 pid」的回复。
 *       收到 SIGINT/SIGTERM/SIGHUP 时在 cleanup 里 msgctl(IPC_RMID) 删除队列，避免残留 IPC。
 *
 * 编译：gcc -Wall -o exp3_msg_server exp3_msg_server.c
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

#define MSG_KEY 0x12340001
#define MAX_TEXT 256

struct my_msg {
    long mtype;
    char mtext[MAX_TEXT];
};

static int msgqid = -1;

static void cleanup(int sig) {
    (void)sig;
    if (msgqid != -1) {
        if (msgctl(msgqid, IPC_RMID, NULL) == -1) {
            perror("msgctl IPC_RMID");
        }
    }
    _exit(0);
}

int main(void) {
    key_t key = (key_t)MSG_KEY;

    /* 不加 IPC_CREAT：队列须已由客户创建 */
    msgqid = msgget(key, 0);
    if (msgqid == -1) {
        perror("msgget server (请先运行客户进程创建队列)");
        return 1;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = cleanup;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    /* SIGKILL 依法不可捕捉；其余终止类信号用于删队列 */
    const int sigs[] = {SIGINT, SIGTERM, SIGHUP};
    for (size_t i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        if (sigaction(sigs[i], &sa, NULL) == -1) {
            perror("sigaction");
            return 1;
        }
    }

    struct my_msg msg;

    for (;;) {
        /* 只取类型为 1 的消息（客户发来的请求） */
        ssize_t n = msgrcv(msgqid, &msg, sizeof(msg.mtext), 1L, 0);
        if (n == -1) {
            if (errno == EINTR) {
                continue; /* 被信号打断时重试 */
            }
            perror("msgrcv");
            return 1;
        }

        printf("Server receives a message from %s!\n", msg.mtext);

        long client_pid = atol(msg.mtext);
        if (client_pid <= 0) {
            fprintf(stderr, "invalid client pid\n");
            continue;
        }

        /* 回复的类型 = 客户 pid，便于客户 msgrcv 指定该类型接收 */
        msg.mtype = client_pid;
        snprintf(msg.mtext, sizeof(msg.mtext), "%d", (int)getpid());

        if (msgsnd(msgqid, &msg, strlen(msg.mtext) + 1, 0) == -1) {
            perror("msgsnd");
            return 1;
        }
    }
}
