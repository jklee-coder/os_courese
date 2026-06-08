# Makefile for OS Coursework
# 操作系统课程设计 - 构建文件

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
LDFLAGS = -pthread

# 目标文件
TARGETS = scheduler scheduler_extended memory sync filesystem run_benchmark

# 源码文件
SRCS = scheduler.c scheduler_extended.c memory.c sync.c filesystem.c run_benchmark.c

.PHONY: all clean run-scheduler run-scheduler-ext run-memory run-sync run-filesystem test help

all: $(TARGETS)

scheduler: scheduler.c
	$(CC) $(CFLAGS) -o $@ $<

scheduler_extended: scheduler_extended.c
	$(CC) $(CFLAGS) -o $@ $<

memory: memory.c
	$(CC) $(CFLAGS) -o $@ $<

sync: sync.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

filesystem: filesystem.c
	$(CC) $(CFLAGS) -o $@ $<

run_benchmark: run_benchmark.c
	$(CC) $(CFLAGS) -o $@ $<

# 便捷运行目标
run-scheduler: scheduler
	@echo "启动调度器 v1.0..."
	./scheduler

run-scheduler-ext: scheduler_extended
	@echo "启动调度器 v2.0（扩展版）..."
	./scheduler_extended

run-memory: memory
	@echo "启动内存管理..."
	./memory

run-sync: sync
	@echo "启动进程同步..."
	./sync

run-filesystem: filesystem
	@echo "启动文件系统..."
	./filesystem

# 编译所有并运行演示
test: all
	@echo "╔════════════════════════════════════╗"
	@echo "║   编译成功, 可用以下命令运行:      ║"
	@echo "║   ./scheduler         - 调度器v1.0║"
	@echo "║   ./scheduler_extended - 调度器v2.0║"
	@echo "║   ./memory            - 内存管理  ║"
	@echo "║   ./sync              - 进程同步  ║"
	@echo "║   ./filesystem        - 文件系统  ║"
	@echo "║   ./run_benchmark     - 基准测试  ║"
	@echo "╚════════════════════════════════════╝"

# 清理
clean:
	rm -f $(TARGETS) *.o

help:
	@echo "使用说明:"
	@echo "  make                  - 编译所有程序"
	@echo "  make scheduler_extended - 编译扩展版调度器"
	@echo "  make run_benchmark    - 编译基准测试"
	@echo "  make test             - 编译并显示说明"
	@echo "  make run-scheduler    - 编译运行调度器 v1.0"
	@echo "  make run-scheduler-ext - 编译运行调度器 v2.0"
	@echo "  make run-memory       - 编译运行内存管理"
	@echo "  make run-sync         - 编译运行进程同步"
	@echo "  make run-filesystem   - 编译运行文件系统"
	@echo "  make clean            - 清理编译产物"
