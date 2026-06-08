/*
 * 模块2: 内存管理模拟器
 * 功能:
 *   1. 动态分区分配 - 首次适应(FF) / 最佳适应(BF)
 *   2. 页面置换 - FIFO / LRU
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* ═══════════════════════════════════════════════════════
 * 第一部分: 动态分区分配
 * ═══════════════════════════════════════════════════════ */

#define MAX_PART 100
#define TOTAL_MEM 1024

typedef struct {
    int start;
    int size;
    int free;           /* 1=空闲, 0=已分配 */
    int pid;            /* 分配的进程ID */
} Partition;

Partition parts[MAX_PART];
int part_count = 0;

void init_memory() {
    part_count = 1;
    parts[0].start = 0;
    parts[0].size = TOTAL_MEM;
    parts[0].free = 1;
    parts[0].pid = -1;
}

void show_memory() {
    printf("\n═══ 当前内存布局 ═══\n");
    printf("总内存: %d\n", TOTAL_MEM);
    printf("%-6s %-8s %-8s %-8s %-6s\n", "分区", "起始", "大小", "状态", "PID");
    printf("──────────────────────────────────\n");
    int used = 0, total_free = 0;
    for (int i = 0; i < part_count; i++) {
        printf("%-6d %-8d %-8d %-8s %-6d\n",
               i, parts[i].start, parts[i].size,
               parts[i].free ? "空闲" : "已分配",
               parts[i].pid);
        if (parts[i].free) total_free += parts[i].size;
        else used += parts[i].size;
    }
    printf("──────────────────────────────────\n");
    printf("已用: %d  空闲: %d  碎片率: %.1f%%\n",
           used, total_free, used > 0 ? 100.0 * (total_free - 
           (total_free > 0 ? total_free : 0)) / TOTAL_MEM : 0);
}

/* 合并相邻空闲分区 */
void merge_free() {
    for (int i = 0; i < part_count - 1; ) {
        if (parts[i].free && parts[i+1].free) {
            parts[i].size += parts[i+1].size;
            for (int j = i+1; j < part_count - 1; j++)
                parts[j] = parts[j+1];
            part_count--;
        } else {
            i++;
        }
    }
}

/* 首次适应分配 */
int first_fit(int pid, int size) {
    for (int i = 0; i < part_count; i++) {
        if (parts[i].free && parts[i].size >= size) {
            /* 分割分区 */
            if (parts[i].size > size) {
                /* 后移分区腾出空间 */
                for (int j = part_count; j > i; j--)
                    parts[j] = parts[j-1];
                part_count++;
                /* 新空闲分区 */
                parts[i+1].start = parts[i].start + size;
                parts[i+1].size = parts[i].size - size;
                parts[i+1].free = 1;
                parts[i+1].pid = -1;
            }
            parts[i].size = size;
            parts[i].free = 0;
            parts[i].pid = pid;
            return 0;
        }
    }
    return -1; /* 分配失败 */
}

/* 最佳适应分配 */
int best_fit(int pid, int size) {
    int best_idx = -1;
    int best_size = INT_MAX;
    for (int i = 0; i < part_count; i++) {
        if (parts[i].free && parts[i].size >= size && parts[i].size < best_size) {
            best_size = parts[i].size;
            best_idx = i;
        }
    }
    if (best_idx == -1) return -1;
    
    if (parts[best_idx].size > size) {
        for (int j = part_count; j > best_idx; j--)
            parts[j] = parts[j-1];
        part_count++;
        parts[best_idx+1].start = parts[best_idx].start + size;
        parts[best_idx+1].size = parts[best_idx].size - size;
        parts[best_idx+1].free = 1;
        parts[best_idx+1].pid = -1;
    }
    parts[best_idx].size = size;
    parts[best_idx].free = 0;
    parts[best_idx].pid = pid;
    return 0;
}

/* 回收分区 */
int deallocate(int pid) {
    for (int i = 0; i < part_count; i++) {
        if (!parts[i].free && parts[i].pid == pid) {
            parts[i].free = 1;
            parts[i].pid = -1;
            merge_free();
            return 0;
        }
    }
    return -1;
}

