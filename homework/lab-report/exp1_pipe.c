/*
 * 实验1 - 管道通信
 *
 * 要点：pipe 建立无名管道；fork 两次得到 p1、p2；子进程只写、父进程只读，
 *       子进程退出并关闭写端后，父进程 read 返回 0 表示读到 EOF。
 *
 * 编译运行（Linux）：gcc -Wall -o exp1_pipe exp1_pipe.c && ./exp1_pipe
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define BUF_SIZE 256

int main(void) {
    int fd[2]; /* fd[0] 读端，fd[1] 写端 */
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }

    const char *msg1 = "Child process p1 is sending message!\n";
    const char *msg2 = "Child process p2 is sending message!\n";

    /* 子进程 p1：向管道写入第一条报文 */
    pid_t p1 = fork();
    if (p1 < 0) {
        perror("fork p1");
        return 1;
    }
    if (p1 == 0) {
        close(fd[0]); /* 子进程不用读端，避免死锁、占着描述符 */
        ssize_t n = (ssize_t)strlen(msg1);
        if (write(fd[1], msg1, (size_t)n) != n) {
            perror("write p1");
        }
        close(fd[1]); /* 写完关闭写端，便于父进程最终读到 EOF */
        _exit(0);
    }

    /* 子进程 p2：向同一管道写入第二条报文 */
    pid_t p2 = fork();
    if (p2 < 0) {
        perror("fork p2");
        return 1;
    }
    if (p2 == 0) {
        close(fd[0]);
        ssize_t n = (ssize_t)strlen(msg2);
        if (write(fd[1], msg2, (size_t)n) != n) {
            perror("write p2");
        }
        close(fd[1]);
        _exit(0);
    }

    /* 父进程：关闭写端，否则自己 read 会一直阻塞 */
    close(fd[1]);

    /* 从管道读出子进程写入的字节流并打印（可能一次 read 读到多段或分段） */
    char buf[BUF_SIZE];
    ssize_t r;
    while ((r = read(fd[0], buf, sizeof(buf) - 1)) > 0) {
        buf[r] = '\0';
        printf("%s", buf);
    }
    if (r < 0) {
        perror("read");
    }
    close(fd[0]);

    waitpid(p1, NULL, 0);
    waitpid(p2, NULL, 0);
    return 0;
}
