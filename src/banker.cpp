/**
 * @file banker.cpp
 * @brief 银行家算法核心实现
 *
 * 本文件实现了银行家算法的所有核心功能，包括：
 * - 系统初始化（手动/随机）
 * - 安全序列判定
 * - 资源申请与分配
 * - 资源释放
 * - 日志记录
 *
 * @author Banker Project Team
 * @date 2024
 */

#include "banker.h"
#include <stdarg.h>
#include <time.h>
#include <ctype.h>

/* ==================== 全局变量定义 ==================== */

/** 初始化全局矩阵和计数器 */
int Available[MAX_RES] = {0};
int Max[MAX_PROC][MAX_RES] = {{0}};
int Allocation[MAX_PROC][MAX_RES] = {{0}};
int Need[MAX_PROC][MAX_RES] = {{0}};
int SafeSeq[MAX_PROC] = {0};
int proc_cnt = 0;  /**< 实际进程数量 */
int res_cnt = 0;   /**< 实际资源种类数量 */

/* ==================== 时间工具函数 ==================== */

/**
 * @brief 获取当前时间字符串
 * @details 返回格式化的当前时间，用于日志记录
 *
 * @param buffer 存储时间字符串的缓冲区
 * @param size 缓冲区大小
 * @return 时间字符串
 */
static const char* get_current_time(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
    return buffer;
}

/* ==================== 日志模块 ==================== */

/**
 * @brief 写入日志文件
 * @details 将操作记录追加到日志文件，包含时间戳
 *
 * @param format 格式化字符串
 * @param ... 可变参数列表
 *
 * @note 日志格式：[时间戳] 消息内容
 */
void write_log(const char* format, ...) {
    /** 打开日志文件，追加模式 */
    FILE* fp = fopen(LOG_FILE, "a");
    if (fp == NULL) {
        /** 日志文件打开失败，创建logs目录 */
        system("mkdir -p logs");
        fp = fopen(LOG_FILE, "a");
        if (fp == NULL) {
            return; /** 无法创建日志文件，直接返回 */
        }
    }

    /** 写入时间戳 */
    char time_buffer[64];
    get_current_time(time_buffer, sizeof(time_buffer));
    fprintf(fp, "[%s] ", time_buffer);

    /** 写入日志内容 */
    va_list args;
    va_start(args, format);
    vfprintf(fp, format, args);
    va_end(args);

    fprintf(fp, "\n");
    fclose(fp);
}

/**
 * @brief 清空日志文件
 * @details 清空日志文件内容，开始新的测试会话
 */
void clear_log(void) {
    FILE* fp = fopen(LOG_FILE, "w");
    if (fp != NULL) {
        fprintf(fp, "========== 银行家算法日志 ==========\n");
        fprintf(fp, "日志开始时间: ");
        char time_buffer[64];
        get_current_time(time_buffer, sizeof(time_buffer));
        fprintf(fp, "%s\n", time_buffer);
        fprintf(fp, "==================================\n\n");
        fclose(fp);
    }
}

/* ==================== 输入验证模块 ==================== */

/**
 * @brief 输入合法性校验
 * @details 检查输入值是否在有效范围内
 *
 * @param value 待校验的值
 * @param min 最小有效值
 * @param max 最大有效值
 * @return 合法性结果
 *
 * @note 包含负数检查、零值检查、范围检查
 */
bool validate_input(int value, int min, int max) {
    if (value < min || value > max) {
        printf("[错误] 输入值 %d 超出有效范围 [%d, %d]\n", value, min, max);
        return false;
    }
    if (value == 0) {
        printf("[错误] 输入值不能为零\n");
        return false;
    }
    return true;
}

/**
 * @brief 安全读取整数输入
 * @details 从标准输入读取整数，支持错误处理
 *
 * @param value 存储读取结果的指针
 * @return 读取是否成功
 *
 * @note 防止输入非数字字符导致程序异常
 */
