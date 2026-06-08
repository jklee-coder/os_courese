#define _GNU_SOURCE
/*
 * 模块3: 进程同步问题
 * 使用 pthread + POSIX 信号量实现:
 *   1. 生产者-消费者问题 (多生产者/多消费者)
 *   2. 读者-写者问题 (读者优先 / 写者优先)
 *   3. 哲学家进餐问题 (避免死锁)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

/* ═══════════════════════════════════════════════════════
 * 第一部分: 生产者-消费者问题
 * ═══════════════════════════════════════════════════════ */

#define BUFFER_SIZE 5
#define PRODUCE_COUNT 8
#define CONSUME_COUNT 8

int buffer[BUFFER_SIZE];
int in = 0, out = 0;

sem_t empty, full, mutex;

void *producer_thread(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < PRODUCE_COUNT; i++) {
        int item = id * 100 + i;
        
        sem_wait(&empty);    /* 等待空位 */
        sem_wait(&mutex);    /* 互斥访问缓冲区 */
        
        buffer[in] = item;
        printf("[生产者 %d] 生产 item %3d 放入 buffer[%d]\n", id, item, in);
        in = (in + 1) % BUFFER_SIZE;
        
        sem_post(&mutex);
        sem_post(&full);     /* 增加产品数 */
        
        usleep(100000 + rand() % 300000); /* 模拟生产时间 */
    }
    return NULL;
}

void *consumer_thread(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < CONSUME_COUNT; i++) {
        sem_wait(&full);     /* 等待产品 */
        sem_wait(&mutex);    /* 互斥访问缓冲区 */
        
        int item = buffer[out];
        printf("[消费者 %d] 消费 item %3d 取自 buffer[%d]\n", id, item, out);
        out = (out + 1) % BUFFER_SIZE;
        
        sem_post(&mutex);
        sem_post(&empty);    /* 增加空位 */
        
        usleep(200000 + rand() % 400000); /* 模拟消费时间 */
    }
    return NULL;
}

void run_producer_consumer() {
    int np, nc;
    printf("生产者数量: "); scanf("%d", &np);
    printf("消费者数量: "); scanf("%d", &nc);
    if (np < 1) np = 2;
    if (nc < 1) nc = 2;
    
    printf("\n══════ 生产者-消费者 (%dP/%dC, 缓冲=%d) ══════\n",
           np, nc, BUFFER_SIZE);
    
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);
    sem_init(&mutex, 0, 1);
    
    pthread_t *producers = malloc(np * sizeof(pthread_t));
    pthread_t *consumers = malloc(nc * sizeof(pthread_t));
    int *pids = malloc(np * sizeof(int));
    int *cids = malloc(nc * sizeof(int));
    
    /* 先创建消费者, 再创建生产者 */
    for (int i = 0; i < nc; i++) {
        cids[i] = i + 1;
        pthread_create(&consumers[i], NULL, consumer_thread, &cids[i]);
    }
    for (int i = 0; i < np; i++) {
        pids[i] = i + 1;
        pthread_create(&producers[i], NULL, producer_thread, &pids[i]);
    }
    
    for (int i = 0; i < np; i++) pthread_join(producers[i], NULL);
    for (int i = 0; i < nc; i++) pthread_join(consumers[i], NULL);
    
    printf("\n所有生产者和消费者已完成!\n");
    
    sem_destroy(&empty);
    sem_destroy(&full);
    sem_destroy(&mutex);
    free(producers); free(consumers);
    free(pids); free(cids);
}

/* ═══════════════════════════════════════════════════════
 * 第二部分: 读者-写者问题
 * ═══════════════════════════════════════════════════════ */

int shared_data = 0;           /* 共享数据 */
int read_count = 0;            /* 当前读者数 */
int write_count = 0;           /* 当前等待写者数(写者优先) */

sem_t rw_mutex;                /* 读写互斥 */
sem_t mutex_rc;                /* 保护 read_count */
sem_t mutex_wc;                /* 保护 write_count */
sem_t write_priority;          /* 写者优先信号量 */

