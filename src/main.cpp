/**
 * @file main.cpp
 * @brief 银行家算法主程序入口
 *
 * 本程序实现了一个完整的银行家算法死锁避免系统，支持：
 * - 系统初始化（手动/随机）
 * - 资源申请与分配
 * - 资源释放
 * - 安全状态检测
 * - 操作日志记录
 *
 * @author Banker Project Team
 * @date 2024
 */

#include "banker.h"
#include <iostream>
#include <iomanip>
#include <sstream>

/* ==================== 常量定义 ==================== */

/** 程序版本号 */
#define VERSION "1.0"

/** 程序标题 */
#define PROGRAM_TITLE "银行家算法 - 死锁避免演示系统"

/* ==================== 菜单函数 ==================== */

/**
 * @brief 显示主菜单
 * @details 打印主菜单选项
 */
void show_main_menu(void) {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║            %-46s║\n", PROGRAM_TITLE);
    printf("╠═══════════════════════════════════════════════════════════╣\n");
    printf("║  1. 初始化系统（手动输入参数）                         ║\n");
    printf("║  2. 初始化系统（随机生成参数）                         ║\n");
    printf("║  3. 资源申请                                           ║\n");
    printf("║  4. 资源释放                                           ║\n");
    printf("║  5. 查看系统状态                                        ║\n");
    printf("║  6. 安全状态检测                                        ║\n");
    printf("║  7. 查看帮助                                            ║\n");
    printf("║  8. 清空日志                                            ║\n");
    printf("║  0. 退出程序                                            ║\n");
    printf("╚═══════════════════════════════════════════════════════════╝\n");
    printf("\n请输入选项: ");
}

/**
 * @brief 安全读取整数输入
 * @details 从标准输入读取整数，支持错误处理
 *
 * @return 读取的整数值
 */
int read_int_input(void) {
    std::string input;
    std::getline(std::cin, input);

    /** 移除空白字符 */
    input.erase(0, input.find_first_not_of(" \t\n\r"));
    input.erase(input.find_last_not_of(" \t\n\r") + 1);

    /** 检查是否为空 */
    if (input.empty()) {
        return -1;
    }

    /** 检查是否包含非数字字符（允许负号） */
    for (size_t i = 0; i < input.length(); i++) {
        if (i == 0 && input[i] == '-') continue;
        if (!isdigit(input[i])) {
            return -1;
        }
    }

    return std::stoi(input);
}

/**
 * @brief 显示子菜单：资源申请
 * @details 处理资源申请的交互流程
 */
void handle_resource_request(void) {
    if (proc_cnt == 0) {
        printf("\n[错误] 系统未初始化，请先初始化系统！\n");
        return;
    }

    printf("\n========== 资源申请 ==========\n");
    printf("当前进程数: %d, 资源种类: %d\n", proc_cnt, res_cnt);

    /** 输入进程号 */
    printf("\n请输入申请资源的进程号 (0-%d): ", proc_cnt - 1);
    int pid = read_int_input();

    if (pid < 0 || pid >= proc_cnt) {
        printf("[错误] 无效的进程号！\n");
        return;
    }

    /** 显示进程当前状态 */
    printf("\n进程 P%d 当前状态:\n", pid);
    printf("  已分配: ");
    for (int j = 0; j < res_cnt; j++) {
        printf("R%d=%d ", j, Allocation[pid][j]);
    }
    printf("\n");
    printf("  剩余需求: ");
    for (int j = 0; j < res_cnt; j++) {
        printf("R%d=%d ", j, Need[pid][j]);
    }
    printf("\n");

    /** 输入申请数量 */
    int request[MAX_RES];
    printf("\n请输入各类资源的申请数量:\n");
    for (int j = 0; j < res_cnt; j++) {
        printf("  资源 R%d (最大可申请: %d): ", j, Need[pid][j]);
        request[j] = read_int_input();

        if (request[j] < 0) {
            printf("[错误] 无效的输入！\n");
            return;
        }
    }

    /** 调用资源申请函数 */
    int result = request_resources(pid, request);

    /** 处理结果 */
    printf("\n");
    switch (result) {
        case 1:
            printf("✓ 资源申请成功！\n");
            break;
        case 0:
            printf("✗ 资源申请失败：系统不安全\n");
            break;
        case -1:
            printf("✗ 资源申请失败：非法申请（超出需求）\n");
            break;
        case -2:
            printf("✗ 资源申请失败：资源不足\n");
            break;
        default:
            printf("✗ 未知错误\n");
            break;
    }
}

/**
 * @brief 显示子菜单：资源释放
 * @details 处理资源释放的交互流程
 */