static bool safe_scanf_int(int* value) {
    char input[256];
    if (fgets(input, sizeof(input), stdin) == NULL) {
        return false;
    }

    /** 移除换行符 */
    size_t len = strlen(input);
    if (len > 0 && input[len-1] == '\n') {
        input[len-1] = '\0';
    }

    /** 检查是否为空 */
    if (strlen(input) == 0) {
        return false;
    }

    /** 检查是否包含非数字字符（允许负号） */
    for (size_t i = 0; i < strlen(input); i++) {
        if (i == 0 && input[i] == '-') continue;
        if (!isdigit(input[i])) {
            printf("[错误] 输入包含非法字符，请输入整数\n");
            return false;
        }
    }

    /** 转换并返回 */
    *value = atoi(input);
    return true;
}

/* ==================== 初始化模块 ==================== */

/**
 * @brief 系统初始化入口
 * @details 根据模式选择手动输入或随机生成参数
 *
 * @param mode 初始化模式：0=手动输入，1=随机生成
 * @return 初始化是否成功
 */
bool init_system(int mode) {
    bool success;

    /** 选择初始化方式 */
    if (mode == 0) {
        printf("\n========== 手动输入参数 ==========\n");
        success = manual_input();
    } else {
        printf("\n========== 随机生成参数 ==========\n");
        success = random_generate();
    }

    if (!success) {
        printf("[错误] 系统初始化失败\n");
        return false;
    }

    /** 初始化日志 */
    clear_log();
    write_log("系统初始化完成 - 进程数: %d, 资源种类: %d", proc_cnt, res_cnt);

    return true;
}

/**
 * @brief 手动输入参数
 * @details 用户通过键盘输入进程数、资源种类和各类资源数据
 *
 * @return 输入是否成功
 *
 * @note 包含完整的输入校验和错误处理
 */
bool manual_input(void) {
    int temp_proc, temp_res;

    /** 输入进程数 */
    printf("请输入进程数量 (1-%d): ", MAX_PROC);
    if (!safe_scanf_int(&temp_proc)) {
        printf("[错误] 无效的输入\n");
        return false;
    }
    if (!validate_input(temp_proc, 1, MAX_PROC)) {
        return false;
    }
    proc_cnt = temp_proc;

    /** 输入资源种类数 */
    printf("请输入资源种类数 (1-%d): ", MAX_RES);
    if (!safe_scanf_int(&temp_res)) {
        printf("[错误] 无效的输入\n");
        return false;
    }
    if (!validate_input(temp_res, 1, MAX_RES)) {
        return false;
    }
    res_cnt = temp_res;

    printf("\n");

    /** 输入各类资源的初始总量 */
    printf("========== 输入各类资源的初始总量 ==========\n");
    for (int j = 0; j < res_cnt; j++) {
        int resource_amount;
        printf("请输入第 %d 类资源的总量 (>=1): ", j);
        if (!safe_scanf_int(&resource_amount)) {
            printf("[错误] 无效的输入\n");
            return false;
        }
        if (resource_amount < 1) {
            printf("[错误] 资源总量必须大于等于1\n");
            return false;
        }
        Available[j] = resource_amount;
    }

    printf("\n");

    /** 输入每个进程的最大需求矩阵 Max */
    printf("========== 输入每个进程的最大需求 (Max矩阵) ==========\n");
    printf("说明: 每个进程对每类资源的最大需求量\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("\n--- 进程 P%d 的最大需求 ---\n", i);
        for (int j = 0; j < res_cnt; j++) {
            int max_need;
            printf("  对资源 R%d 的最大需求: ", j);
            if (!safe_scanf_int(&max_need)) {
                printf("[错误] 无效的输入\n");
                return false;
            }
            if (max_need < 0) {
                printf("[错误] 最大需求不能为负数\n");
                return false;
            }
            Max[i][j] = max_need;
        }
    }

    printf("\n");

    /** 输入每个进程的已分配矩阵 Allocation */
    printf("========== 输入每个进程的已分配资源 (Allocation矩阵) ==========\n");
    printf("说明: 每个进程当前已分配的资源数量\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("\n--- 进程 P%d 的已分配资源 ---\n", i);
        for (int j = 0; j < res_cnt; j++) {
            int alloc;
            printf("  已分配资源 R%d: ", j);

            /** 已分配不能超过最大需求 */
            printf("(最大需求: %d) ", Max[i][j]);

            if (!safe_scanf_int(&alloc)) {
                printf("[错误] 无效的输入\n");
                return false;
            }
            if (alloc < 0) {
                printf("[错误] 已分配资源不能为负数\n");
                return false;
            }
            if (alloc > Max[i][j]) {
                printf("[错误] 已分配资源不能超过最大需求\n");
                return false;
            }
            Allocation[i][j] = alloc;
        }
    }

    /** 计算Need矩阵 */
    calculate_need();

    /** 验证总需求不超过系统资源总量 */
    for (int j = 0; j < res_cnt; j++) {
        int total_max = 0;
        for (int i = 0; i < proc_cnt; i++) {
            total_max += Max[i][j];
        }
        if (total_max > Available[j] * proc_cnt) {
            printf("[警告] 第 %d 类资源的总需求可能超过系统承载能力\n", j);
        }
    }

    printf("\n[成功] 参数初始化完成！\n");
    write_log("手动输入初始化完成");
    return true;
}