void *reader_rp(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < 5; i++) {
        /* 读者优先 */
        sem_wait(&mutex_rc);
        read_count++;
        if (read_count == 1)
            sem_wait(&rw_mutex);   /* 第一个读者锁住写者 */
        sem_post(&mutex_rc);
        
        /* 读操作 */
        printf("[读者 %d] 读取数据: %d\n", id, shared_data);
        
        sem_wait(&mutex_rc);
        read_count--;
        if (read_count == 0)
            sem_post(&rw_mutex);   /* 最后一个读者释放写锁 */
        sem_post(&mutex_rc);
        
        usleep(100000 + rand() % 200000);
    }
    return NULL;
}

void *writer_rp(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < 3; i++) {
        /* 读者优先模式下写者需要等待所有读者 */
        sem_wait(&rw_mutex);
        
        /* 写操作 */
        shared_data++;
        printf("[写者 %d] 写入数据: %d\n", id, shared_data);
        
        sem_post(&rw_mutex);
        usleep(200000 + rand() % 300000);
    }
    return NULL;
}

/* 写者优先: 读者 */
void *reader_wp(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < 5; i++) {
        /* 写者优先: 先检查是否有写者等待 */
        sem_wait(&write_priority);  /* 有写者则阻塞 */
        sem_wait(&mutex_rc);
        read_count++;
        if (read_count == 1)
            sem_wait(&rw_mutex);
        sem_post(&mutex_rc);
        sem_post(&write_priority);
        
        printf("[读者 %d] 读取数据: %d\n", id, shared_data);
        
        sem_wait(&mutex_rc);
        read_count--;
        if (read_count == 0)
            sem_post(&rw_mutex);
        sem_post(&mutex_rc);
        
        usleep(100000 + rand() % 200000);
    }
    return NULL;
}

/* 写者优先: 写者 */
void *writer_wp(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < 3; i++) {
        sem_wait(&mutex_wc);
        write_count++;
        if (write_count == 1)
            sem_wait(&write_priority);  /* 第一个写者阻塞新读者 */
        sem_post(&mutex_wc);
        
        sem_wait(&rw_mutex);
        shared_data++;
        printf("[写者 %d] 写入数据: %d\n", id, shared_data);
        sem_post(&rw_mutex);
        
        sem_wait(&mutex_wc);
        write_count--;
        if (write_count == 0)
            sem_post(&write_priority);  /* 最后一个写者释放读者 */
        sem_post(&mutex_wc);
        
        usleep(200000 + rand() % 300000);
    }
    return NULL;
}

void run_reader_writer() {
    int nr, nw, mode;
    printf("读者数量: "); scanf("%d", &nr);
    printf("写者数量: "); scanf("%d", &nw);
    printf("模式 (0=读者优先, 1=写者优先): "); scanf("%d", &mode);
    if (nr < 1) nr = 3;
    if (nw < 1) nw = 2;
    
    printf("\n══════ 读者-写者 (%s优先, %dR/%dW) ══════\n",
           mode == 0 ? "读者" : "写者", nr, nw);
    
    shared_data = 0;
    read_count = 0;
    write_count = 0;
    
    sem_init(&rw_mutex, 0, 1);
    sem_init(&mutex_rc, 0, 1);
    sem_init(&mutex_wc, 0, 1);
    sem_init(&write_priority, 0, 1);
    
    pthread_t readers[10], writers[10];
    int rids[10], wids[10];
    
    for (int i = 0; i < nr; i++) {
        rids[i] = i + 1;
        pthread_create(&readers[i], NULL,
                       mode == 0 ? reader_rp : reader_wp, &rids[i]);
    }
    for (int i = 0; i < nw; i++) {
        wids[i] = i + 1;
        pthread_create(&writers[i], NULL,
                       mode == 0 ? writer_rp : writer_wp, &wids[i]);
    }
    
    for (int i = 0; i < nr; i++) pthread_join(readers[i], NULL);
    for (int i = 0; i < nw; i++) pthread_join(writers[i], NULL);
    
    printf("\n所有读者和写者已完成! 最终数据: %d\n", shared_data);
    
    sem_destroy(&rw_mutex);
    sem_destroy(&mutex_rc);
    sem_destroy(&mutex_wc);
    sem_destroy(&write_priority);
}

