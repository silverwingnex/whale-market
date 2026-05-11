/* main.c
 * WhaleMarket 命令行交易平台 — 主入口
 *
 * ── 启动流程 ──
 * 1. 初始化全局数组（清零）
 * 2. 解析命令行参数获取数据目录
 * 3. 加载数据文件
 * 4. 进入主菜单循环
 * 5. 退出时自动保存
 *
 * ── 编译方式 ──
 *   gcc -std=c99 -Wall -Wextra -I include -DWHALE_IMPLEMENTATION src/main.c -o bin/whale
 *
 * ── 命令行参数 ──
 *   ./whale [数据目录]
 *   未指定时默认使用当前工作目录下的 data/
 */

#include <stdio.h>
#include <string.h>
#include "whale_menu.h"

/* ============================================================
 * 全局变量定义
 * ============================================================ */

User  users[MAX_USERS];
Goods goods[MAX_GOODS];
Order orders[MAX_ORDERS];
int   g_current_user = 0;
char  g_data_dir[256] = "data";

/* ============================================================
 * 程序入口
 * ============================================================ */

int main(int argc, char *argv[])
{
    /* 清零全局数组 */
    memset(users,  0, sizeof(users));
    memset(goods,  0, sizeof(goods));
    memset(orders, 0, sizeof(orders));

    /* 解析数据目录参数 */
    if (argc >= 2) {
        util_strcpy_safe(g_data_dir, argv[1], sizeof(g_data_dir));
    }

    /* 加载数据 */
    printf("  🐋 WhaleMarket 交易平台 v1.0\n");
    printf("  ─────────────────────────────\n");
    printf("  加载数据文件...\n");
    file_load_all(g_data_dir);
    printf("  数据目录: %s\n", g_data_dir);
    printf("  ─────────────────────────────\n");

    /* 进入主菜单 */
    main_loop();

    /* 退出时保存 */
    printf("\n  保存数据...\n");
    file_save_all(g_data_dir);
    printf("  数据保存完成\n");

    return 0;
}