void handle_resource_release(void) {
    if (proc_cnt == 0) {
        printf("\n[错误] 系统未初始化，请先初始化系统！\n");
        return;
    }

    printf("\n========== 资源释放 ==========\n");
    printf("当前进程数: %d\n", proc_cnt);

    /** 显示各进程状态 */
    printf("\n进程状态列表:\n");
    for (int i = 0; i < proc_cnt; i++) {
        bool is_completed = true;
        for (int j = 0; j < res_cnt; j++) {
            if (Need[i][j] != 0) {
                is_completed = false;
                break;
            }
        }

        if (is_completed) {
            printf("  P%d: [已完成]\n", i);
        } else {
            printf("  P%d: [进行中] Need=(", i);
            for (int j = 0; j < res_cnt; j++) {
                printf("%d", Need[i][j]);
                if (j < res_cnt - 1) printf(",");
            }
            printf(")\n");
        }
    }

    /** 输入进程号 */
    printf("\n请输入释放资源的进程号 (0-%d): ", proc_cnt - 1);
    int pid = read_int_input();

    if (pid < 0 || pid >= proc_cnt) {
        printf("[错误] 无效的进程号！\n");
        return;
    }

    /** 调用资源释放函数 */
    if (release_resources(pid)) {
        printf("\n✓ 资源释放成功！\n");
        print_data();
    } else {
        printf("\n✗ 资源释放失败！\n");
    }
}

/**
 * @brief 处理安全状态检测
 * @details 调用安全检测算法并显示结果
 */
void handle_safety_check(void) {
    if (proc_cnt == 0) {
        printf("\n[错误] 系统未初始化，请先初始化系统！\n");
        return;
    }

    printf("\n========== 安全状态检测 ==========\n");
    printf("正在检测系统安全性...\n");

    write_log("执行安全状态检测");

    int safe_length = is_safe();

    printf("\n");
    if (safe_length > 0) {
        printf("✓ 系统处于安全状态！\n");
        printf("\n安全序列: ");
        for (int i = 0; i < safe_length; i++) {
            printf("P%d", SafeSeq[i]);
            if (i < safe_length - 1) {
                printf(" -> ");
            }
        }
        printf("\n");

        write_log("系统安全，安全序列长度: %d", safe_length);
    } else {
        printf("✗ 系统处于不安全状态！\n");
        printf("警告：当前状态可能导致死锁！\n");

        write_log("系统不安全，存在死锁风险");
    }

    printf("\n当前资源状态:\n");
    print_data();
}

/* ==================== 主程序 ==================== */

/**
 * @brief 主函数
 * @details 程序入口，处理用户交互
 *
 * @return 程序退出码
 */
int main(void) {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║                                                           ║\n");
    printf("║        操作系统课程设计：银行家算法实现死锁避免              ║\n");
    printf("║                                                           ║\n");
    printf("║        适用专业：信息安全                                  ║\n");
    printf("║        开发环境：Ubuntu 22.04 LTS + C++                   ║\n");
    printf("║                                                           ║\n");
    printf("╚═══════════════════════════════════════════════════════════╝\n");

    /** 显示欢迎信息 */
    printf("\n欢迎使用银行家算法死锁避免演示系统！\n");
    printf("本系统演示操作系统中的银行家算法，用于避免死锁。\n");
    printf("请先初始化系统后再进行资源申请操作。\n");
    printf("输入 '7' 可查看详细帮助信息。\n");

    /** 主循环 */
    bool running = true;
    while (running) {
        show_main_menu();

        int choice = read_int_input();

        switch (choice) {
            case 1:
                /** 手动初始化 */
                if (init_system(0)) {
                    printf("\n✓ 系统初始化成功！\n");
                    print_data();
                } else {
                    printf("\n✗ 系统初始化失败！\n");
                }
                break;

            case 2:
                /** 随机初始化 */
                if (init_system(1)) {
                    printf("\n✓ 系统初始化成功！\n");
                    print_data();
                } else {
                    printf("\n✗ 系统初始化失败！\n");
                }
                break;

            case 3:
                /** 资源申请 */
                handle_resource_request();
                break;

            case 4:
                /** 资源释放 */
                handle_resource_release();
                break;

            case 5:
                /** 查看系统状态 */
                if (proc_cnt == 0) {
                    printf("\n[错误] 系统未初始化！\n");
                } else {
                    show_system_status();
                    print_data();
                }
                break;

            case 6:
                /** 安全状态检测 */
                handle_safety_check();
                break;

            case 7:
                /** 帮助 */
                show_help();
                break;

            case 8:
                /** 清空日志 */
                clear_log();
                printf("\n✓ 日志已清空！\n");
                break;

            case 0:
                /** 退出 */
                printf("\n感谢使用银行家算法演示系统！\n");
                printf("再见！\n");
                running = false;
                break;

            default:
                printf("\n[错误] 无效的选项，请重新输入！\n");
                break;
        }
    }

    write_log("程序正常退出");
    return 0;
}
