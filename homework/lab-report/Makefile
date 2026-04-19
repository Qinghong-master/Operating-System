# 操作系统实验：一键编译各题可执行文件（实验 1/3 依赖 Linux fork 与 SysV 消息队列）
# Linux / WSL / macOS（消息队列与 fork 在 mac 上略有差异，实验以 Linux 为准）
CC = gcc
CFLAGS = -Wall -Wextra -O2
PTHREAD = -pthread

all: exp1_pipe exp1_signal exp2_producer_consumer exp3_msg_client exp3_msg_server exp4_paging

exp1_pipe: exp1_pipe.c
	$(CC) $(CFLAGS) -o $@ exp1_pipe.c

exp1_signal: exp1_signal.c
	$(CC) $(CFLAGS) -o $@ exp1_signal.c

exp2_producer_consumer: exp2_producer_consumer.c
	$(CC) $(CFLAGS) $(PTHREAD) -o $@ exp2_producer_consumer.c

exp3_msg_client: exp3_msg_client.c
	$(CC) $(CFLAGS) -o $@ exp3_msg_client.c

exp3_msg_server: exp3_msg_server.c
	$(CC) $(CFLAGS) -o $@ exp3_msg_server.c

exp4_paging: exp4_paging.c
	$(CC) $(CFLAGS) -o $@ exp4_paging.c

clean:
	rm -f exp1_pipe exp1_signal exp2_producer_consumer exp3_msg_client exp3_msg_server exp4_paging

.PHONY: all clean