/**
 * @brief 随机生成参数
 * @details 系统自动生成符合约束的随机参数
 *
 * @return 生成是否成功
 *
 * @note 确保生成的参数能够成功演示银行家算法
 */
bool random_generate(void) {
    /** 使用当前时间作为随机种子 */
    srand((unsigned)time(NULL));

    /** 随机生成进程数和资源种类 */
    proc_cnt = rand() % 5 + 3;  /** 3-7个进程 */
    res_cnt = rand() % 3 + 2;   /** 2-4种资源 */

    printf("生成参数: %d 个进程, %d 种资源\n", proc_cnt, res_cnt);

    /** 随机生成各类资源的初始总量 */
    printf("\n各类资源的初始总量:\n");
    for (int j = 0; j < res_cnt; j++) {
        Available[j] = rand() % 20 + 10;  /** 10-29 */
        printf("  资源 R%d: %d\n", j, Available[j]);
    }

    /** 随机生成Max矩阵 */
    printf("\n最大需求矩阵 (Max):\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("  P%d: ", i);
        for (int j = 0; j < res_cnt; j++) {
            /** 确保最大需求合理: 1 到 Available[j] */
            Max[i][j] = rand() % Available[j] + 1;
            if (Max[i][j] > Available[j]) {
                Max[i][j] = Available[j];
            }
            printf("%d ", Max[i][j]);
        }
        printf("\n");
    }

    /** 随机生成Allocation矩阵（不超过Max） */
    printf("\n已分配矩阵 (Allocation):\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("  P%d: ", i);
        for (int j = 0; j < res_cnt; j++) {
            /** 已分配在0到Max之间 */
            Allocation[i][j] = rand() % (Max[i][j] + 1);
            printf("%d ", Allocation[i][j]);
        }
        printf("\n");
    }

    /** 计算Need矩阵 */
    calculate_need();

    printf("\n[成功] 随机参数生成完成！\n");
    write_log("随机生成初始化完成");
    return true;
}

/**
 * @brief 计算Need矩阵
 * @details 根据公式 Need[i][j] = Max[i][j] - Allocation[i][j]
 *
 * @note 在初始化和资源分配后都需要调用
 */
void calculate_need(void) {
    for (int i = 0; i < proc_cnt; i++) {
        for (int j = 0; j < res_cnt; j++) {
            Need[i][j] = Max[i][j] - Allocation[i][j];
        }
    }
}

/* ==================== 核心算法模块 ==================== */

/**
 * @brief 安全状态检测（银行家算法核心）
 * @details 判断当前系统状态是否安全，寻找安全序列
 *
 * @return 安全序列长度（>0表示安全，0表示不安全）
 *
 * @algorithm
 * 1. 初始化Work = Available, Finish[i] = false
 * 2. 寻找满足条件的进程i:
 *    - Finish[i] == false
 *    - Need[i] <= Work (对所有资源j)
 * 3. 若找到，模拟进程执行:
 *    - Work = Work + Allocation[i]
 *    - Finish[i] = true
 * 4. 重复步骤2-3直到找不到满足条件的进程
 * 5. 若所有Finish[i] == true，存在安全序列
 */
