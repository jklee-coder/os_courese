/*
 * 模块1: 处理机调度模拟器
 * 实现算法: FCFS(先来先服务), SJF(短作业优先), RR(时间片轮转), 优先级调度
 * 功能: 动态输入进程, 计算各调度指标, 比较算法性能
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_PROCESS 50

typedef struct {
    int pid;
    int arrival_time;
    int service_time;
    int priority;          /* 优先级(数值越小优先级越高) */
    int remaining_time;    /* 剩余服务时间(用于RR) */
    int start_time;
    int finish_time;
    int turnaround_time;   /* 周转时间 */
    float weighted_tt;     /* 带权周转时间 */
    int executed;
} Process;

typedef struct {
    Process procs[MAX_PROCESS];
    int count;
} ProcessList;

/* 全局进程列表(原始数据) */
ProcessList orig;
/* 工作副本 */
Process work[MAX_PROCESS];
int work_count;

/* ─── 工具函数 ─── */

void input_processes() {
    printf("\n══════ 输入进程信息 ══════\n");
    printf("请输入进程数量: ");
    scanf("%d", &orig.count);
    if (orig.count > MAX_PROCESS) orig.count = MAX_PROCESS;
    
    for (int i = 0; i < orig.count; i++) {
        printf("\n--- 进程 %d ---\n", i + 1);
        Process *p = &orig.procs[i];
        p->pid = i + 1;
        printf("到达时间: ");  scanf("%d", &p->arrival_time);
        printf("服务时间: ");  scanf("%d", &p->service_time);
        printf("优先级(越小越高): "); scanf("%d", &p->priority);
        p->remaining_time = p->service_time;
        p->executed = 0;
        p->start_time = -1;
        p->finish_time = 0;
    }
}

void demo_processes() {
    /* 预设演示数据 */
    orig.count = 5;
    Process demo[] = {
        {1, 0, 8, 2, 8, 0, -1, 0, 0, 0.0f},
        {2, 1, 4, 1, 4, 0, -1, 0, 0, 0.0f},
        {3, 2, 9, 3, 9, 0, -1, 0, 0, 0.0f},
        {4, 3, 5, 5, 3, 0, -1, 0, 0, 0.0f},
        {5, 4, 2, 4, 2, 0, -1, 0, 0, 0.0f},
    };
    memcpy(orig.procs, demo, sizeof(demo));
    printf("\n[使用演示数据, 共 %d 个进程]\n", orig.count);
}

void reset_work() {
    work_count = orig.count;
    for (int i = 0; i < orig.count; i++) {
        work[i] = orig.procs[i];
        work[i].remaining_time = work[i].service_time;
        work[i].executed = 0;
        work[i].start_time = -1;
        work[i].finish_time = 0;
        work[i].turnaround_time = 0;
        work[i].weighted_tt = 0.0f;
    }
}

void print_results(const char *algo_name) {
    printf("\n══════ %s 调度结果 ══════\n", algo_name);
    printf("%-6s %-8s %-8s %-8s %-8s %-10s %-12s\n",
           "PID", "到达", "服务", "开始", "结束", "周转", "带权周转");
    printf("──────────────────────────────────────────────────────────\n");
    
    float total_tt = 0, total_wtt = 0;
    for (int i = 0; i < work_count; i++) {
        Process *p = &work[i];
        p->turnaround_time = p->finish_time - p->arrival_time;
        p->weighted_tt = (float)p->turnaround_time / p->service_time;
        total_tt += p->turnaround_time;
        total_wtt += p->weighted_tt;
        printf("%-6d %-8d %-8d %-8d %-8d %-10d %-12.2f\n",
               p->pid, p->arrival_time, p->service_time,
               p->start_time, p->finish_time,
               p->turnaround_time, p->weighted_tt);
    }
    printf("──────────────────────────────────────────────────────────\n");
    printf("平均周转时间: %.2f\t平均带权周转时间: %.2f\n",
           total_tt / work_count, total_wtt / work_count);
}

/* ─── 排序比较函数 ─── */

int cmp_arrival(const void *a, const void *b) {
    return ((Process *)a)->arrival_time - ((Process *)b)->arrival_time;
}

int cmp_service(const void *a, const void *b) {
    return ((Process *)a)->service_time - ((Process *)b)->service_time;
}

