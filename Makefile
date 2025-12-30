# 1. 编译器设置
CC = gcc

# 2. 编译选项
# -Wall: 开启所有警告 (内存操作必须严谨)
# -g:    开启调试信息 (方便你用 gdb 查看内存)
CFLAGS = -Wall -g -pthread -O2

# 3. 目标文件名
TARGET = mem_pool_test

# 4. 源文件与目标文件
SRCS = main.c fixed_pool.c
OBJS = $(SRCS:.c=.o)

# --- 规则定义 ---

# 默认目标
all: $(TARGET)

# 链接
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# 编译 (.c -> .o)
# 依赖 fixed_pool.h，这样修改头文件会自动重新编译
%.o: %.c fixed_pool.h
	$(CC) $(CFLAGS) -c $< -o $@

# --- 伪目标 ---
.PHONY: clean test

# 一键清理
clean:
	rm -f $(OBJS) $(TARGET)

# 一键编译并运行
test: $(TARGET)
	./$(TARGET)
