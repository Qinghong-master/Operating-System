/*
 * 实验4 - 请求页式存储：指令地址序列 → 页访问串 → 多种置换算法统计命中率
 *
 * 指令地址：按实验说明在 [0,319] 上随机生成共 320 条（顺序/前跳/后跳比例隐含在规则中）。
 * 页号：每 10 条指令对应一页，页号 = 地址 / 10，共 32 页。
 * 物理帧数：4～32，对每种帧数统计缺页次数；命中率 = 1 - 缺页率。
 *
 * 教材中 (5)「NUR——Optimal」为笔误：本文件 NUR 采用「时钟 / 二次机会」算法（引用位）。
 *
 * 编译运行：gcc -Wall -O2 -o exp4_paging exp4_paging.c && ./exp4_paging
 * 固定随机序列：./exp4_paging -s 12345
 */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_ADDR 319   /* 虚存指令地址上界 */
#define NUM_INSTR 320  /* 指令条数 */
#define NUM_PAGES 32   /* 32K/1K 且每页 10 条指令 → 32 页 */
#define MIN_FRAMES 4
#define MAX_FRAMES 32

/*
 * 按实验步骤 (1)～(6) 生成地址序列：
 * (1) 随机起点 s；(2) 执行 s；(3) 顺序 s+1；(4) 在 [0,s] 随机 m；(5) 执行 m+1；
 * (6) 在 [m+2,319] 随机新 s；重复直到满 320 条。地址越界时钳制到 [0,319]。
 */
static int gen_sequence(int *seq) {
    int count = 0;
    int s = rand() % (MAX_ADDR + 1);

    while (count < NUM_INSTR) {
        seq[count++] = s;
        if (count >= NUM_INSTR) {
            break;
        }

        int next = s + 1;
        if (next > MAX_ADDR) {
            next = MAX_ADDR;
        }
        seq[count++] = next;
        if (count >= NUM_INSTR) {
            break;
        }

        int m = rand() % (s + 1); /* 此处 s 为本轮 (2) 所用的起点，与实验描述一致 */
        seq[count++] = m;
        if (count >= NUM_INSTR) {
            break;
        }

        int m1 = m + 1;
        if (m1 > MAX_ADDR) {
            m1 = MAX_ADDR;
        }
        seq[count++] = m1;
        if (count >= NUM_INSTR) {
            break;
        }

        int low = m + 2;
        if (low > MAX_ADDR) {
            s = rand() % (MAX_ADDR + 1);
        } else {
            s = low + rand() % (MAX_ADDR - low + 1);
        }
    }
    return count;
}

/* 将指令地址流转为页访问串（页号 0～31） */
static void to_pages(const int *seq, int *page, int n) {
    for (int i = 0; i < n; i++) {
        page[i] = seq[i] / 10;
        if (page[i] >= NUM_PAGES) {
            page[i] = NUM_PAGES - 1;
        }
    }
}

/* FIFO：置换最早进入内存的页（队列顺序） */
static int fifo(const int *ref, int n, int cap) {
    int *mem = (int *)calloc((size_t)cap, sizeof(int));
    int filled = 0;
    int victim = 0; /* 下一轮要挤掉的槽位下标 */
    int faults = 0;

    for (int i = 0; i < n; i++) {
        int p = ref[i];
        int hit = 0;
        for (int j = 0; j < filled; j++) {
            if (mem[j] == p) {
                hit = 1;
                break;
            }
        }
        if (hit) {
            continue;
        }
        faults++;
        if (filled < cap) {
            mem[filled++] = p;
        } else {
            mem[victim] = p;
            victim = (victim + 1) % cap;
        }
    }
    free(mem);
    return faults;
}

/*
 * LRU：最近最久未使用。用逻辑时钟 tick 记录每帧最后一次被访问的“时间”，
 * 缺页时淘汰 last 最小的帧（可换用栈或链表，此处实现简单直观）。
 */
static int lru(const int *ref, int n, int cap) {
    int *mem = (int *)calloc((size_t)cap, sizeof(int));
    int *last = (int *)calloc((size_t)cap, sizeof(int));
    int filled = 0;
    int tick = 0;
    int faults = 0;

    for (int i = 0; i < n; i++) {
        int p = ref[i];
        tick++;
        int idx = -1;
        for (int j = 0; j < filled; j++) {
            if (mem[j] == p) {
                idx = j;
                break;
            }
        }
        if (idx >= 0) {
            last[idx] = tick;
            continue;
        }
        faults++;
        if (filled < cap) {
            mem[filled] = p;
            last[filled] = tick;
            filled++;
        } else {
            int ev = 0;
            for (int j = 1; j < cap; j++) {
                if (last[j] < last[ev]) {
                    ev = j;
                }
            }
            mem[ev] = p;
            last[ev] = tick;
        }
    }
    free(mem);
    free(last);
    return faults;
}

/*
 * OPT：最优置换。缺页时若内存已满，淘汰「下一次访问距离最远」的页；
 * 若某页在后续永不出现，立即淘汰该页（dist 视为无穷大）。
 */