/* ═══════════════════════════════════════════════════════
 * 第三部分: 哲学家进餐问题
 * ═══════════════════════════════════════════════════════ */

#define N 5  /* 哲学家数量 */

pthread_mutex_t chopsticks[N];
sem_t table_limit; /* 最多允许 N-1 个哲学家同时拿筷子 */

void *philosopher(void *arg) {
    int id = *(int *)arg;
    int left = id;
    int right = (id + 1) % N;
    int count = 0;
    int total_meals = 3;  /* 每个哲学家吃3次 */
    
    while (count < total_meals) {
        /* 思考 */
        printf("[哲学家 %d] 思考中...\n", id);
        usleep(100000 + rand() % 500000);
        
        /* 拿筷子 (避免死锁策略: 最多 N-1 个同时进餐) */
        sem_wait(&table_limit);  /* 只有 N-1 个能同时尝试拿筷子 */
        
        /* 按编号顺序拿筷子避免死锁 */
        if (id % 2 == 0) {
            pthread_mutex_lock(&chopsticks[left]);
            printf("[哲学家 %d] 拿起左筷子 %d\n", id, left);
            pthread_mutex_lock(&chopsticks[right]);
            printf("[哲学家 %d] 拿起右筷子 %d\n", id, right);
        } else {
            pthread_mutex_lock(&chopsticks[right]);
            printf("[哲学家 %d] 拿起右筷子 %d\n", id, right);
            pthread_mutex_lock(&chopsticks[left]);
            printf("[哲学家 %d] 拿起左筷子 %d\n", id, left);
        }
        
        /* 进餐 */
        printf("[哲学家 %d] ★ 进餐中... (第%d次)\n", id, count + 1);
        usleep(200000 + rand() % 300000);
        count++;
        
        /* 放筷子 */
        pthread_mutex_unlock(&chopsticks[left]);
        pthread_mutex_unlock(&chopsticks[right]);
        printf("[哲学家 %d] 放下筷子, 继续思考\n", id);
        
        sem_post(&table_limit);
    }
    printf("[哲学家 %d] 已吃完 %d 次, 离开\n", id, count);
    return NULL;
}

void run_dining_philosophers() {
    printf("\n══════ 哲学家进餐 (%d个哲学家, 避免死锁) ══════\n", N);
    printf("死锁避免策略:\n");
    printf("  1. 最多允许 %d 个哲学家同时尝试拿筷子\n", N-1);
    printf("  2. 偶数编号先拿左筷, 奇数编号先拿右筷\n\n");
    
    sem_init(&table_limit, 0, N - 1);
    for (int i = 0; i < N; i++)
        pthread_mutex_init(&chopsticks[i], NULL);
    
    pthread_t phils[N];
    int ids[N];
    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&phils[i], NULL, philosopher, &ids[i]);
    }
    
    for (int i = 0; i < N; i++)
        pthread_join(phils[i], NULL);
    
    printf("\n所有哲学家都已用餐完毕, 没有发生死锁!\n");
    
    for (int i = 0; i < N; i++)
        pthread_mutex_destroy(&chopsticks[i]);
    sem_destroy(&table_limit);
}

/* ═══════════════════════════════════════════════════════
 * 主程序
 * ═══════════════════════════════════════════════════════ */

int main() {
    printf("╔═══════════════════════════════════════════╗\n");
    printf("║     进程同步模拟器 v1.0                   ║\n");
    printf("╚═══════════════════════════════════════════╝\n");
    
    srand(time(NULL));
    
    while (1) {
        printf("\n┌──────── 主菜单 ────────┐\n");
        printf("│ 1. 生产者-消费者        │\n");
        printf("│ 2. 读者-写者            │\n");
        printf("│ 3. 哲学家进餐            │\n");
        printf("│ 0. 退出                │\n");
        printf("└────────────────────────┘\n");
        printf("请选择: ");
        
        int ch;
        scanf("%d", &ch);
        
        switch (ch) {
            case 1: run_producer_consumer(); break;
            case 2: run_reader_writer(); break;
            case 3: run_dining_philosophers(); break;
            case 0: printf("再见!\n"); exit(0);
            default: printf("无效选择!\n");
        }
    }
    return 0;
}
