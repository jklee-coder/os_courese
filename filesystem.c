/*
 * 模块4: 简单文件系统模拟器
 * 功能:
 *   - 文件创建/读写/删除
 *   - 位图空闲空间管理
 *   - 磁盘块管理模拟
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─── 磁盘参数 ─── */
#define BLOCK_SIZE 64          /* 每块 64 字节 */
#define BLOCK_COUNT 128        /* 共 128 块 */
#define MAX_FILES 32           /* 最大文件数 */
#define MAX_FILENAME 32        /* 文件名最大长度 */
#define DIRECT_BLOCKS 8        /* 每个文件直接索引块数 */

/* ─── 文件类型 ─── */
typedef enum { FT_REGULAR, FT_DIRECTORY } FileType;

/* ─── 文件控制块 FCB ─── */
typedef struct {
    char name[MAX_FILENAME];
    FileType type;
    int size;                  /* 文件字节数 */
    int blocks[DIRECT_BLOCKS]; /* 直接索引块号列表, -1 表示未使用 */
    int block_count;           /* 实际使用的块数 */
    int used;                  /* 此目录项是否在用 */
} FCB;

/* ─── 文件系统 ─── */
typedef struct {
    unsigned char bitmap[BLOCK_COUNT];  /* 0=空闲, 1=占用 */
    unsigned char disk[BLOCK_COUNT][BLOCK_SIZE]; /* 磁盘块数据 */
    FCB directory[MAX_FILES];           /* 文件目录 */
    int current_dir_idx;                /* 当前目录(简化: 只有根目录) */
} FileSystem;

FileSystem fs;

/* ─── 工具函数 ─── */

/* 初始化文件系统 */
void fs_init() {
    memset(&fs, 0, sizeof(fs));
    /* 根目录占用块0 */
    fs.bitmap[0] = 1;
    /* 注意: directory存在内存中, 块0作为超级块/预留 */
    printf("[文件系统初始化完成] 块大小=%d, 总块数=%d\n", BLOCK_SIZE, BLOCK_COUNT);
}

/* 分配一个空闲块, 返回块号, 失败返回-1 */
int alloc_block() {
    for (int i = 1; i < BLOCK_COUNT; i++) {
        if (fs.bitmap[i] == 0) {
            fs.bitmap[i] = 1;
            memset(fs.disk[i], 0, BLOCK_SIZE); /* 清零 */
            return i;
        }
    }
    return -1;
}

/* 释放块 */
void free_block(int block_no) {
    if (block_no > 0 && block_no < BLOCK_COUNT) {
        fs.bitmap[block_no] = 0;
    }
}