void partition_menu() {
    init_memory();
    int pid_counter = 1;
    
    while (1) {
        printf("\n┌────── 动态分区分配 ───────┐\n");
        printf("│ 1. 首次适应(FF)分配       │\n");
        printf("│ 2. 最佳适应(BF)分配       │\n");
        printf("│ 3. 回收分区               │\n");
        printf("│ 4. 显示内存布局           │\n");
        printf("│ 5. 自动演示               │\n");
        printf("│ 0. 返回主菜单             │\n");
        printf("└───────────────────────────┘\n");
        printf("请选择: ");
        
        int ch, size, pid;
        scanf("%d", &ch);
        
        switch (ch) {
            case 0: return;
            case 1:
                printf("分配大小: "); scanf("%d", &size);
                if (first_fit(pid_counter, size) == 0) {
                    printf("进程 P%d 分配成功 (FF)\n", pid_counter);
                    pid_counter++;
                } else {
                    printf("分配失败! 内存不足或外碎片过多\n");
                }
                break;
            case 2:
                printf("分配大小: "); scanf("%d", &size);
                if (best_fit(pid_counter, size) == 0) {
                    printf("进程 P%d 分配成功 (BF)\n", pid_counter);
                    pid_counter++;
                } else {
                    printf("分配失败! 内存不足或外碎片过多\n");
                }
                break;
            case 3:
                printf("回收进程PID: "); scanf("%d", &pid);
                if (deallocate(pid) == 0)
                    printf("进程 P%d 已回收\n", pid);
                else
                    printf("未找到进程 P%d\n", pid);
                break;
            case 4: show_memory(); break;
            case 5:
                printf("\n--- 自动演示: 分配序列 ---\n");
                show_memory();
                printf("\n>> P1 申请 300 (FF)\n");
                first_fit(1, 300); show_memory();
                printf("\n>> P2 申请 200 (FF)\n");
                first_fit(2, 200); show_memory();
                printf("\n>> P3 申请 400 (BF)\n");
                best_fit(3, 400); show_memory();
                printf("\n>> P4 申请 150 (BF)\n");
                best_fit(4, 150); show_memory();
                printf("\n>> 回收 P2\n");
                deallocate(2); show_memory();
                printf("\n>> P5 申请 100 (FF)\n");
                first_fit(5, 100); show_memory();
                printf("\n>> P5 申请 100 (BF)\n");
                best_fit(6, 100); show_memory();
                break;
            default: printf("无效选择!\n");
        }
    }
}

/* ═══════════════════════════════════════════════════════
 * 第二部分: 页面置换算法
 * ═══════════════════════════════════════════════════════ */

#define MAX_PAGES 100
#define MAX_FRAMES 20

int ref_string[MAX_PAGES];
int ref_count = 0;
int frames[MAX_FRAMES];
int frame_count = 3;

void input_ref_string() {
    printf("输入页面引用串长度: ");
    scanf("%d", &ref_count);
    printf("输入页面引用串(空格分隔):\n");
    for (int i = 0; i < ref_count; i++)
        scanf("%d", &ref_string[i]);
}

void demo_ref_string() {
    ref_count = 20;
    int demo[] = {7,0,1,2,0,3,0,4,2,3,0,3,2,1,2,0,1,7,0,1};
    memcpy(ref_string, demo, sizeof(demo));
    frame_count = 3;
    printf("[使用演示数据: 引用串长度=%d, 内存帧数=%d]\n", ref_count, frame_count);
    printf("引用串: ");
    for (int i = 0; i < ref_count; i++) printf("%d ", ref_string[i]);
    printf("\n");
}

/* FIFO 页面置换 */
void fifo_page() {
    int faults = 0;
    int next_replace = 0;           /* 下一个被替换的帧 */
    int in_memory[MAX_PAGES] = {0};
    
    /* 初始化帧为空 */
    for (int i = 0; i < frame_count; i++) frames[i] = -1;
    
    printf("\n══════ FIFO 页面置换过程 ══════\n");
    printf("%-6s %-20s %s\n", "引用", "内存帧", "缺页");
    printf("────────────────────────────────────────\n");
    
    for (int i = 0; i < ref_count; i++) {
        int page = ref_string[i];
        
        if (in_memory[page]) {
            /* 页面命中 */
            printf("%-6d ", page);
            for (int f = 0; f < frame_count; f++)
                printf("%-4d", frames[f] == -1 ? 0 : frames[f]);
            printf("  ✓\n");
            continue;
        }
        
        /* 缺页 */
        faults++;
        int old = frames[next_replace];
        if (old != -1) in_memory[old] = 0;
        frames[next_replace] = page;
        in_memory[page] = 1;
        next_replace = (next_replace + 1) % frame_count;
        
        printf("%-6d ", page);
        for (int f = 0; f < frame_count; f++)
            printf("%-4d", frames[f] == -1 ? 0 : frames[f]);
        printf("  ✗ [缺页 %d]\n", faults);
    }
    printf("────────────────────────────────────────\n");
    printf("总缺页次数: %d / %d, 缺页率: %.1f%%\n",
           faults, ref_count, 100.0 * faults / ref_count);
}

