#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>

#define PAGE_SIZE   4096
#define CHILD_NUM   1
#define CHILD_SIZE  (4ULL * 1024 * 1024 * 1024)   
#define NUM_PAGES   (CHILD_SIZE / PAGE_SIZE)

int main() {
    pid_t pid;

    for (int c = 0; c < CHILD_NUM; c++) {
        pid = fork();
        if (pid < 0) {
            perror("fork");
            exit(1);
        }

        /* 子进程 */
        if (pid == 0) {
            printf("Child %d started, PID=%d\n", c, getpid());

            /* 1. mmap 申请匿名内存 */
            char *buf = mmap(NULL, CHILD_SIZE,
                             PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS,
                             -1, 0);
            if (buf == MAP_FAILED) {
                perror("mmap");
                exit(1);
            }

            /* 2. 先标记为 MERGEABLE（关键） */
            if (madvise(buf, CHILD_SIZE, MADV_MERGEABLE) != 0) {
                perror("madvise MADV_MERGEABLE");
            }

            /* 3. 构造一个 4KB 的固定 pattern（所有子进程完全一样） */
            char pattern[PAGE_SIZE];
            memset(pattern, 0xAB, PAGE_SIZE);

            /* 4. 用相同 pattern 填满 256MB（确保每页被真实分配） */
            for (size_t i = 0; i < NUM_PAGES; i++) {
                memcpy(buf + i * PAGE_SIZE, pattern, PAGE_SIZE);
            }

            printf("Child %d finished allocating and filling %lldMB\n", c,
                   CHILD_SIZE / 1024 / 1024);
            printf("PID=%d waiting for KSM...\n", getpid());

            /* 5. 挂起，等待 KSM 扫描 */
            pause();

            /* 理论上不会执行到这里 */
            munmap(buf, CHILD_SIZE);
            exit(0);
        }
    }

    /* 父进程：不申请任何内存，只负责等待 */
    printf("Parent PID=%d, %d children created. No memory allocated.\n",
           getpid(), CHILD_NUM);

    /* 防止父进程退出导致子进程变孤儿 */
    while (1) {
        pause();
    }

    return 0;
}