/* 查找文件目录项, 返回索引, 未找到返回 -1 */
int find_file(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (fs.directory[i].used && strcmp(fs.directory[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* 查找空闲目录项 */
int find_free_dir() {
    for (int i = 0; i < MAX_FILES; i++) {
        if (!fs.directory[i].used) return i;
    }
    return -1;
}

/* 位图统计 */
void bitmap_stats() {
    int used = 0, free_blocks = 0;
    for (int i = 0; i < BLOCK_COUNT; i++) {
        if (fs.bitmap[i]) used++;
        else free_blocks++;
    }
    printf("\n═══ 空闲空间统计 ═══\n");
    printf("总块数: %d  已用: %d  空闲: %d  利用率: %.1f%%\n",
           BLOCK_COUNT, used, free_blocks, 100.0 * used / BLOCK_COUNT);
    
    /* 显示位图 */
    printf("位图: ");
    for (int i = 0; i < BLOCK_COUNT; i++) {
        if (i % 32 == 0 && i > 0) printf("\n      ");
        printf("%c", fs.bitmap[i] ? '#' : '.');
    }
    printf("\n");
}

/* ─── 文件操作 ─── */

/* 创建文件 */
int fs_create(const char *name) {
    if (find_file(name) != -1) {
        printf("[错误] 文件 '%s' 已存在\n", name);
        return -1;
    }
    int idx = find_free_dir();
    if (idx == -1) {
        printf("[错误] 目录已满!\n");
        return -1;
    }
    FCB *fcb = &fs.directory[idx];
    strncpy(fcb->name, name, MAX_FILENAME - 1);
    fcb->type = FT_REGULAR;
    fcb->size = 0;
    fcb->block_count = 0;
    for (int i = 0; i < DIRECT_BLOCKS; i++)
        fcb->blocks[i] = -1;
    fcb->used = 1;
    printf("[创建] 文件 '%s' (索引=%d)\n", name, idx);
    return idx;
}

/* 删除文件 */
int fs_delete(const char *name) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("[错误] 文件 '%s' 不存在\n", name);
        return -1;
    }
    FCB *fcb = &fs.directory[idx];
    /* 释放所有数据块 */
    for (int i = 0; i < fcb->block_count; i++) {
        free_block(fcb->blocks[i]);
        fcb->blocks[i] = -1;
    }
    fcb->used = 0;
    fcb->size = 0;
    fcb->block_count = 0;
    printf("[删除] 文件 '%s' 已删除\n", name);
    return 0;
}

/* 写入文件 */
int fs_write(const char *name, const char *data) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("[错误] 文件 '%s' 不存在\n", name);
        return -1;
    }
    FCB *fcb = &fs.directory[idx];
    int data_len = strlen(data);
    int blocks_needed = (data_len + BLOCK_SIZE - 1) / BLOCK_SIZE;
    
    if (blocks_needed > DIRECT_BLOCKS) {
        printf("[错误] 文件太大, 最大支持 %d 块 (%d 字节)\n",
               DIRECT_BLOCKS, DIRECT_BLOCKS * BLOCK_SIZE);
        return -1;
    }
    
    /* 如果已有块不够, 分配新块 */
    while (fcb->block_count < blocks_needed) {
        int new_blk = alloc_block();
        if (new_blk == -1) {
            printf("[错误] 磁盘空间不足!\n");
            return -1;
        }
        fcb->blocks[fcb->block_count] = new_blk;
        fcb->block_count++;
    }
    
    /* 如果数据变小, 释放多余块 */
    while (fcb->block_count > blocks_needed) {
        fcb->block_count--;
        free_block(fcb->blocks[fcb->block_count]);
        fcb->blocks[fcb->block_count] = -1;
    }
    
    /* 写入数据到各块 */
    int pos = 0;
    for (int i = 0; i < fcb->block_count; i++) {
        int blk = fcb->blocks[i];
        int copy_len = (pos + BLOCK_SIZE <= data_len) ? BLOCK_SIZE : data_len - pos;
        memcpy(fs.disk[blk], data + pos, copy_len);
        pos += copy_len;
    }
    fcb->size = data_len;
    
    printf("[写入] 文件 '%s': %d 字节, 占用 %d 块\n",
           name, fcb->size, fcb->block_count);
    for (int i = 0; i < fcb->block_count; i++)
        printf("  块[%d] = 磁盘块 %d\n", i, fcb->blocks[i]);
    return 0;
}

/* 读取文件 */
char *fs_read(const char *name) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("[错误] 文件 '%s' 不存在\n", name);
        return NULL;
    }
    FCB *fcb = &fs.directory[idx];
    
    char *buf = (char *)malloc(fcb->size + 1);
    int pos = 0;
    for (int i = 0; i < fcb->block_count; i++) {
        int blk = fcb->blocks[i];
        int read_len = (pos + BLOCK_SIZE <= fcb->size) ? BLOCK_SIZE : fcb->size - pos;
        memcpy(buf + pos, fs.disk[blk], read_len);
        pos += read_len;
    }
    buf[fcb->size] = '\0';
    return buf;
}

/* 列出目录 */
void fs_list() {
    printf("\n══════ 文件目录 ══════\n");
    printf("%-20s %-6s %-8s %-8s\n", "文件名", "类型", "大小(字节)", "块数");
    printf("──────────────────────────────────────────\n");
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (fs.directory[i].used) {
            FCB *f = &fs.directory[i];
            printf("%-20s %-6s %-8d %-8d\n",
                   f->name,
                   f->type == FT_REGULAR ? "文件" : "目录",
                   f->size,
                   f->block_count);
            count++;
        }
    }
    printf("──────────────────────────────────────────\n");
    printf("共 %d 个文件\n", count);
}

