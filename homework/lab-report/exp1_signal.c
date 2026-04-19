/*
 * 实验1 - 软中断通信
 *
 * 要点：默认 Ctrl-C 会向前台进程组内所有进程发 SIGINT；子进程需 signal(SIGINT, SIG_IGN)，
 *       否则子进程会先被杀死，父进程无法再按题意转发 SIGUSR1/SIGUSR2。
 *       父进程用 sigaction 处理 SIGINT，在处理器里 kill 两子进程；子进程分别
 *       捕捉 SIGUSR1 / SIGUSR2，打印后 _exit；父进程 wait 后打印最后一行。
 *
 * 编译运行：gcc -Wall -o exp1_signal exp1_signal.c && ./exp1_signal
 *          运行后按一次 Ctrl-C。
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t pid1, pid2;

static void handler_p1(int sig) {
    (void)sig;
    const char *s = "Child process p1 is killed by parent!\n";
    ssize_t n = (ssize_t)strlen(s);
    if (write(STDOUT_FILENO, s, (size_t)n) != n) {
        /* 信号处理函数中避免调用非异步信号安全函数，故用 write */
    }
    _exit(0);
}

static void handler_p2(int sig) {
    (void)sig;
    const char *s = "Child process p2 is killed by parent!\n";
    ssize_t n = (ssize_t)strlen(s);
    if (write(STDOUT_FILENO, s, (size_t)n) != n) {
    }
    _exit(0);
}

/* 父进程收到 SIGINT（Ctrl-C）：向两子进程发送用户自定义信号 */
static void handler_parent_int(int sig) {
    (void)sig;
    if (pid1 > 0) {
        kill(pid1, SIGUSR1);
    }
    if (pid2 > 0) {
        kill(pid2, SIGUSR2);
    }
}

/* waitpid 可能被信号中断，errno==EINTR 时重试 */
static void wait_child(pid_t p) {
    int st;
    for (;;) {
        if (waitpid(p, &st, 0) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("waitpid");
            break;
        }
        break;
    }
}

int main(void) {
    struct sigaction sa_int, sa_usr1, sa_usr2;

    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = handler_parent_int;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT");
        return 1;
    }

    memset(&sa_usr1, 0, sizeof(sa_usr1));
    sa_usr1.sa_handler = handler_p1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = 0;

    memset(&sa_usr2, 0, sizeof(sa_usr2));
    sa_usr2.sa_handler = handler_p2;
    sigemptyset(&sa_usr2.sa_mask);
    sa_usr2.sa_flags = 0;

    pid1 = fork();
    if (pid1 < 0) {
        perror("fork");
        return 1;
    }
    if (pid1 == 0) {
        if (signal(SIGINT, SIG_IGN) == SIG_ERR) {
            perror("signal SIGINT ignore");
        }
        if (sigaction(SIGUSR1, &sa_usr1, NULL) == -1) {
            perror("sigaction SIGUSR1");
            _exit(1);
        }
        for (;;) {
            pause(); /* 阻塞直到收到信号 */
        }
    }

    pid2 = fork();
    if (pid2 < 0) {
        perror("fork");
        kill(pid1, SIGUSR1);
        wait_child(pid1);
        return 1;
    }
    if (pid2 == 0) {
        if (signal(SIGINT, SIG_IGN) == SIG_ERR) {
            perror("signal SIGINT ignore");
        }
        if (sigaction(SIGUSR2, &sa_usr2, NULL) == -1) {
            perror("sigaction SIGUSR2");
            _exit(1);
        }
        for (;;) {
            pause();
        }
    }

    wait_child(pid1);
    wait_child(pid2);

    printf("Parent process is killed!\n");
    return 0;
}