int cmp_priority(const void *a, const void *b) {
    return ((Process *)a)->priority - ((Process *)b)->priority;
}

/* ─── FCFS: 先来先服务 ─── */
void fcfs() {
    reset_work();
    qsort(work, work_count, sizeof(Process), cmp_arrival);
    
    int current_time = 0;
    for (int i = 0; i < work_count; i++) {
        Process *p = &work[i];
        /* CPU空闲则跳到进程到达时间 */
        if (current_time < p->arrival_time)
            current_time = p->arrival_time;
        p->start_time = current_time;
        p->finish_time = current_time + p->service_time;
        current_time = p->finish_time;
        p->executed = 1;
    }
    print_results("FCFS (先来先服务)");
}

/* ─── SJF: 短作业优先(非抢占) ─── */
void sjf() {
    reset_work();
    int done = 0, current_time = 0;
    
    while (done < work_count) {
        /* 找到已到达且未执行的最短作业 */
        int shortest = -1;
        int min_service = INT_MAX;
        for (int i = 0; i < work_count; i++) {
            if (!work[i].executed &&
                work[i].arrival_time <= current_time &&
                work[i].service_time < min_service) {
                min_service = work[i].service_time;
                shortest = i;
            }
        }
        if (shortest == -1) {
            /* 无进程就绪, 跳到下一个到达时间 */
            int next_arrival = INT_MAX;
            for (int i = 0; i < work_count; i++) {
                if (!work[i].executed && work[i].arrival_time < next_arrival)
                    next_arrival = work[i].arrival_time;
            }
            current_time = next_arrival;
            continue;
        }
        Process *p = &work[shortest];
        p->start_time = current_time;
        p->finish_time = current_time + p->service_time;
        current_time = p->finish_time;
        p->executed = 1;
        done++;
    }
    print_results("SJF (短作业优先)");
}

/* ─── RR: 时间片轮转 ─── */
void rr(int quantum) {
    reset_work();
    
    /* 按到达时间排序便于处理 */
    Process temp[MAX_PROCESS];
    memcpy(temp, work, work_count * sizeof(Process));
    qsort(temp, work_count, sizeof(Process), cmp_arrival);
    memcpy(work, temp, work_count * sizeof(Process));
    
    int done = 0, current_time = 0;
    int queue[MAX_PROCESS];
    int qhead = 0, qtail = 0;
    int in_queue[MAX_PROCESS] = {0};
    int index = 0; /* 下一个可能到达的进程 */
    
    while (done < work_count) {
        /* 将到达时间<=当前时间的进程入队 */
        while (index < work_count && work[index].arrival_time <= current_time) {
            if (!in_queue[index] && work[index].remaining_time > 0) {
                queue[qtail++] = index;
                in_queue[index] = 1;
            }
            index++;
        }
        
        if (qhead == qtail) {
            /* 队列空, 跳到下一个到达时间 */
            if (index < work_count)
                current_time = work[index].arrival_time;
            else
                break;
            continue;
        }
        
        int idx = queue[qhead++];
        in_queue[idx] = 0;
        Process *p = &work[idx];
        
        if (p->start_time == -1) p->start_time = current_time;
        
        if (p->remaining_time <= quantum) {
            current_time += p->remaining_time;
            p->remaining_time = 0;
            p->finish_time = current_time;
            p->executed = 1;
            done++;
        } else {
            current_time += quantum;
            p->remaining_time -= quantum;
            /* 入队前先检查是否有新进程到达 */
            while (index < work_count && work[index].arrival_time <= current_time) {
                if (!in_queue[index] && work[index].remaining_time > 0) {
                    queue[qtail++] = index;
                    in_queue[index] = 1;
                }
                index++;
            }
            queue[qtail++] = idx;
            in_queue[idx] = 1;
        }
    }
    print_results("RR (时间片轮转)");
}