static int opt(const int *ref, int n, int cap) {
    int *mem = (int *)calloc((size_t)cap, sizeof(int));
    int filled = 0;
    int faults = 0;

    for (int i = 0; i < n; i++) {
        int p = ref[i];
        int hit = 0;
        for (int j = 0; j < filled; j++) {
            if (mem[j] == p) {
                hit = 1;
                break;
            }
        }
        if (hit) {
            continue;
        }
        faults++;
        if (filled < cap) {
            mem[filled++] = p;
        } else {
            int ev = -1;
            int best = -1;
            for (int j = 0; j < cap; j++) {
                int dist = INT_MAX;
                for (int k = i + 1; k < n; k++) {
                    if (ref[k] == mem[j]) {
                        dist = k - i;
                        break;
                    }
                }
                if (dist == INT_MAX) {
                    ev = j;
                    break;
                }
                if (dist > best) {
                    best = dist;
                    ev = j;
                }
            }
            if (ev < 0) {
                ev = 0;
            }
            mem[ev] = p;
        }
    }
    free(mem);
    return faults;
}

/* LFU：最不经常使用；缺页且满时淘汰访问次数 freq 最小的帧 */
static int lfu(const int *ref, int n, int cap) {
    int *mem = (int *)calloc((size_t)cap, sizeof(int));
    int *freq = (int *)calloc((size_t)cap, sizeof(int));
    int filled = 0;
    int faults = 0;

    for (int i = 0; i < n; i++) {
        int p = ref[i];
        int idx = -1;
        for (int j = 0; j < filled; j++) {
            if (mem[j] == p) {
                idx = j;
                break;
            }
        }
        if (idx >= 0) {
            freq[idx]++;
            continue;
        }
        faults++;
        if (filled < cap) {
            mem[filled] = p;
            freq[filled] = 1;
            filled++;
        } else {
            int ev = 0;
            for (int j = 1; j < cap; j++) {
                if (freq[j] < freq[ev]) {
                    ev = j;
                }
            }
            mem[ev] = p;
            freq[ev] = 1;
        }
    }
    free(mem);
    free(freq);
    return faults;
}

/*
 * NUR（本实现为 Clock 时钟算法）：每帧维护引用位 rbit。
 * 命中置 rbit=1；缺页且满时，时钟指针扫描：rbit==0 则置换；否则清 0 并后移，给二次机会。
 */
static int nur_clock(const int *ref, int n, int cap) {
    int *mem = (int *)malloc((size_t)cap * sizeof(int));
    int *rbit = (int *)calloc((size_t)cap, sizeof(int));
    int filled = 0;
    int hand = 0;
    int faults = 0;

    for (int i = 0; i < n; i++) {
        int p = ref[i];
        int pos = -1;
        for (int j = 0; j < filled; j++) {
            if (mem[j] == p) {
                pos = j;
                break;
            }
        }
        if (pos >= 0) {
            rbit[pos] = 1;
            continue;
        }
        faults++;
        if (filled < cap) {
            mem[filled] = p;
            rbit[filled] = 1;
            filled++;
        } else {
            for (;;) {
                if (rbit[hand] == 0) {
                    mem[hand] = p;
                    rbit[hand] = 1;
                    hand = (hand + 1) % cap;
                    break;
                }
                rbit[hand] = 0;
                hand = (hand + 1) % cap;
            }
        }
    }
    free(mem);
    free(rbit);
    return faults;
}

static void print_row(int frames, int faults, int n) {
    double miss = (double)faults / (double)n;
    double hit = 1.0 - miss;
    printf("%2d      %6d   %8.4f   %8.4f\n", frames, faults, miss, hit);
}

int main(int argc, char **argv) {
    unsigned seed = (unsigned)time(NULL);
    if (argc > 1 && strcmp(argv[1], "-s") == 0 && argc > 2) {
        seed = (unsigned)strtoul(argv[2], NULL, 10);
    }
    srand(seed);

    int seq[NUM_INSTR];
    int n = gen_sequence(seq);
    if (n != NUM_INSTR) {
        fprintf(stderr, "warning: generated %d instructions (expected %d)\n", n, NUM_INSTR);
    }

    int page[NUM_INSTR];
    to_pages(seq, page, n);

    /* 调试：打印前若干页号 */
    int dump = (argc > 1 && strcmp(argv[1], "-d") == 0);
    if (dump) {
        printf("seed=%u, first 32 page refs: ", seed);
        for (int i = 0; i < 32 && i < n; i++) {
            printf("%d ", page[i]);
        }
        printf("\n");
    }

    printf("Instruction / page reference length: %d\n", n);
    printf("Page reference (first 40): ");
    for (int i = 0; i < 40 && i < n; i++) {
        printf("%d ", page[i]);
    }
    printf("\n\n");

    printf("Frames  PageFaults  MissRate   HitRate\n");
    printf("------  ----------  --------   -------\n");

    for (int f = MIN_FRAMES; f <= MAX_FRAMES; f++) {
        printf("[FIFO] ");
        print_row(f, fifo(page, n, f), n);
    }
    printf("\n");

    for (int f = MIN_FRAMES; f <= MAX_FRAMES; f++) {
        printf("[LRU]  ");
        print_row(f, lru(page, n, f), n);
    }
    printf("\n");

    for (int f = MIN_FRAMES; f <= MAX_FRAMES; f++) {
        printf("[OPT]  ");
        print_row(f, opt(page, n, f), n);
    }
    printf("\n");

    for (int f = MIN_FRAMES; f <= MAX_FRAMES; f++) {
        printf("[LFU]  ");
        print_row(f, lfu(page, n, f), n);
    }
    printf("\n");

    for (int f = MIN_FRAMES; f <= MAX_FRAMES; f++) {
        printf("[NUR]  ");
        print_row(f, nur_clock(page, n, f), n);
    }

    printf("\nRandom seed: %u (reproduce: %s -s %u)\n", seed, argv[0] ? argv[0] : "./exp4_paging", seed);
    return 0;
}