int is_safe(void) {
    /** 工作向量，复制Available的当前值 */
    int work[MAX_RES];
    for (int j = 0; j < res_cnt; j++) {
        work[j] = Available[j];
    }

    /** 完成标记数组，标记进程是否可以完成执行 */
    bool finish[MAX_PROC];
    for (int i = 0; i < proc_cnt; i++) {
        finish[i] = false;
    }

    /** 安全序列索引 */
    int safe_index = 0;

    /** 记录是否找到可以执行的进程 */
    bool found;

    /**
     * 主循环：反复查找可以执行的进程
     * 使用do-while至少执行一次，确保能检测所有情况
     */
    do {
        found = false;

        /** 遍历所有进程 */
        for (int i = 0; i < proc_cnt; i++) {
            /** 跳过已经完成的进程 */
            if (finish[i]) {
                continue;
            }

            /** 检查是否满足执行条件：Need[i] <= Work */
            bool can_execute = true;
            for (int j = 0; j < res_cnt; j++) {
                if (Need[i][j] > work[j]) {
                    can_execute = false;
                    break;
                }
            }

            /** 如果进程可以执行 */
            if (can_execute) {
                /** 模拟进程执行：释放其占有的资源 */
                for (int j = 0; j < res_cnt; j++) {
                    work[j] += Allocation[i][j];
                }

                /** 标记进程为完成状态 */
                finish[i] = true;

                /** 添加到安全序列 */
                SafeSeq[safe_index++] = i;

                /** 标记已找到，退出内层循环 */
                found = true;

                printf("  [检测] 进程 P%d 可以执行（Need <= Work）\n", i);
            }
        }
    } while (found);  /** 继续循环直到没有进程可以执行 */

    /** 检查是否所有进程都完成了 */
    int completed = 0;
    for (int i = 0; i < proc_cnt; i++) {
        if (finish[i]) {
            completed++;
        }
    }

    /** 返回安全序列长度 */
    return completed;
}

/**
 * @brief 打印安全序列
 * @details 输出找到的安全序列或安全提示
 *
 * @param safe_length 安全序列长度
 *
 * @note 若safe_length > 0输出序列，否则输出不安全提示
 */
void print_safe_sequence(int safe_length) {
    if (safe_length > 0) {
        printf("分配成功，安全序列: ");
        for (int i = 0; i < safe_length; i++) {
            printf("P%d", SafeSeq[i]);
            if (i < safe_length - 1) {
                printf(" -> ");
            }
        }
        printf("\n");
        write_log("安全序列: ");
        for (int i = 0; i < safe_length; i++) {
            write_log("P%d", SafeSeq[i]);
        }
    } else {
        printf("[警告] 分配后系统不安全！\n");
        write_log("系统处于不安全状态");
    }
}

/* ==================== 资源分配模块 ==================== */

/**
 * @brief 资源申请函数
 * @details 处理进程的资源申请请求
 *
 * @param pid 申请资源的进程号
 * @param request 资源申请向量
 * @return 申请结果（见banker.h注释）
 *
 * @algorithm
 * 1. 校验1: Request > Need ? 非法申请，拒绝
 * 2. 校验2: Request > Available ? 资源不足，等待
 * 3. 预分配资源（临时修改矩阵）
 * 4. 调用is_safe()检测安全性
 * 5. 安全 -> 确认分配；不安全 -> 回滚
 */
