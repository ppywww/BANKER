# =====================================================
# 银行家算法项目 Makefile
# =====================================================
#
# 项目名称：银行家算法实现死锁避免
# 编译方式：g++/gcc
# 目标平台：Linux (Ubuntu 22.04)
#
# =====================================================

# 编译器设置
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g

# 目录设置
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
LOG_DIR = logs

# 源文件
SOURCES = $(SRC_DIR)/banker.cpp $(SRC_DIR)/main.cpp

# 目标文件
OBJECTS = $(BUILD_DIR)/banker.o $(BUILD_DIR)/main.o

# 可执行文件
TARGET = banker

# 库文件（可选，用于扩展）
LDFLAGS =

# =====================================================
# 伪目标定义
# =====================================================

.PHONY: all clean run help info test

# 默认目标：编译项目
all: info create_dirs $(TARGET)
	@echo ""
	@echo "✓ 编译完成！"
	@echo "  运行命令: make run"
	@echo "  可执行文件: ./$(BUILD_DIR)/$(TARGET)"

# 创建必要的目录
create_dirs:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(LOG_DIR)

# 显示项目信息
info:
	@echo ""
	@echo "=========================================="
	@echo "   银行家算法 - 死锁避免演示系统"
	@echo "=========================================="
	@echo ""
	@echo "项目信息："
	@echo "  - 源文件目录: $(SRC_DIR)"
	@echo "  - 头文件目录: $(INC_DIR)"
	@echo "  - 构建目录:   $(BUILD_DIR)"
	@echo "  - 日志目录:   $(LOG_DIR)"
	@echo ""
	@echo "编译选项："
	@echo "  - 编译器: $(CXX)"
	@echo "  - 标准:   C++17"
	@echo "  - 调试:   开启"
	@echo ""

# 编译可执行文件
$(TARGET): $(OBJECTS)
	@echo "[链接] $@"
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS) $(LDFLAGS)

# 编译 banker.cpp
$(BUILD_DIR)/banker.o: $(SRC_DIR)/banker.cpp $(INC_DIR)/banker.h
	@echo "[编译] $<"
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

# 编译 main.cpp
$(BUILD_DIR)/main.o: $(SRC_DIR)/main.cpp $(INC_DIR)/banker.h
	@echo "[编译] $<"
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

# 运行程序
run: all
	@echo ""
	@echo "=========================================="
	@echo "         启动银行家算法系统"
	@echo "=========================================="
	@echo ""
	@echo "[提示] 首次使用建议先查看帮助(选项7)"
	@echo ""
	@./$(TARGET)

# 调试模式编译
debug: CXXFLAGS += -DDEBUG -O0
debug: clean all
	@echo ""
	@echo "[调试模式] 编译完成，可使用 gdb 调试"
	@echo "  gdb ./$(TARGET)"

# 运行测试
test: all
	@echo ""
	@echo "=========================================="
	@echo "         运行内置测试"
	@echo "=========================================="
	@echo ""
	@echo "[测试1] 系统初始化（随机）"
	@echo "2" | ./$(TARGET) | head -50
	@echo ""
	@echo "[测试完成]"

# 清理构建文件
clean:
	@echo "[清理] 删除构建文件"
	@rm -rf $(BUILD_DIR)
	@rm -f $(TARGET)
	@echo "[清理] 完成"

# 清理日志
clean-log:
	@echo "[清理] 清空日志文件"
	@rm -f $(LOG_DIR)/*.log
	@echo "[清理] 完成"

# 完整清理（代码+日志）
distclean: clean clean-log
	@echo "[清理] 完整清理完成"

# 查看日志
log:
	@if [ -f $(LOG_DIR)/banker.log ]; then \
		cat $(LOG_DIR)/banker.log; \
	else \
		echo "[提示] 日志文件不存在"; \
	fi

# 实时监控日志（Ctrl+C退出）
tail-log:
	@tail -f $(LOG_DIR)/banker.log

# 帮助信息
help:
	@echo ""
	@echo "=========================================="
	@echo "   银行家算法 Makefile 帮助"
	@echo "=========================================="
	@echo ""
	@echo "可用目标："
	@echo "  make all       - 编译项目（默认）"
	@echo "  make run       - 编译并运行"
	@echo "  make debug     - 调试模式编译"
	@echo "  make test      - 运行测试"
	@echo "  make clean     - 清理构建文件"
	@echo "  make clean-log - 清空日志"
	@echo "  make distclean- 完整清理"
	@echo "  make log       - 查看日志"
	@echo "  make tail-log  - 实时监控日志"
	@echo "  make info      - 显示项目信息"
	@echo "  make help      - 显示本帮助"
	@echo ""
	@echo "使用示例："
	@echo "  1. 编译项目:    make"
	@echo "  2. 运行程序:    make run"
	@echo "  3. 调试程序:    make debug"
	@echo "  4. 清理:        make clean"
	@echo ""

# 安装（复制到系统路径）
install:
	@echo "[安装] 复制可执行文件到 /usr/local/bin/"
	@cp $(TARGET) /usr/local/bin/
	@echo "[安装] 完成，可直接运行 'banker' 命令"

# 卸载
uninstall:
	@echo "[卸载] 从系统路径移除"
	@rm -f /usr/local/bin/$(TARGET)
	@echo "[卸载] 完成"

# 检查依赖
check:
	@echo "检查编译环境..."
	@$(CXX) --version | head -1
	@echo ""
	@echo "[检查] 目录结构："
	@test -d $(INC_DIR) && echo "  ✓ include/ 目录存在" || echo "  ✗ include/ 目录不存在"
	@test -d $(SRC_DIR) && echo "  ✓ src/ 目录存在" || echo "  ✗ src/ 目录不存在"
	@test -f $(INC_DIR)/banker.h && echo "  ✓ banker.h 存在" || echo "  ✗ banker.h 不存在"
	@test -f $(SRC_DIR)/banker.cpp && echo "  ✓ banker.cpp 存在" || echo "  ✗ banker.cpp 不存在"
	@test -f $(SRC_DIR)/main.cpp && echo "  ✓ main.cpp 存在" || echo "  ✗ main.cpp 不存在"
	@echo ""
	@echo "[检查] 完成"
