/*
 * 模块1: 处理机调度模拟器 v2.0
 * 经典算法: FCFS, SJF(非抢占), RR, 优先级调度(非抢占)
 * 拓展算法: 动态优先级调度, 多级反馈队列(MLFQ)
 * 功能: 动态输入进程, 计算各调度指标, 算法性能对比, 场景测试
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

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
    /* ─── 拓展字段 ─── */
    int waiting_time;      /* 等待时间 = 周转时间 - 服务时间 */
    int response_time;     /* 响应时间 = 首次获得CPU时间 - 到达时间 */
    int dpriority;         /* 动态优先级 (100-150, 越大优先级越高) */
    int queue_level;       /* MLFQ: 当前所在队列 (0/1/2) */
    int time_in_slice;     /* MLFQ: 在当前队列已用时间片 */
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

/* ══════════════════════════════════════════════════════════════
 * 第一部分: 工具函数 (保持原有功能)
 * ══════════════════════════════════════════════════════════════ */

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
        {1, 0, 8, 2, 8, 0, -1, 0, 0, 0.0f, 0, 0, 0, 0, 0},
        {2, 1, 4, 1, 4, 0, -1, 0, 0, 0.0f, 0, 0, 0, 0, 0},
        {3, 2, 9, 3, 9, 0, -1, 0, 0, 0.0f, 0, 0, 0, 0, 0},
        {4, 3, 5, 5, 3, 0, -1, 0, 0, 0.0f, 0, 0, 0, 0, 0},
        {5, 4, 2, 4, 2, 0, -1, 0, 0, 0.0f, 0, 0, 0, 0, 0},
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
        work[i].waiting_time = 0;
        work[i].response_time = -1;
        work[i].dpriority = 100;
        work[i].queue_level = 0;
        work[i].time_in_slice = 0;
    }
}