/* ─── 优先级调度(非抢占) ─── */
void priority_sched() {
    reset_work();
    int done = 0, current_time = 0;
    
    while (done < work_count) {
        int best = -1;
        int min_priority = INT_MAX;
        for (int i = 0; i < work_count; i++) {
            if (!work[i].executed &&
                work[i].arrival_time <= current_time &&
                work[i].priority < min_priority) {
                min_priority = work[i].priority;
                best = i;
            }
        }
        if (best == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < work_count; i++) {
                if (!work[i].executed && work[i].arrival_time < next_arrival)
                    next_arrival = work[i].arrival_time;
            }
            current_time = next_arrival;
            continue;
        }
        Process *p = &work[best];
        p->start_time = current_time;
        p->finish_time = current_time + p->service_time;
        current_time = p->finish_time;
        p->executed = 1;
        done++;
    }
    print_results("优先级调度(非抢占)");
}

/* ─── 算法对比 ─── */
typedef struct {
    char name[30];
    float avg_turnaround;
    float avg_weighted_tt;
} CompareResult;

CompareResult results[4];

void compare_all(int quantum) {
    printf("\n\n╔═══════════════════════════════════════════════════════╗\n");
    printf("║              调度算法综合对比                         ║\n");
    printf("╚═══════════════════════════════════════════════════════╝\n");
    
    for (int algo = 0; algo < 4; algo++) {
        switch (algo) {
            case 0: fcfs();  strcpy(results[0].name, "FCFS"); break;
            case 1: sjf();   strcpy(results[1].name, "SJF"); break;
            case 2: rr(quantum); strcpy(results[2].name, "RR"); break;
            case 3: priority_sched(); strcpy(results[3].name, "优先级"); break;
        }
        
        float tt = 0, wtt = 0;
        for (int i = 0; i < work_count; i++) {
            tt += work[i].turnaround_time;
            wtt += work[i].weighted_tt;
        }
        results[algo].avg_turnaround = tt / work_count;
        results[algo].avg_weighted_tt = wtt / work_count;
    }
    
    printf("\n╔══════════════════════════════════════════════════╗\n");
    printf("║              算法性能对比表                       ║\n");
    printf("╠══════════════════╤══════════════╤════════════════╣\n");
    printf("║ %-16s │ %12s │ %14s ║\n", "算法", "平均周转时间", "平均带权周转");
    printf("╟──────────────────┼──────────────┼────────────────╢\n");
    for (int i = 0; i < 4; i++) {
        printf("║ %-16s │ %12.2f │ %14.2f ║\n",
               results[i].name,
               results[i].avg_turnaround,
               results[i].avg_weighted_tt);
    }
    printf("╚══════════════════╧══════════════════╧════════════════╝\n");
}

/* ─── 主菜单 ─── */
int main() {
    int choice, quantum = 2;
    int has_data = 0;
    
    printf("╔═══════════════════════════════════════════╗\n");
    printf("║     处理机调度模拟器 v1.0                 ║\n");
    printf("╚═══════════════════════════════════════════╝\n");
    
    while (1) {
        printf("\n┌──────── 主菜单 ────────┐\n");
        printf("│ 1. 输入进程信息         │\n");
        printf("│ 2. 使用演示数据         │\n");
        printf("│ 3. FCFS 调度           │\n");
        printf("│ 4. SJF 调度            │\n");
        printf("│ 5. RR 调度             │\n");
        printf("│ 6. 优先级调度           │\n");
        printf("│ 7. 对比全部算法         │\n");
        printf("│ 8. 设置时间片(当前=%d)  │\n", quantum);
        printf("│ 0. 退出                │\n");
        printf("└────────────────────────┘\n");
        printf("请选择: ");
        scanf("%d", &choice);
        
        switch (choice) {
            case 1: input_processes(); has_data = 1; break;
            case 2: demo_processes();  has_data = 1; break;
            case 3: if (has_data) fcfs(); else printf("请先输入数据!\n"); break;
            case 4: if (has_data) sjf(); else printf("请先输入数据!\n"); break;
            case 5:
                if (has_data) rr(quantum);
                else printf("请先输入数据!\n");
                break;
            case 6: if (has_data) priority_sched(); else printf("请先输入数据!\n"); break;
            case 7:
                if (has_data) compare_all(quantum);
                else printf("请先输入数据!\n");
                break;
            case 8:
                printf("请输入新时间片大小: ");
                scanf("%d", &quantum);
                if (quantum < 1) quantum = 1;
                break;
            case 0:
                printf("再见!\n");
                exit(0);
            default:
                printf("无效选择!\n");
        }
    }
    return 0;
}
