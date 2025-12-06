#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHUNK_SIZE (7UL * 1024 * 1024 * 1024)  // 每次分配1GB
#define TOTAL_CHUNKS 1024*256  // 总10GB

int main() {
    char *ptr[TOTAL_CHUNKS] = {NULL};
    size_t total_size = 0;

    getchar();
    // 分10次分配，每次1GB
    for (int i = 0; i < TOTAL_CHUNKS; i++) {
        ptr[i] = (char*)malloc(CHUNK_SIZE);
        if (ptr[i] == NULL) {
            printf("分配第 %d 个7GB失败，已分配总大小：%zu GB\n", i+1, total_size);
            break;
        }
        // memset(ptr[i], 0, CHUNK_SIZE);  // 实际写入数据，触发物理内存分配
        total_size += 1;
        printf("已分配第 %d 个1GB，当前总大小：%zu GB\n", i+1, total_size);
    }

    printf("PID: %d，按回车释放内存\n", getpid());
    getchar();

    // 释放所有内存
    for (int i = 0; i < TOTAL_CHUNKS; i++) {
        if (ptr[i] != NULL) {
            free(ptr[i]);
            ptr[i] = NULL;
        }
    }
    printf("内存已全部释放\n");
    getchar();
    return 0;
}