int request_resources(int pid, const int request[]) {
    /** 记录日志 */
    write_log("进程 P%d 申请资源: ", pid);
    for (int j = 0; j < res_cnt; j++) {
        write_log("R%d=%d ", j, request[j]);
    }

    printf("\n========== 处理进程 P%d 的资源申请 ==========\n", pid);
    printf("申请资源: ");
    for (int j = 0; j < res_cnt; j++) {
        printf("R%d=%d ", j, request[j]);
    }
    printf("\n");

    /** 校验1: 检查是否超过进程的最大需求 */
    printf("[校验1] 检查是否超过最大需求... ");
    for (int j = 0; j < res_cnt; j++) {
        if (request[j] > Need[pid][j]) {
            printf("失败！\n");
            printf("[错误] 非法申请：申请量超过剩余需求\n");
            printf("  请求: R%d=%d, 剩余需求: R%d=%d\n",
                   j, request[j], j, Need[pid][j]);
            write_log("拒绝: 申请超过最大需求");
            return -1;  /** 非法申请 */
        }
    }
    printf("通过！\n");

    /** 校验2: 检查系统资源是否充足 */
    printf("[校验2] 检查系统资源是否充足... ");
    for (int j = 0; j < res_cnt; j++) {
        if (request[j] > Available[j]) {
            printf("失败！\n");
            printf("[提示] 资源不足，申请暂缓\n");
            printf("  请求: R%d=%d, 可用: R%d=%d\n",
                   j, request[j], j, Available[j]);
            write_log("拒绝: 系统资源不足");
            return -2;  /** 资源不足 */
        }
    }
    printf("通过！\n");

    /** 预分配资源（临时修改） */
    printf("[预分配] 临时分配资源...\n");
    for (int j = 0; j < res_cnt; j++) {
        Available[j] -= request[j];
        Allocation[pid][j] += request[j];
        Need[pid][j] -= request[j];
    }

    /** 调用安全检测算法 */
    printf("[安全检测] 检查分配后系统安全性...\n");
    int safe_length = is_safe();

    /** 判断安全性 */
    if (safe_length > 0) {
        /** 系统安全，确认分配 */
        printf("\n[结果] 分配成功！\n");
        print_safe_sequence(safe_length);
        write_log("分配成功，安全序列长度: %d", safe_length);

        /** 打印更新后的矩阵 */
        printf("\n更新后的矩阵:\n");
        print_data();

        return 1;  /** 分配成功 */
    } else {
        /** 系统不安全，回滚 */
        printf("\n[结果] 分配后系统不安全，撤销分配！\n");
        write_log("分配失败: 系统不安全，回滚");

        /** 回滚操作 */
        for (int j = 0; j < res_cnt; j++) {
            Available[j] += request[j];
            Allocation[pid][j] -= request[j];
            Need[pid][j] += request[j];
        }

        printf("[回滚] 资源已恢复原状态\n");
        return 0;  /** 分配后不安全 */
    }
}

/**
 * @brief 资源释放函数
 * @details 进程完成后释放其占有的所有资源
 *
 * @param pid 释放资源的进程号
 * @return 是否成功
 *
 * @note 更新Available、Allocation，标记Need为0
 */
bool release_resources(int pid) {
    if (pid < 0 || pid >= proc_cnt) {
        printf("[错误] 无效的进程号: %d\n", pid);
        return false;
    }

    printf("\n========== 进程 P%d 释放资源 ==========\n", pid);

    /** 检查进程是否真的完成了 */
    bool all_zero = true;
    for (int j = 0; j < res_cnt; j++) {
        if (Need[pid][j] != 0) {
            all_zero = false;
            break;
        }
    }

    if (!all_zero) {
        printf("[警告] 进程 P%d 尚未完成，仍有未满足的需求\n", pid);
    }

    /** 释放资源到Available */
    for (int j = 0; j < res_cnt; j++) {
        Available[j] += Allocation[pid][j];
        printf("  释放 R%d: +%d\n", j, Allocation[pid][j]);
        Allocation[pid][j] = 0;
        Need[pid][j] = 0;  /** 进程完成，需求为0 */
    }

    write_log("进程 P%d 释放所有资源", pid);
    printf("[成功] 进程 P%d 资源已释放\n", pid);

    return true;
}

/* ==================== 显示模块 ==================== */

/**
 * @brief 获取进程名称
 * @details 将进程号转换为可读的名称字符串
 *
 * @param pid 进程号
 * @return 进程名称字符串
 */
const char* get_process_name(int pid) {
    static char name[16];
    snprintf(name, sizeof(name), "P%d", pid);
    return name;
}

/**
 * @brief 打印所有矩阵数据
 * @details 格式化输出四个核心矩阵
 *
 * @note 便于用户查看当前系统状态
 */