/* LRU 页面置换 */
void lru_page() {
    int faults = 0;
    int last_used[MAX_FRAMES];    /* 每帧最近使用时间 */
    
    for (int i = 0; i < frame_count; i++) {
        frames[i] = -1;
        last_used[i] = -1;
    }
    
    printf("\n══════ LRU 页面置换过程 ══════\n");
    printf("%-6s %-20s %s\n", "引用", "内存帧", "缺页");
    printf("────────────────────────────────────────\n");
    
    for (int t = 0; t < ref_count; t++) {
        int page = ref_string[t];
        
        /* 查找页面是否在内存 */
        int found = -1;
        for (int f = 0; f < frame_count; f++) {
            if (frames[f] == page) { found = f; break; }
        }
        
        if (found != -1) {
            /* 命中: 更新最近使用时间 */
            last_used[found] = t;
            printf("%-6d ", page);
            for (int f = 0; f < frame_count; f++)
                printf("%-4d", frames[f] == -1 ? 0 : frames[f]);
            printf("  ✓\n");
            continue;
        }
        
        /* 缺页 */
        faults++;
        int replace = -1;
        /* 先找空帧 */
        for (int f = 0; f < frame_count; f++) {
            if (frames[f] == -1) { replace = f; break; }
        }
        if (replace == -1) {
            /* 找最久未使用的帧 */
            int oldest = t;
            for (int f = 0; f < frame_count; f++) {
                if (last_used[f] < oldest) {
                    oldest = last_used[f];
                    replace = f;
                }
            }
        }
        

        frames[replace] = page;

        last_used[replace] = t;
        
        printf("%-6d ", page);
        for (int f = 0; f < frame_count; f++)
            printf("%-4d", frames[f] == -1 ? 0 : frames[f]);
        printf("  ✗ [缺页 %d]\n", faults);
    }
    printf("────────────────────────────────────────\n");
    printf("总缺页次数: %d / %d, 缺页率: %.1f%%\n",
           faults, ref_count, 100.0 * faults / ref_count);
}

void page_menu() {
    while (1) {
        printf("\n┌─────── 页面置换算法 ───────┐\n");
        printf("│ 1. 输入页面引用串           │\n");
        printf("│ 2. 使用演示数据             │\n");
        printf("│ 3. FIFO 算法               │\n");
        printf("│ 4. LRU 算法                │\n");
        printf("│ 5. 对比 FIFO vs LRU        │\n");
        printf("│ 6. 设置帧数(当前=%d)        │\n", frame_count);
        printf("│ 0. 返回主菜单               │\n");
        printf("└─────────────────────────────┘\n");
        printf("请选择: ");
        
        int ch;
        scanf("%d", &ch);
        
        switch (ch) {
            case 0: return;
            case 1: input_ref_string(); break;
            case 2: demo_ref_string(); break;
            case 3:
                if (ref_count > 0) fifo_page();
                else printf("请先输入数据!\n");
                break;
            case 4:
                if (ref_count > 0) lru_page();
                else printf("请先输入数据!\n");
                break;
            case 5:
                if (ref_count > 0) {
                    fifo_page();
                    lru_page();
                } else printf("请先输入数据!\n");
                break;
            case 6:
                printf("输入帧数: "); scanf("%d", &frame_count);
                if (frame_count < 1) frame_count = 1;
                if (frame_count > MAX_FRAMES) frame_count = MAX_FRAMES;
                break;
            default: printf("无效选择!\n");
        }
    }
}

/* ═══════════════════════════════════════════════════════
 * 主程序
 * ═══════════════════════════════════════════════════════ */

int main() {
    printf("╔═══════════════════════════════════════════╗\n");
    printf("║     内存管理模拟器 v1.0                   ║\n");
    printf("╚═══════════════════════════════════════════╝\n");
    
    while (1) {
        printf("\n┌──────── 主菜单 ────────┐\n");
        printf("│ 1. 动态分区分配         │\n");
        printf("│ 2. 页面置换算法         │\n");
        printf("│ 0. 退出                │\n");
        printf("└────────────────────────┘\n");
        printf("请选择: ");
        
        int ch;
        scanf("%d", &ch);
        
        switch (ch) {
            case 1: partition_menu(); break;
            case 2: page_menu(); break;
            case 0: printf("再见!\n"); exit(0);
            default: printf("无效选择!\n");
        }
    }
    return 0;
}
