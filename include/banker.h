/**
 * @file banker.h
 * @brief 银行家算法头文件
 *
 * 本文件定义了银行家算法的核心数据结构、宏定义和函数声明。
 * 银行家算法用于死锁避免，通过预分配检测来确保系统始终处于安全状态。
 *
 * @author Banker Project Team
 * @date 2024
 */

#ifndef BANKER_H
#define BANKER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

/* ==================== 宏定义 ==================== */

/**
 * @brief 最大进程数
 * @note 限制系统支持的最大进程数量，防止数组越界
 */
#define MAX_PROC 10

/**
 * @brief 最大资源种类数
 * @note 限制系统支持的最大资源类型数量
 */
#define MAX_RES 10

/**
 * @brief 日志文件路径
 * @note 所有操作日志将记录到此文件
 */
#define LOG_FILE "logs/banker.log"

/* ==================== 全局数据结构 ==================== */

/**
 * @brief 可用资源向量
 * @details Available[j] 表示第j类资源的系统剩余数量
 * @note 这是系统的核心资源池，记录当前可以分配的资源数量
 */
extern int Available[MAX_RES];

/**
 * @brief 最大需求矩阵
 * @details Max[i][j] 表示进程i总共需要j类资源的最大数量
 * @note 每个进程在运行前声明其最大资源需求
 */
extern int Max[MAX_PROC][MAX_RES];

/**
 * @brief 已分配矩阵
 * @details Allocation[i][j] 表示进程i已占有j类资源的数量
 * @note 记录当前各进程已分配的资源数量
 */
extern int Allocation[MAX_PROC][MAX_RES];

/**
 * @brief 剩余需求矩阵
 * @details Need[i][j] = Max[i][j] - Allocation[i][j]
 * @note 表示进程i还需要的j类资源数量
 */
extern int Need[MAX_PROC][MAX_RES];

/**
 * @brief 安全序列数组
 * @details 存储找到的安全序列
 * @note SafeSeq[k] = 进程号，表示第k个执行的进程
 */
extern int SafeSeq[MAX_PROC];

/**
 * @brief 实际进程数量
 * @note 由用户输入或随机生成
 */
extern int proc_cnt;

/**
 * @brief 实际资源种类数量
 * @note 由用户输入或随机生成
 */
extern int res_cnt;

/* ==================== 函数声明 ==================== */

/**
 * @brief 系统初始化函数
 * @details 初始化系统资源数据，生成Max、Allocation矩阵，自动计算Need矩阵
 *
 * @param mode 初始化模式：0=手动输入，1=随机生成
 * @return 初始化是否成功
 *
 * @note Need[i][j] = Max[i][j] - Allocation[i][j]
 */
bool init_system(int mode);

/**
 * @brief 手动输入参数
 * @details 用户手动输入进程数、资源种类、各类资源总量
 *
 * @return 输入是否成功
 *
 * @note 会进行输入合法性校验
 */
bool manual_input(void);

/**
 * @brief 随机生成参数
 * @details 系统自动随机生成进程数、资源种类和资源数据
 *
 * @return 生成是否成功
 *
 * @note 确保生成的参数符合银行家算法约束
 */
bool random_generate(void);

/**
 * @brief 输入合法性校验
 * @details 校验用户输入的参数是否合法
 *
 * @param value 待校验的值
 * @param min 最小值
 * @param max 最大值
 * @return 是否合法
 *
 * @note 检查负数、零值、越界等情况
 */
bool validate_input(int value, int min, int max);

/**
 * @brief 打印所有矩阵数据
 * @details 格式化输出Available、Max、Allocation、Need四个核心矩阵
 *
 * @note 便于用户查看当前系统状态
 */
void print_data(void);

/**
 * @brief 安全检测函数（核心算法）
 * @details 判定当前系统状态是否安全，寻找安全序列
 *
 * @return 安全序列长度（>0表示安全，0表示不安全）
 *
 * @algorithm
 * 1. 复制Available为Work向量，初始化Finish[]为false
 * 2. 循环查找：若存在Finish[i]=false且Need[i]<=Work
 * 3. 则Work=Work+Allocation[i]，Finish[i]=true
 * 4. 重复步骤2直到没有进程满足条件
 * 5. 若所有Finish[i]=true，则存在安全序列
 */
int is_safe(void);

/**
 * @brief 资源申请函数
 * @details 处理进程的资源申请请求，执行两步校验和安全检测
 *
 * @param pid 申请资源的进程号
 * @param request 资源申请向量
 * @return 申请结果：
 *         -1: 非法申请（超出需求）
 *         -2: 资源不足
 *          0: 分配后系统不安全
 *          1: 分配成功
 *
 * @note 包含预分配和回滚机制
 */
int request_resources(int pid, const int request[]);

/**
 * @brief 资源释放函数
 * @details 进程完成后释放其占有的所有资源
 *
 * @param pid 释放资源的进程号
 * @return 是否成功
 *
 * @note 释放后更新Available、Allocation、Need
 */
bool release_resources(int pid);

/**
 * @brief 计算Need矩阵
 * @details 根据Max和Allocation自动计算Need矩阵
 *
 * @note Need[i][j] = Max[i][j] - Allocation[i][j]
 */
void calculate_need(void);

/**
 * @brief 显示当前系统状态
 * @details 打印系统当前的资源分配状态
 *
 * @note 包含进程信息和资源信息
 */
void show_system_status(void);

/**
 * @brief 获取进程名称
 * @details 根据进程号返回进程名称字符串
 *
 * @param pid 进程号
 * @return 进程名称字符串
 *
 * @note 格式为 "P0", "P1" 等
 */
const char* get_process_name(int pid);

/**
 * @brief 写入日志文件
 * @details 将操作记录写入本地日志文件
 *
 * @param format 格式化字符串
 * @param ... 可变参数
 *
 * @note 包含时间戳，便于追溯审计
 */
void write_log(const char* format, ...);

/**
 * @brief 打印安全序列
 * @details 输出找到的安全序列或安全提示
 *
 * @param safe_length 安全序列长度
 *
 * @note 若safe_length>0则输出序列，否则输出不安全提示
 */
void print_safe_sequence(int safe_length);

/**
 * @brief 显示帮助信息
 * @details 打印程序使用说明
 */
void show_help(void);

/**
 * @brief 清理日志文件
 * @details 清空日志文件内容
 *
 * @note 用于开始新的测试会话
 */
void clear_log(void);

#endif /* BANKER_H */