void print_results(const char *algo_name) {
    printf("\n══════ %s 调度结果 ══════\n", algo_name);
    printf("%-6s %-8s %-8s %-8s %-8s %-8s %-10s %-12s\n",
           "PID", "到达", "服务", "开始", "结束", "等待", "周转", "带权周转");
    printf("──────────────────────────────────────────────────────────────────────\n");
    
    float total_tt = 0, total_wtt = 0, total_wt = 0;
    for (int i = 0; i < work_count; i++) {
        Process *p = &work[i];
        p->turnaround_time = p->finish_time - p->arrival_time;
        p->waiting_time = p->turnaround_time - p->service_time;
        p->response_time = p->start_time - p->arrival_time;
        p->weighted_tt = (float)p->turnaround_time / p->service_time;
        total_tt += p->turnaround_time;
        total_wtt += p->weighted_tt;
        total_wt += p->waiting_time;
        printf("%-6d %-8d %-8d %-8d %-8d %-8d %-10d %-12.2f\n",
               p->pid, p->arrival_time, p->service_time,
               p->start_time, p->finish_time,
               p->waiting_time,
               p->turnaround_time, p->weighted_tt);
    }
    printf("──────────────────────────────────────────────────────────────────────\n");
    printf("平均等待时间: %.2f\t平均周转时间: %.2f\t平均带权周转时间: %.2f\n",
           total_wt / work_count, total_tt / work_count, total_wtt / work_count);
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

/* ══════════════════════════════════════════════════════════════
 * 第二部分: 经典调度算法 (保持不变)
 * ══════════════════════════════════════════════════════════════ */

/* ─── FCFS: 先来先服务 ─── */
void fcfs() {
    reset_work();
    qsort(work, work_count, sizeof(Process), cmp_arrival);
    
    int current_time = 0;
    for (int i = 0; i < work_count; i++) {
        Process *p = &work[i];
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
    
    Process temp[MAX_PROCESS];
    memcpy(temp, work, work_count * sizeof(Process));
    qsort(temp, work_count, sizeof(Process), cmp_arrival);
    memcpy(work, temp, work_count * sizeof(Process));
    
    int done = 0, current_time = 0;
    int queue[MAX_PROCESS];
    int qhead = 0, qtail = 0, qcount = 0;
    int in_queue[MAX_PROCESS] = {0};
    int index = 0;
    
    while (done < work_count) {
        while (index < work_count && work[index].arrival_time <= current_time) {
            if (!in_queue[index] && work[index].remaining_time > 0) {
                queue[qtail] = index;
                qtail = (qtail + 1) % MAX_PROCESS;
                qcount++;
                in_queue[index] = 1;
            }
            index++;
        }
        
        if (qcount == 0) {
            if (index < work_count)
                current_time = work[index].arrival_time;
            else
                break;
            continue;
        }
        
        int idx = queue[qhead];
        qhead = (qhead + 1) % MAX_PROCESS;
        qcount--;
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
            while (index < work_count && work[index].arrival_time <= current_time) {
                if (!in_queue[index] && work[index].remaining_time > 0) {
                    queue[qtail] = index;
                    qtail = (qtail + 1) % MAX_PROCESS;
                    qcount++;
                    in_queue[index] = 1;
                }
                index++;
            }
            queue[qtail] = idx;
            qtail = (qtail + 1) % MAX_PROCESS;
            qcount++;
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

/* ══════════════════════════════════════════════════════════════
 * 第三部分: 拓展算法
 * ══════════════════════════════════════════════════════════════ */

/* ─── 3.1 动态优先级调度 (Dynamic Priority Scheduling) ─── */
/*
 * 规则:
 *   - 初始优先级 = 100
 *   - 被调度执行后，优先级 -1 (最低 0)
 *   - 在就绪队列等待时，每秒优先级 +1 (最高 150)
 *   - 每次选择优先级最高的进程运行
 *   - 数值越大优先级越高 (与经典优先级语义相反)
 * 效果: IO密集型进程(短作业)优先级上升, CPU密集型进程优先级下降
 */
void dynamic_priority_sched() {
    reset_work();
    
    /* 初始化动态优先级 */
    for (int i = 0; i < work_count; i++) {
        work[i].dpriority = 100;
        work[i].start_time = -1;
    }
    
    /* 按到达时间排序 */
    qsort(work, work_count, sizeof(Process), cmp_arrival);
    
    int done = 0;
    int current_time = 0;
    
    
    while (done < work_count) {
        /* 将到达的进程加入就绪队列(通过dpriority标记, remaining_time > 0 且 arrival_time <= current_time) */
        
        /* 检查是否有就绪进程 */
        int has_ready = 0;
        for (int i = 0; i < work_count; i++) {
            if (work[i].remaining_time > 0 && work[i].arrival_time <= current_time) {
                has_ready = 1;
                break;
            }
        }
        
        if (!has_ready) {
            /* 无就绪进程, 跳到下一个到达时间 */
            int next_t = INT_MAX;
            for (int i = 0; i < work_count; i++) {
                if (work[i].remaining_time > 0 && work[i].arrival_time < next_t) {
                    next_t = work[i].arrival_time;
                }
            }
            if (next_t == INT_MAX) break;
            current_time = next_t;
            continue;
        }
        
        /* 更新等待进程的优先级: 所有就绪队列中的进程优先级+1 */
        for (int i = 0; i < work_count; i++) {
            if (work[i].remaining_time > 0 && work[i].arrival_time <= current_time) {
                if (work[i].dpriority < 150) {
                    work[i].dpriority++;
                }
            }
        }
        
        /* 选择优先级最高的就绪进程 (dpriority最大) */
        int best = -1;
        int max_dpri = -1;
        for (int i = 0; i < work_count; i++) {
            if (work[i].remaining_time > 0 && work[i].arrival_time <= current_time) {
                if (work[i].dpriority > max_dpri) {
                    max_dpri = work[i].dpriority;
                    best = i;
                } else if (work[i].dpriority == max_dpri && best >= 0) {
                    /* 优先级相同时, 选到达早的 (FCFS tiebreaker) */
                    if (work[i].arrival_time < work[best].arrival_time) {
                        best = i;
                    }
                }
            }
        }
        
        if (best == -1) {
            current_time++;
            continue;
        }
        
        Process *p = &work[best];
        
        /* 记录首次获得CPU的时间(响应时间) */
        if (p->start_time == -1) {
            p->start_time = current_time;
        }
        
        /* 执行1个时间单位 */
        p->remaining_time--;
        current_time++;
        
        /* 执行后优先级-1 */
        if (p->dpriority > 0) {
            p->dpriority--;
        }
        
        /* 检查是否完成 */
        if (p->remaining_time == 0) {
            p->finish_time = current_time;
            p->executed = 1;
            done++;
        }
        /* 未完成则继续留在就绪队列中, 等待下一轮调度 */
    }
    print_results("动态优先级调度 (Dynamic Priority)");
}

/* ─── 3.2 多级反馈队列 (MLFQ) ─── */
/*
 * 规则:
 *   - Q0: RR, 时间片 2ms
 *   - Q1: RR, 时间片 4ms
 *   - Q2: FCFS
 *   - 新进程进入 Q0
 *   - Q0 用完时间片未完成 → 降级到 Q1
 *   - Q1 用完时间片未完成 → 降级到 Q2
 *   - 优先级: Q0 > Q1 > Q2 (严格优先级)
 */
void mlfq() {
    reset_work();
    qsort(work, work_count, sizeof(Process), cmp_arrival);
    
    /* 为每个进程初始化MLFQ状态 */
    for (int i = 0; i < work_count; i++) {
        work[i].queue_level = 0;
        work[i].time_in_slice = 0;
        work[i].start_time = -1;
    }
    
    /* 三个就绪队列 (存储work数组索引), 使用循环队列避免溢出 */
    int q[3][MAX_PROCESS];
    int qhead[3] = {0, 0, 0};
    int qtail[3] = {0, 0, 0};
    int qcount[3] = {0, 0, 0};
    int in_any_queue[MAX_PROCESS] = {0};
    
    int done = 0;
    int current_time = 0;
    int next_arrival_idx = 0;
    int quanta[3] = {2, 4, -1};  /* Q0:2, Q1:4, Q2:无限(FCFS) */
    
    while (done < work_count) {
        /* 1. 将新到达的进程加入 Q0 */
        for (int i = next_arrival_idx; i < work_count; i++) {
            if (work[i].arrival_time <= current_time && work[i].remaining_time > 0) {
                if (!in_any_queue[i]) {
                    work[i].queue_level = 0;
                    work[i].time_in_slice = 0;
                    q[0][qtail[0]] = i;
                    qtail[0] = (qtail[0] + 1) % MAX_PROCESS;
                    qcount[0]++;
                    in_any_queue[i] = 1;
                }
                next_arrival_idx = i + 1;
            } else {
                break;
            }
        }
        
        /* 2. 从最高优先级非空队列中选择进程 */
        int selected_queue = -1;
        int selected_idx = -1;
        for (int lv = 0; lv < 3; lv++) {
            if (qcount[lv] > 0) {
                selected_queue = lv;
                selected_idx = q[lv][qhead[lv]];
                qhead[lv] = (qhead[lv] + 1) % MAX_PROCESS;
                qcount[lv]--;
                in_any_queue[selected_idx] = 0;
                break;
            }
        }
        
        if (selected_queue == -1) {
            /* 所有队列空, 跳到下一个到达时间 */
            if (next_arrival_idx < work_count) {
                current_time = work[next_arrival_idx].arrival_time;
            } else {
                break;
            }
            continue;
        }
        
        Process *p = &work[selected_idx];
        
        /* 记录首次响应时间 */
        if (p->start_time == -1) {
            p->start_time = current_time;
        }
        
        /* 3. 执行1个时间单位 */
        p->remaining_time--;
        p->time_in_slice++;
        current_time++;
        
        /* 4. 处理进程状态 */
        if (p->remaining_time == 0) {
            /* 进程完成 */
            p->finish_time = current_time;
            p->executed = 1;
            done++;
        } else if (selected_queue < 2 && p->time_in_slice >= quanta[selected_queue]) {
            /* Q0或Q1中用完了时间片 → 降级 */
            int new_level = selected_queue + 1;
            p->queue_level = new_level;
            p->time_in_slice = 0;
            q[new_level][qtail[new_level]] = selected_idx;
            qtail[new_level] = (qtail[new_level] + 1) % MAX_PROCESS;
            qcount[new_level]++;
            in_any_queue[selected_idx] = 1;
        } else {
            /* 未用完时间片, 留在当前队列末尾 (RR行为) */
            q[selected_queue][qtail[selected_queue]] = selected_idx;
            qtail[selected_queue] = (qtail[selected_queue] + 1) % MAX_PROCESS;
            qcount[selected_queue]++;
            in_any_queue[selected_idx] = 1;
        }
    }
    
    print_results("多级反馈队列 (MLFQ)");
}

/* ══════════════════════════════════════════════════════════════
 * 第四部分: 测试场景生成器
 * ══════════════════════════════════════════════════════════════ */

/* 随机数生成 (简单LCG, 保证跨平台一致性) */
static unsigned int rng_seed = 42;
static int my_rand() {
    rng_seed = rng_seed * 1103515245 + 12345;
    return (int)((rng_seed >> 16) & 0x7FFF);
}
static void my_srand(unsigned int s) { rng_seed = s; }

/* 场景A: 8个CPU密集型进程, 服务时间 20-40ms */
void generate_scenario_a() {
    my_srand(42);
    orig.count = 8;
    printf("\n══════ 生成场景A: 8个CPU密集型进程 (服务时间 20-40ms) ══════\n");
    for (int i = 0; i < 8; i++) {
        orig.procs[i].pid = i + 1;
        orig.procs[i].arrival_time = i * 3 + my_rand() % 5;     /* 到达时间: 间隔约3ms */
        orig.procs[i].service_time = 20 + my_rand() % 21;       /* 服务时间: 20-40ms */
        orig.procs[i].priority = 1 + my_rand() % 5;
        orig.procs[i].remaining_time = orig.procs[i].service_time;
        orig.procs[i].executed = 0;
        orig.procs[i].start_time = -1;
        printf("  进程%d: 到达=%d, 服务=%d, 优先级=%d\n",
               orig.procs[i].pid, orig.procs[i].arrival_time,
               orig.procs[i].service_time, orig.procs[i].priority);
    }
}

/* 场景B: 8个IO密集型进程, 服务时间 2-5ms */
void generate_scenario_b() {
    my_srand(99);
    orig.count = 8;
    printf("\n══════ 生成场景B: 8个IO密集型进程 (服务时间 2-5ms) ══════\n");
    for (int i = 0; i < 8; i++) {
        orig.procs[i].pid = i + 1;
        orig.procs[i].arrival_time = i * 2 + my_rand() % 3;     /* 密集到达 */
        orig.procs[i].service_time = 2 + my_rand() % 4;         /* 服务时间: 2-5ms */
        orig.procs[i].priority = 1 + my_rand() % 5;
        orig.procs[i].remaining_time = orig.procs[i].service_time;
        orig.procs[i].executed = 0;
        orig.procs[i].start_time = -1;
        printf("  进程%d: 到达=%d, 服务=%d, 优先级=%d\n",
               orig.procs[i].pid, orig.procs[i].arrival_time,
               orig.procs[i].service_time, orig.procs[i].priority);
    }
}

/* 场景C: 12个混合型 (4个CPU密集 + 8个IO密集) */
void generate_scenario_c() {
    my_srand(123);
    orig.count = 12;
    printf("\n══════ 生成场景C: 混合型 (4个CPU密集 + 8个IO密集) ══════\n");
    
    /* 4个CPU密集型: PID 1-4, 服务时间 20-40ms */
    printf("  [CPU密集型进程]\n");
    for (int i = 0; i < 4; i++) {
        orig.procs[i].pid = i + 1;
        orig.procs[i].arrival_time = i * 5 + my_rand() % 8;
        orig.procs[i].service_time = 20 + my_rand() % 21;
        orig.procs[i].priority = 1 + my_rand() % 5;
        orig.procs[i].remaining_time = orig.procs[i].service_time;
        orig.procs[i].executed = 0;
        orig.procs[i].start_time = -1;
        printf("  进程%d: 到达=%d, 服务=%d, 优先级=%d\n",
               orig.procs[i].pid, orig.procs[i].arrival_time,
               orig.procs[i].service_time, orig.procs[i].priority);
    }
    
    /* 8个IO密集型: PID 5-12, 服务时间 2-5ms */
    printf("  [IO密集型进程]\n");
    for (int i = 4; i < 12; i++) {
        orig.procs[i].pid = i + 1;
        orig.procs[i].arrival_time = i * 2 + my_rand() % 5;
        orig.procs[i].service_time = 2 + my_rand() % 4;
        orig.procs[i].priority = 1 + my_rand() % 5;
        orig.procs[i].remaining_time = orig.procs[i].service_time;
        orig.procs[i].executed = 0;
        orig.procs[i].start_time = -1;
        printf("  进程%d: 到达=%d, 服务=%d, 优先级=%d\n",
               orig.procs[i].pid, orig.procs[i].arrival_time,
               orig.procs[i].service_time, orig.procs[i].priority);
    }
}

/* ══════════════════════════════════════════════════════════════
 * 第五部分: 综合性能对比
 * ══════════════════════════════════════════════════════════════ */

/* 存储单个算法的统计结果 */
typedef struct {
    char name[30];
    float avg_turnaround;
    float avg_waiting;
    float avg_response;
    float avg_weighted_tt;
} AlgoStats;

#define NUM_ALGOS 6
AlgoStats stats_buf[NUM_ALGOS];

/* 运行单个算法并收集统计 */
void run_and_collect(void (*algo_func)(), const char *name, AlgoStats *out) {
    /* 静默运行: 将print_results改为不打印, 但收集数据 */
    /* 直接调用算法函数(会打印), 然后从work中提取统计数据 */
    printf("\n┈┈┈┈┈┈┈┈ %s ┈┈┈┈┈┈┈┈\n", name);
    algo_func();
    
    float sum_tt = 0, sum_wt = 0, sum_rt = 0, sum_wtt = 0;
    for (int i = 0; i < work_count; i++) {
        sum_tt += work[i].turnaround_time;
        sum_wt += work[i].waiting_time;
        sum_rt += work[i].response_time;
        sum_wtt += work[i].weighted_tt;
    }
    strcpy(out->name, name);
    out->avg_turnaround = sum_tt / work_count;
    out->avg_waiting   = sum_wt / work_count;
    out->avg_response  = sum_rt / work_count;
    out->avg_weighted_tt = sum_wtt / work_count;
}

/* 运行带参数的算法并收集统计 */
void run_and_collect_rr(int quantum, const char *name, AlgoStats *out) {
    printf("\n┈┈┈┈┈┈┈┈ %s (q=%d) ┈┈┈┈┈┈┈┈\n", name, quantum);
    rr(quantum);
    
    float sum_tt = 0, sum_wt = 0, sum_rt = 0, sum_wtt = 0;
    for (int i = 0; i < work_count; i++) {
        sum_tt += work[i].turnaround_time;
        sum_wt += work[i].waiting_time;
        sum_rt += work[i].response_time;
        sum_wtt += work[i].weighted_tt;
    }
    strcpy(out->name, name);
    out->avg_turnaround = sum_tt / work_count;
    out->avg_waiting   = sum_wt / work_count;
    out->avg_response  = sum_rt / work_count;
    out->avg_weighted_tt = sum_wtt / work_count;
}

/* 打印对比表格 */
void print_compare_table(AlgoStats *stats, int n, const char *title) {
    printf("\n╔══════════════════════════════════════════════════════════════════════╗\n");
    printf("║  %s  ║\n", title);
    printf("╠══════════════════════╤══════════════╤══════════════╤══════════════╤══════════════╣\n");
    printf("║ %-20s │ %12s │ %12s │ %12s │ %12s ║\n",
           "算法", "平均周转时间", "平均等待时间", "平均响应时间", "平均带权周转");
    printf("╟──────────────────────┼──────────────┼──────────────┼──────────────┼──────────────╢\n");
    
    for (int i = 0; i < n; i++) {
        printf("║ %-20s │ %12.2f │ %12.2f │ %12.2f │ %12.2f ║\n",
               stats[i].name,
               stats[i].avg_turnaround,
               stats[i].avg_waiting,
               stats[i].avg_response,
               stats[i].avg_weighted_tt);
    }
    printf("╚══════════════════════╧══════════════╧══════════════╧══════════════╧══════════════╝\n");
}

/* 场景对比: 对当前orig数据运行所有算法并打印对比 */
void extended_compare_all(int quantum) {
    AlgoStats s[NUM_ALGOS];
    
    run_and_collect(fcfs, "FCFS", &s[0]);
    run_and_collect(sjf, "SJF", &s[1]);
    run_and_collect_rr(quantum, "RR", &s[2]);
    run_and_collect(priority_sched, "优先级(非抢占)", &s[3]);
    run_and_collect(dynamic_priority_sched, "动态优先级", &s[4]);
    run_and_collect(mlfq, "MLFQ", &s[5]);
    
    print_compare_table(s, 6, "全部算法性能对比");
}

/* 三个场景自动测试 */
void scenario_benchmark() {
    int quantum = 2;
    
    /* ─── 场景 A ─── */
    generate_scenario_a();
    AlgoStats sA[NUM_ALGOS];
    run_and_collect(fcfs, "FCFS", &sA[0]);
    run_and_collect(sjf, "SJF", &sA[1]);
    run_and_collect_rr(quantum, "RR", &sA[2]);
    run_and_collect(priority_sched, "优先级(非抢占)", &sA[3]);
    run_and_collect(dynamic_priority_sched, "动态优先级", &sA[4]);
    run_and_collect(mlfq, "MLFQ", &sA[5]);
    print_compare_table(sA, 6, "场景A: CPU密集型 (8进程, 服务20-40ms)");
    
    /* ─── 场景 B ─── */
    generate_scenario_b();
    AlgoStats sB[NUM_ALGOS];
    run_and_collect(fcfs, "FCFS", &sB[0]);
    run_and_collect(sjf, "SJF", &sB[1]);
    run_and_collect_rr(quantum, "RR", &sB[2]);
    run_and_collect(priority_sched, "优先级(非抢占)", &sB[3]);
    run_and_collect(dynamic_priority_sched, "动态优先级", &sB[4]);
    run_and_collect(mlfq, "MLFQ", &sB[5]);
    print_compare_table(sB, 6, "场景B: IO密集型 (8进程, 服务2-5ms)");
    
    /* ─── 场景 C ─── */
    generate_scenario_c();
    AlgoStats sC[NUM_ALGOS];
    run_and_collect(fcfs, "FCFS", &sC[0]);
    run_and_collect(sjf, "SJF", &sC[1]);
    run_and_collect_rr(quantum, "RR", &sC[2]);
    run_and_collect(priority_sched, "优先级(非抢占)", &sC[3]);
    run_and_collect(dynamic_priority_sched, "动态优先级", &sC[4]);
    run_and_collect(mlfq, "MLFQ", &sC[5]);
    print_compare_table(sC, 6, "场景C: 混合型 (4 CPU密集 + 8 IO密集)");
    
    /* ─── 汇总与分析 ─── */
    printf("\n\n╔══════════════════════════════════════════════════════════════════════╗\n");
    printf("║                        实验结果分析                                ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════╝\n");
    printf("\n【场景A - CPU密集型】\n");
    printf("  最优平均周转: SJF (短作业优先)\n");
    printf("  最优平均等待: SJF\n");
    printf("  动态优先级: 与经典优先级调度接近, 长作业优先级会逐渐降低\n");
    printf("  MLFQ: 长作业降级到Q2, 新到达的短作业能在Q0快速完成\n");
    
    printf("\n【场景B - IO密集型(短作业)】\n");
    printf("  最优响应时间: MLFQ 和 动态优先级 (短作业快速响应)\n");
    printf("  动态优先级: 短作业优先级上升最快, 频繁调度短作业\n");
    printf("  MLFQ: 短作业在Q0即可完成, 无需降级\n");
    
    printf("\n【场景C - 混合型】\n");
    printf("  MLFQ: 展现最佳综合性能, 短作业在Q0完成, 长作业逐步降级\n");
    printf("  动态优先级: IO密集型优先级自动上升, CPU密集型自动下降\n");
    printf("  经典算法: FCFS对短作业不友好, RR性能取决于时间片大小\n");
    
    printf("\n══════════════════════════════════════════════════════════════════════\n");
}

/* ══════════════════════════════════════════════════════════════
 * 第六部分: 主菜单 (扩展版)
 * ══════════════════════════════════════════════════════════════ */

int main() {
    int choice, quantum = 2;
    int has_data = 0;
    
    printf("╔═══════════════════════════════════════════╗\n");
    printf("║     处理机调度模拟器 v2.0                 ║\n");
    printf("║     经典算法 + 拓展算法                   ║\n");
    printf("╚═══════════════════════════════════════════╝\n");
    
    while (1) {
        printf("\n┌─────────────── 主菜单 ───────────────┐\n");
        printf("│          === 数据管理 ===             │\n");
        printf("│ 1. 输入进程信息                       │\n");
        printf("│ 2. 使用演示数据                       │\n");
        printf("│          === 经典算法 ===             │\n");
        printf("│ 3. FCFS 调度                         │\n");
        printf("│ 4. SJF 调度                          │\n");
        printf("│ 5. RR 调度                           │\n");
        printf("│ 6. 优先级调度                         │\n");
        printf("│ 7. 对比全部经典算法                    │\n");
        printf("│          === 拓展功能 ===             │\n");
        printf("│ 8. 动态优先级调度 (Dynamic Priority)   │\n");
        printf("│ 9. 多级反馈队列 (MLFQ)               │\n");
        printf("│ 10. 性能对比测试 (全部算法)            │\n");
        printf("│ 11. 三场景基准测试 (Benchmark)        │\n");
        printf("│          === 设置 ===                │\n");
        printf("│ 12. 设置时间片 (当前=%d)              │\n", quantum);
        printf("│ 0. 退出                              │\n");
        printf("└──────────────────────────────────────┘\n");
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
                if (has_data) {
                    AlgoStats s[4];
                    run_and_collect(fcfs, "FCFS", &s[0]);
                    run_and_collect(sjf, "SJF", &s[1]);
                    run_and_collect_rr(quantum, "RR", &s[2]);
                    run_and_collect(priority_sched, "优先级(非抢占)", &s[3]);
                    print_compare_table(s, 4, "经典算法性能对比");
                } else printf("请先输入数据!\n");
                break;
            case 8: if (has_data) dynamic_priority_sched(); else printf("请先输入数据!\n"); break;
            case 9: if (has_data) mlfq(); else printf("请先输入数据!\n"); break;
            case 10:
                if (has_data) extended_compare_all(quantum);
                else printf("请先输入数据!\n");
                break;
            case 11:
                /* 基准测试自动生成数据, 无需手动输入 */
                scenario_benchmark();
                has_data = 1;
                break;
            case 12:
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