void print_data(void) {
    printf("\n");
    printf("┌─────────────────────────────────────────────────────┐\n");
    printf("│                    系统资源状态                        │\n");
    printf("└─────────────────────────────────────────────────────┘\n");

    /** 打印Available向量 */
    printf("\n[可用资源 Available]\n  ");
    for (int j = 0; j < res_cnt; j++) {
        printf("R%d=%-3d ", j, Available[j]);
    }
    printf("\n");

    /** 打印Max矩阵 */
    printf("\n[最大需求 Max]\n");
    printf("%-4s", "");
    for (int j = 0; j < res_cnt; j++) {
        printf("%-6s%d", "R", j);
    }
    printf("\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("P%-3d ", i);
        for (int j = 0; j < res_cnt; j++) {
            printf("%-6d", Max[i][j]);
        }
        printf("\n");
    }

    /** 打印Allocation矩阵 */
    printf("\n[已分配资源 Allocation]\n");
    printf("%-4s", "");
    for (int j = 0; j < res_cnt; j++) {
        printf("%-6s%d", "R", j);
    }
    printf("\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("P%-3d ", i);
        for (int j = 0; j < res_cnt; j++) {
            printf("%-6d", Allocation[i][j]);
        }
        printf("\n");
    }

    /** 打印Need矩阵 */
    printf("\n[剩余需求 Need]\n");
    printf("%-4s", "");
    for (int j = 0; j < res_cnt; j++) {
        printf("%-6s%d", "R", j);
    }
    printf("\n");
    for (int i = 0; i < proc_cnt; i++) {
        printf("P%-3d ", i);
        for (int j = 0; j < res_cnt; j++) {
            printf("%-6d", Need[i][j]);
        }
        printf("\n");
    }

    printf("\n");
}

/**
 * @brief 显示当前系统状态摘要
 * @details 打印系统资源使用概况
 */
void show_system_status(void) {
    printf("\n========== 当前系统状态 ==========\n");
    printf("进程数: %d, 资源种类: %d\n", proc_cnt, res_cnt);

    /** 计算资源使用情况 */
    printf("\n资源使用情况:\n");
    for (int j = 0; j < res_cnt; j++) {
        int total_allocated = 0;
        for (int i = 0; i < proc_cnt; i++) {
            total_allocated += Allocation[i][j];
        }
        int usage_percent = (total_allocated * 100) / Available[j];
        printf("  R%d: 已分配 %d/%d (%d%%)\n",
               j, total_allocated, Available[j], usage_percent);
    }

    /** 统计进程完成情况 */
    int completed = 0;
    for (int i = 0; i < proc_cnt; i++) {
        bool is_zero = true;
        for (int j = 0; j < res_cnt; j++) {
            if (Need[i][j] != 0) {
                is_zero = false;
                break;
            }
        }
        if (is_zero) {
            completed++;
        }
    }
    printf("\n进程完成情况: %d/%d\n", completed, proc_cnt);
    printf("================================\n");
}

/**
 * @brief 显示帮助信息
 * @details 打印程序使用说明
 */
void show_help(void) {
    printf("\n");
    printf("┌─────────────────────────────────────────────────────────────┐\n");
    printf("│          银行家算法 - 死锁避免演示系统                      │\n");
    printf("└─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    printf("【功能说明】\n");
    printf("  1. 初始化系统 - 设置进程数和资源种类\n");
    printf("  2. 资源申请   - 进程申请资源，系统检测安全性\n");
    printf("  3. 资源释放   - 进程完成后释放资源\n");
    printf("  4. 查看状态   - 显示当前系统资源状态\n");
    printf("  5. 安全检测   - 检测当前系统是否处于安全状态\n");
    printf("\n");
    printf("【核心概念】\n");
    printf("  Available - 可用资源向量\n");
    printf("  Max       - 最大需求矩阵\n");
    printf("  Allocation- 已分配矩阵\n");
    printf("  Need      - 剩余需求矩阵 (Max - Allocation)\n");
    printf("  SafeSeq   - 安全序列\n");
    printf("\n");
    printf("【资源申请规则】\n");
    printf("  1. Request <= Need    否则拒绝（超出需求）\n");
    printf("  2. Request <= Available 否则等待（资源不足）\n");
    printf("  3. 预分配后检测安全性，存在安全序列则确认分配\n");
    printf("\n");
    printf("【操作日志】\n");
    printf("  所有操作记录在 logs/banker.log 文件中\n");
    printf("\n");
}