/* 显示文件详情 */
void fs_info(const char *name) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("[错误] 文件 '%s' 不存在\n", name);
        return;
    }
    FCB *f = &fs.directory[idx];
    printf("\n═══ 文件 '%s' 详细信息 ═══\n", f->name);
    printf("类型: %s\n", f->type == FT_REGULAR ? "普通文件" : "目录");
    printf("大小: %d 字节\n", f->size);
    printf("块数: %d\n", f->block_count);
    printf("块映射:\n");
    for (int i = 0; i < f->block_count; i++) {
        printf("  逻辑块 %d → 物理块 %d\n", i, f->blocks[i]);
    }
}

/* ─── 自动演示 ─── */
void demo() {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║     文件系统自动演示                 ║\n");
    printf("╚══════════════════════════════════════╝\n");
    
    bitmap_stats();
    
    fs_create("hello.txt");
    fs_create("data.bin");
    fs_create("notes.txt");
    fs_list();
    bitmap_stats();
    
    fs_write("hello.txt", "Hello, World! This is a test of the simple file system.");
    fs_write("data.bin", "BINARY_DATA_12345");
    fs_write("notes.txt", "Operating System Course Design - File System Module");
    fs_list();
    bitmap_stats();
    
    char *content = fs_read("hello.txt");
    if (content) {
        printf("\n[读取 hello.txt]:\n  %s\n", content);
        free(content);
    }
    
    fs_info("hello.txt");
    
    /* 修改文件(变小) */
    fs_write("hello.txt", "Short");
    fs_list();
    bitmap_stats();
    
    /* 删除文件 */
    fs_delete("data.bin");
    fs_list();
    bitmap_stats();
    
    /* 创建新文件复用已释放空间 */
    fs_create("newfile.txt");
    fs_write("newfile.txt", "This reuses freed blocks from data.bin.");
    fs_list();
    bitmap_stats();
}

/* ─── 交互菜单 ─── */
void interactive_menu() {
    char name[MAX_FILENAME], data[512];
    
    while (1) {
        printf("\n┌──────── 文件系统操作 ──────────┐\n");
        printf("│ 1. 创建文件                     │\n");
        printf("│ 2. 删除文件                     │\n");
        printf("│ 3. 写入文件                     │\n");
        printf("│ 4. 读取文件                     │\n");
        printf("│ 5. 查看文件详情                  │\n");
        printf("│ 6. 列出所有文件                  │\n");
        printf("│ 7. 位图/空闲空间统计             │\n");
        printf("│ 8. 自动演示                     │\n");
        printf("│ 9. 重建文件系统                  │\n");
        printf("│ 0. 退出                        │\n");
        printf("└────────────────────────────────┘\n");
        printf("请选择: ");
        
        int ch;
        scanf("%d", &ch);
        getchar(); /* 消费换行 */
        
        switch (ch) {
            case 0: return;
            case 1:
                printf("文件名: ");
                scanf("%s", name);
                fs_create(name);
                break;
            case 2:
                printf("文件名: ");
                scanf("%s", name);
                fs_delete(name);
                break;
            case 3:
                printf("文件名: ");
                scanf("%s", name);
                printf("内容 (一行): ");
                getchar(); /* 消费上次的换行 */
                fgets(data, sizeof(data), stdin);
                data[strcspn(data, "\n")] = 0;
                fs_write(name, data);
                break;
            case 4: {
                printf("文件名: ");
                scanf("%s", name);
                char *content = fs_read(name);
                if (content) {
                    printf("[内容]:\n  %s\n", content);
                    free(content);
                }
                break;
            }
            case 5:
                printf("文件名: ");
                scanf("%s", name);
                fs_info(name);
                break;
            case 6: fs_list(); break;
            case 7: bitmap_stats(); break;
            case 8: demo(); break;
            case 9: fs_init(); printf("文件系统已重建!\n"); break;
            default: printf("无效选择!\n");
        }
    }
}

/* ─── 主程序 ─── */
int main() {
    printf("╔═══════════════════════════════════════════╗\n");
    printf("║     简单文件系统模拟器 v1.0               ║\n");
    printf("║     块大小: %4d  总块数: %3d              ║\n", BLOCK_SIZE, BLOCK_COUNT);
    printf("╚═══════════════════════════════════════════╝\n");
    
    fs_init();
    
    printf("\n直接运行演示? (y/n): ");
    char ans;
    scanf(" %c", &ans);
    if (ans == 'y' || ans == 'Y') {
        demo();
    }
    
    interactive_menu();
    return 0;
}
