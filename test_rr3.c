#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_PROCESS 50

typedef struct {
    int pid, arrival_time, service_time, priority;
    int remaining_time, start_time, finish_time, turnaround_time;
    float weighted_tt;
    int executed, waiting_time, response_time;
    int dpriority, queue_level, time_in_slice;
} Process;

Process work[50];
int work_count;

// Copy the EXACT reset_work from scheduler_extended.c
Process orig_procs[50];
int orig_count;

void reset_work() {
    work_count = orig_count;
    for (int i = 0; i < orig_count; i++) {
        work[i] = orig_procs[i];
        work[i].remaining_time = work[i].service_time;
        work[i].executed = 0;
        work[i].start_time = -1;
        work[i].finish_time = 0;
        work[i].turnaround_time = 0;
        work[i].weighted_tt = 0.0f;
    }
}

int cmp_arrival(const void *a, const void *b) {
    return ((Process *)a)->arrival_time - ((Process *)b)->arrival_time;
}

// Copy the EXACT rr function from scheduler_extended.c (with circular queue fix)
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
    
    printf("RR done=%d time=%d\n", done, current_time);
    for (int i = 0; i < work_count; i++) {
        printf("P%d: arr=%d svc=%d start=%d finish=%d rem=%d\n",
               work[i].pid, work[i].arrival_time, work[i].service_time,
               work[i].start_time, work[i].finish_time, work[i].remaining_time);
    }
}

int main() {
    // Same data as scenario A
    orig_count = 8;
    Process src[8] = {
        {1, 1, 22, 5}, {2, 4, 37, 4}, {3, 8, 39, 1}, {4, 9, 28, 5},
        {5, 16, 20, 4}, {6, 17, 26, 4}, {7, 19, 20, 1}, {8, 24, 34, 5}
    };
    memcpy(orig_procs, src, sizeof(src));
    
    rr(2);
    return 0;
}
