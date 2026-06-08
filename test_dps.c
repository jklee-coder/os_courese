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

Process orig_procs[50];
Process work[50];
int work_count = 8;

void reset() {
    Process src[8] = {
        {1, 1, 22, 5}, {2, 4, 37, 4}, {3, 8, 39, 1}, {4, 9, 28, 5},
        {5, 16, 20, 4}, {6, 17, 26, 4}, {7, 19, 20, 1}, {8, 24, 34, 5}
    };
    for (int i = 0; i < 8; i++) {
        work[i] = src[i];
        work[i].remaining_time = work[i].service_time;
        work[i].executed = 0;
        work[i].start_time = -1;
        work[i].finish_time = 0;
        work[i].turnaround_time = 0;
        work[i].weighted_tt = 0;
        work[i].waiting_time = 0;
        work[i].response_time = -1;
        work[i].dpriority = 100;
        work[i].queue_level = 0;
        work[i].time_in_slice = 0;
    }
}

int cmp_arrival(const void *a, const void *b) {
    return ((Process *)a)->arrival_time - ((Process *)b)->arrival_time;
}

int main() {
    reset();
    qsort(work, work_count, sizeof(Process), cmp_arrival);
    
    int done = 0, current_time = 0;
    int iterations = 0;
    
    printf("Starting simulation. Total service: ");
    int total = 0; for (int i=0;i<8;i++) total+=work[i].service_time;
    printf("%d\n", total);
    
    while (done < work_count) {
        iterations++;
        if (iterations > 500) {
            printf("TOO MANY ITERATIONS! done=%d\n", done);
            for (int i=0;i<8;i++) 
                printf("  P%d: rem=%d dpri=%d arr=%d\n", 
                       work[i].pid, work[i].remaining_time, work[i].dpriority, work[i].arrival_time);
            return 1;
        }
        
        int has_ready = 0;
        for (int i = 0; i < work_count; i++) {
            if (work[i].remaining_time > 0 && work[i].arrival_time <= current_time) {
                has_ready = 1; break;
            }
        }
        
        if (!has_ready) {
            int next_t = INT_MAX;
            for (int i = 0; i < work_count; i++) {
                if (work[i].remaining_time > 0 && work[i].arrival_time < next_t)
                    next_t = work[i].arrival_time;
            }
            if (next_t == INT_MAX) break;
            current_time = next_t;
            continue;
        }
        
        for (int i = 0; i < work_count; i++) {
            if (work[i].remaining_time > 0 && work[i].arrival_time <= current_time) {
                if (work[i].dpriority < 150) work[i].dpriority++;
            }
        }
        
        int best = -1, max_dpri = -1;
        for (int i = 0; i < work_count; i++) {
            if (work[i].remaining_time > 0 && work[i].arrival_time <= current_time) {
                if (work[i].dpriority > max_dpri) {
                    max_dpri = work[i].dpriority;
                    best = i;
                } else if (work[i].dpriority == max_dpri && best >= 0) {
                    if (work[i].arrival_time < work[best].arrival_time)
                        best = i;
                }
            }
        }
        
        if (best == -1) { current_time++; continue; }
        
        Process *p = &work[best];
        if (p->start_time == -1) p->start_time = current_time;
        p->remaining_time--;
        current_time++;
        if (p->dpriority > 0) p->dpriority--;
        
        if (p->remaining_time == 0) {
            p->finish_time = current_time;
            p->executed = 1;
            done++;
            printf("t=%d: P%d done! (remaining done: %d)\n", current_time, p->pid, work_count-done);
        }
    }
    
    printf("\nCompleted in %d iterations, current_time=%d\n", iterations, current_time);
    for (int i = 0; i < 8; i++) {
        printf("P%d: arr=%d svc=%d start=%d finish=%d tt=%d\n",
               work[i].pid, work[i].arrival_time, work[i].service_time,
               work[i].start_time, work[i].finish_time,
               work[i].finish_time - work[i].arrival_time);
    }
    return 0;
}
