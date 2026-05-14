/* whale_menu.h
 * WhaleMarket 菜单系统模块
 *
 * ── 状态机 ──
 *   ┌──────────────────────────────────────────────────────────┐
 *   │  main_loop()  主菜单                                     │
 *   │  ┌─────────────────────────────────────────────────────┐ │
 *   │  │ 1. 登录    2. 注册    3. 浏览商品    4. 搜索商品  0.退出│ │
 *   │  └─────────────────────────────────────────────────────┘ │
 *   │                    │ (登录成功)                           │
 *   │                    ▼                                      │
 *   │  buyer_menu()  买家菜单                                  │
 *   │  ┌─────────────────────────────────────────────────────┐ │
 *   │  │ 1.浏览 2.搜索 3.购买 4.我的订单 5.取消订单 6.支付    │ │
 *   │  │ 7.确认收货 8.我的商品 9.添加商品 10.修改商品        │ │
 *   │  │ 11.上下架商品 0.注销                                 │ │
 *   │  └─────────────────────────────────────────────────────┘ │
 *   │                    │ (管理员登录)                            │
 *   │                    ▼                                      │
 *   │  admin_menu()  管理员菜单                                │
 *   │  ┌─────────────────────────────────────────────────────┐ │
 *   │  │ 1.用户管理 2.所有商品 3.所有订单 4.商品搜索         │ │
 *   │  │ 5.禁用/启用用户 0.注销                              │ │
 *   │  └─────────────────────────────────────────────────────┘ │
 *   └──────────────────────────────────────────────────────────┘
 *
 * ── 设计核心 ──
 * 1. main_loop 同时是主菜单 ↺ 循环入口
 * 2. 菜单函数内部自包含循环，返回后回到 main_loop
 * 3. 每次操作后自动保存文件（file_save_all)
 *
 * ── 屏幕布局约定 ──
 *   屏幕顶部：系统标题 + 当前登录用户
 *   中间：    操作选项
 *   底部：    提示输入
 */

#ifndef WHALE_MENU_H
#define WHALE_MENU_H

#include <stdio.h>
#include <stdlib.h>
#include "whale_types.h"
#include "whale_user.h"
#include "whale_goods.h"
#include "whale_order.h"
#include "whale_file.h"

/* ============================================================
 * 全局变量声明（whale_types.h 中 #ifdef WHALE_IMPLEMENTATION 内为确定定义，
 * 被 main.c 通过 #include 包含后实例化）
 * 可以不写，反正是单文件编译，但养成防御性编程的习惯
 * ============================================================ */

extern User  users[MAX_USERS];
extern Goods goods[MAX_GOODS];
extern Order orders[MAX_ORDERS];
extern int   g_current_user;     /* 当前登录用户的 user_id, 0=未登录 */
extern char  g_data_dir[256];    /* 数据文件目录路径 */

/* ============================================================
 * 函数声明
 * ============================================================ */

void menu_print_header(const char *title);
void menu_press_any_key(void);
void menu_flush_stdin(void);
void main_loop(void);
void buyer_menu(void);
void admin_menu(void);

/* ============================================================
 * 实现部分
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* ---------- menu_print_header ----------
 * 打印统一的屏幕头部
 */
void menu_print_header(const char *title)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════════╗\n");
    printf("  ║        🐋 WhaleMarket 交易平台              ║\n");
    printf("  ╠══════════════════════════════════════════════╣\n");

    if (g_current_user > 0) {
        int idx = g_current_user - 1;
        const char *role = users[idx].role ? "管理员" : "买家";
        printf("  ║  用户: %-15s  (%s)              ║\n",
               users[idx].username, role);
    }

    printf("  ╚══════════════════════════════════════════════╝\n");

    if (title != NULL)
        printf("\n  >>> %s <<<\n\n", title);
}

/* ---------- menu_press_any_key ----------
 * 等待用户按键继续
 */
void menu_press_any_key(void)
{
    printf("\n  按 Enter 键继续...");
    menu_flush_stdin();
}

/* ---------- menu_flush_stdin ----------
 * 清空 stdin（用于菜单 select 后残留的换行）
 */
void menu_flush_stdin(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/* ---------- main_loop ----------
 * 主菜单循环
 * 未登录状态可访问：
 *   1. 登录
 *   2. 注册
 *   3. 浏览商品（只读）
 *   4. 搜索商品
 *   0. 退出
 */
void main_loop(void)
{
    int choice;

    do {
        menu_print_header("主菜单");

        printf("    [1] 登录\n");
        printf("    [2] 注册新用户\n");
        printf("    [3] 浏览商品\n");
        printf("    [4] 搜索商品\n");
        printf("    [0] 退出系统\n\n");

        printf("  请输入选项: ");
        if (scanf("%d", &choice) != 1) {
            printf("  输入无效\n");
            menu_flush_stdin();
            continue;
        }
        menu_flush_stdin();

        switch (choice) {
            case 1: {
                char username[MAX_USERNAME];
                char password[MAX_PASSWORD];

                printf("\n  用户名: ");
                if (fgets(username, sizeof(username), stdin) == NULL) break;
                size_t ulen = strlen(username);
                if (ulen > 0 && username[ulen-1] == '\n') username[ulen-1] = '\0';

                printf("  密码: ");
                if (fgets(password, sizeof(password), stdin) == NULL) break;
                size_t plen = strlen(password);
                if (plen > 0 && password[plen-1] == '\n') password[plen-1] = '\0';

                int ret = user_login(username, password);
                if (ret > 0) {
                    g_current_user = ret;
                    printf("  ✅ 登录成功！欢迎回来，%s\n", username);

                    /* 进入对应子菜单 */
                    int idx = g_current_user - 1;
                    if (users[idx].role == 1)
                        admin_menu();
                    else
                        buyer_menu();
                } else {
                    switch (ret) {
                        case ERR_USER_NOT_FOUND:      printf("  ❌ 用户不存在\n"); break;
                        case ERR_USER_PASSWORD_WRONG: printf("  ❌ 密码错误\n"); break;
                        case ERR_USER_DISABLED:       printf("  ❌ 账户已被禁用\n"); break;
                        default:                      printf("  ❌ 登录失败（错误码: %d）\n", ret); break;
                    }
                    menu_press_any_key();
                }
                break;
            }

            case 2: {
                char username[MAX_USERNAME];
                char password[MAX_PASSWORD];

                printf("\n  请输入用户名: ");
                if (fgets(username, sizeof(username), stdin) == NULL) break;
                size_t ulen = strlen(username);
                if (ulen > 0 && username[ulen-1] == '\n') username[ulen-1] = '\0';

                printf("  请输入密码（至少6位）: ");
                if (fgets(password, sizeof(password), stdin) == NULL) break;
                size_t plen = strlen(password);
                if (plen > 0 && password[plen-1] == '\n') password[plen-1] = '\0';

                int ret = user_register(username, password, 0);
                if (ret > 0) {
                    printf("  ✅ 注册成功！你的用户 ID 是 %d\n", ret);
                    file_save_all(g_data_dir);
                } else {
                    switch (ret) {
                        case ERR_USERNAME_INVALID:    printf("  ❌ 用户名不合法（字母/数字/下划线，不能数字开头）\n"); break;
                        case ERR_PASSWORD_INVALID:    printf("  ❌ 密码不合法（至少6位，可见字符）\n"); break;
                        case ERR_USER_EXISTS:         printf("  ❌ 用户名已存在\n"); break;
                        case ERR_USER_MAX_REACHED:    printf("  ❌ 用户数量已达上限（%d）\n", MAX_USERS); break;
                        default:                      printf("  ❌ 注册失败（错误码: %d）\n", ret); break;
                    }
                }
                menu_press_any_key();
                break;
            }

            case 3:
                goods_list_available();
                menu_press_any_key();
                break;

            case 4: {
                char keyword[MAX_GOODS_NAME];
                printf("\n  请输入搜索关键字: ");
                if (fgets(keyword, sizeof(keyword), stdin) != NULL) {
                    size_t klen = strlen(keyword);
                    if (klen > 0 && keyword[klen-1] == '\n') keyword[klen-1] = '\0';
                    goods_search(keyword);
                }
                menu_press_any_key();
                break;
            }

            case 0:
                printf("\n  👋 感谢使用 WhaleMarket！再见！\n");
                return;

            default:
                printf("  无效选项，请重新选择\n");
                menu_press_any_key();
                break;
        }

        /* 从子菜单返回后 g_current_user 可能为 0 */
    } while (1);
}

/* ---------- buyer_menu ----------
 * 买家/卖家菜单
 *
 * 混合模式：每个用户既是买家也是卖家
 * 功能分区:
 *   ─ 买家操作: 浏览、搜索、购买、我的订单、取消订单、支付、确认收货
 *   ─ 卖家操作: 我的商品、添加商品、修改商品、上下架
 */
void buyer_menu(void)
{
    int choice;

    do {
        menu_print_header("用户面板");

        printf("  ── 买家功能 ──\n");
        printf("    [1]  浏览商品\n");
        printf("    [2]  搜索商品\n");
        printf("    [3]  购买商品\n");
        printf("    [4]  我的订单\n");
        printf("    [5]  取消订单（待支付）\n");
        printf("    [6]  支付订单\n");
        printf("    [7]  确认收货\n");
        printf("\n");
        printf("  ── 卖家功能 ──\n");
        printf("    [8]  我的商品\n");
        printf("    [9]  添加商品\n");
        printf("    [10] 修改商品\n");
        printf("    [11] 上架/下架商品\n");
        printf("\n");
        printf("    [0]  注销返回\n\n");

        printf("  请输入选项: ");
        if (scanf("%d", &choice) != 1) {
            printf("  输入无效\n");
            menu_flush_stdin();
            continue;
        }
        menu_flush_stdin();

        switch (choice) {
            case 1:
                goods_list_available();
                menu_press_any_key();
                break;

            case 2: {
                char keyword[MAX_GOODS_NAME];
                printf("\n  请输入搜索关键字: ");
                if (fgets(keyword, sizeof(keyword), stdin) != NULL) {
                    size_t klen = strlen(keyword);
                    if (klen > 0 && keyword[klen-1] == '\n') keyword[klen-1] = '\0';
                    goods_search(keyword);
                }
                menu_press_any_key();
                break;
            }

            case 3: {
                int goods_id, quantity;

                goods_list_available();

                printf("\n  请输入商品 ID: ");
                if (scanf("%d", &goods_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                printf("  请输入购买数量: ");
                if (scanf("%d", &quantity) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = order_create(g_current_user, goods_id, quantity);
                if (ret > 0) {
                    printf("  ✅ 下单成功！订单 ID: %d\n", ret);
                    file_save_all(g_data_dir);
                } else {
                    switch (ret) {
                        case ERR_GOODS_NOT_FOUND:       printf("  ❌ 商品不存在\n"); break;
                        case ERR_GOODS_INACTIVE:        printf("  ❌ 商品已下架\n"); break;
                        case ERR_GOODS_OUT_OF_STOCK:    printf("  ❌ 库存不足\n"); break;
                        case ERR_ORDER_QUANTITY_INVALID:printf("  ❌ 数量无效\n"); break;
                        case ERR_ORDER_MAX_REACHED:     printf("  ❌ 订单数量已达上限\n"); break;
                        case ERR_PERMISSION_DENIED:     printf("  ❌ 不能购买自己的商品\n"); break;
                        default:                        printf("  ❌ 下单失败（错误码: %d）\n", ret); break;
                    }
                }
                menu_press_any_key();
                break;
            }

            case 4:
                order_list_by_buyer(g_current_user);
                menu_press_any_key();
                break;

            case 5: {
                int order_id;
                printf("\n  请输入要取消的订单 ID: ");
                if (scanf("%d", &order_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = order_cancel(order_id, g_current_user);
                if (ret == ERR_SUCCESS) {
                    printf("  ✅ 订单已取消\n");
                    file_save_all(g_data_dir);
                } else {
                    switch (ret) {
                        case ERR_ORDER_NOT_FOUND:      printf("  ❌ 订单不存在\n"); break;
                        case ERR_ORDER_NOT_YOURS:       printf("  ❌ 这不是你的订单\n"); break;
                        case ERR_ORDER_CANNOT_CANCEL:  printf("  ❌ 该订单状态不可取消\n"); break;
                        default:                        printf("  ❌ 取消失败（错误码: %d）\n", ret); break;
                    }
                }
                menu_press_any_key();
                break;
            }

            case 6: {
                int order_id;
                printf("\n  请输入要支付的订单 ID: ");
                if (scanf("%d", &order_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = order_pay(order_id, g_current_user);
                if (ret == ERR_SUCCESS) {
                    printf("  ✅ 支付成功\n");
                    file_save_all(g_data_dir);
                } else {
                    switch (ret) {
                        case ERR_ORDER_NOT_FOUND:      printf("  ❌ 订单不存在\n"); break;
                        case ERR_ORDER_NOT_YOURS:       printf("  ❌ 这不是你的订单\n"); break;
                        case ERR_ORDER_INVALID_STATUS: printf("  ❌ 该订单无法支付（非待支付状态）\n"); break;
                        default:                        printf("  ❌ 支付失败（错误码: %d）\n", ret); break;
                    }
                }
                menu_press_any_key();
                break;
            }

            case 7: {
                int order_id;
                printf("\n  请输入要确认收货的订单 ID: ");
                if (scanf("%d", &order_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = order_complete(order_id, g_current_user);
                if (ret == ERR_SUCCESS) {
                    printf("  ✅ 已确认收货\n");
                    file_save_all(g_data_dir);
                } else {
                    switch (ret) {
                        case ERR_ORDER_NOT_FOUND:      printf("  ❌ 订单不存在\n"); break;
                        case ERR_ORDER_NOT_YOURS:       printf("  ❌ 这不是你的订单\n"); break;
                        case ERR_ORDER_INVALID_STATUS: printf("  ❌ 该订单无法确认收货（非已发货状态）\n"); break;
                        default:                        printf("  ❌ 确认失败（错误码: %d）\n", ret); break;
                    }
                }
                menu_press_any_key();
                break;
            }

            case 8:
                goods_list_by_seller(g_current_user);
                menu_press_any_key();
                break;

            case 9: {
                char name[MAX_GOODS_NAME];
                int price_yuan, stock;

                printf("\n  商品名: ");
                if (fgets(name, sizeof(name), stdin) == NULL) break;
                size_t nlen = strlen(name);
                if (nlen > 0 && name[nlen-1] == '\n') name[nlen-1] = '\0';

                printf("  价格（元，例如输入 99.50）: ");
                double price_f;
                if (scanf("%lf", &price_f) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                price_yuan = (int)(price_f * 100.0 + 0.5);  /* 四舍五入到分 */

                printf("  库存数量: ");
                if (scanf("%d", &stock) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = goods_add(g_current_user, name, price_yuan, stock);
                if (ret > 0) {
                    printf("  ✅ 商品添加成功！商品 ID: %d\n", ret);
                    file_save_all(g_data_dir);
                } else {
                    switch (ret) {
                        case ERR_GOODS_NAME_INVALID:  printf("  ❌ 商品名不合法（不能含逗号）\n"); break;
                        case ERR_GOODS_PRICE_INVALID: printf("  ❌ 价格或库存无效\n"); break;
                        case ERR_GOODS_MAX_REACHED:   printf("  ❌ 商品数量已达上限\n"); break;
                        default:                       printf("  ❌ 添加失败（错误码: %d）\n", ret); break;
                    }
                }
                menu_press_any_key();
                break;
            }

            case 10: {
                int goods_id, price_yuan, stock;
                char name[MAX_GOODS_NAME];

                goods_list_by_seller(g_current_user);

                printf("\n  请输入要修改的商品 ID: ");
                if (scanf("%d", &goods_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                /* 确认所有权 */
                int g_idx = goods_find_by_id(goods_id);
                if (g_idx < 0 || goods[g_idx].seller_id != g_current_user) {
                    printf("  ❌ 这不是你的商品\n");
                    menu_press_any_key();
                    break;
                }

                printf("  新名称（留空不修改）: ");
                if (fgets(name, sizeof(name), stdin) == NULL) break;
                size_t nlen = strlen(name);
                if (nlen > 0 && name[nlen-1] == '\n') name[nlen-1] = '\0';

                printf("  新价格（元，-1 不修改）: ");
                double price_f;
                if (scanf("%lf", &price_f) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();
                price_yuan = (int)(price_f * 100.0 + 0.5);

                printf("  新库存数量（-1 不修改）: ");
                if (scanf("%d", &stock) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = goods_update(goods_id,
                                       (name[0] != '\0') ? name : NULL,
                                       (price_yuan >= 0) ? price_yuan : -1,
                                       (stock >= 0) ? stock : -1,
                                       -1);  /* 不修改状态 */
                if (ret == ERR_SUCCESS) {
                    printf("  ✅ 商品修改成功\n");
                    file_save_all(g_data_dir);
                } else {
                    printf("  ❌ 修改失败（错误码: %d）\n", ret);
                }
                menu_press_any_key();
                break;
            }

            case 11: {
                int goods_id, is_active;

                goods_list_by_seller(g_current_user);

                printf("\n  请输入商品 ID: ");
                if (scanf("%d", &goods_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                /* 确认所有权 */
                int g_idx = goods_find_by_id(goods_id);
                if (g_idx < 0 || goods[g_idx].seller_id != g_current_user) {
                    printf("  ❌ 这不是你的商品\n");
                    menu_press_any_key();
                    break;
                }

                printf("  操作: 1=上架, 0=下架: ");
                if (scanf("%d", &is_active) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = goods_set_active(goods_id, is_active);
                if (ret == ERR_SUCCESS) {
                    printf("  ✅ 操作成功\n");
                    file_save_all(g_data_dir);
                } else {
                    printf("  ❌ 操作失败（错误码: %d）\n", ret);
                }
                menu_press_any_key();
                break;
            }

            case 0:
                printf("\n  已注销\n");
                g_current_user = 0;
                return;

            default:
                printf("  无效选项，请重新选择\n");
                menu_press_any_key();
                break;
        }

        /* 检查用户是否被管理员禁用 */
        if (g_current_user > 0) {
            int idx = g_current_user - 1;
            if (!users[idx].is_active) {
                printf("\n  ⚠️ 你的账户已被管理员禁用，已强制注销\n");
                g_current_user = 0;
                return;
            }
        }

    } while (g_current_user > 0);
}

/* ---------- admin_menu ----------
 * 管理员菜单
 */
void admin_menu(void)
{
    int choice;

    do {
        menu_print_header("管理员面板");

        printf("    [1] 用户管理（查看所有用户）\n");
        printf("    [2] 所有商品（含下架）\n");
        printf("    [3] 所有订单\n");
        printf("    [4] 搜索商品\n");
        printf("    [5] 禁用/启用用户\n");
        printf("\n");
        printf("    [0] 注销返回\n\n");

        printf("  请输入选项: ");
        if (scanf("%d", &choice) != 1) {
            printf("  输入无效\n");
            menu_flush_stdin();
            continue;
        }
        menu_flush_stdin();

        switch (choice) {
            case 1:
                user_list_all();
                menu_press_any_key();
                break;

            case 2:
                goods_list_all();
                menu_press_any_key();
                break;

            case 3:
                order_list_all();
                menu_press_any_key();
                break;

            case 4: {
                char keyword[MAX_GOODS_NAME];
                printf("\n  请输入搜索关键字: ");
                if (fgets(keyword, sizeof(keyword), stdin) != NULL) {
                    size_t klen = strlen(keyword);
                    if (klen > 0 && keyword[klen-1] == '\n') keyword[klen-1] = '\0';
                    goods_search(keyword);
                }
                menu_press_any_key();
                break;
            }

            case 5: {
                int target_id, active_flag;

                user_list_all();

                printf("\n  请输入目标用户 ID: ");
                if (scanf("%d", &target_id) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                /* 不能操作自己 */
                if (target_id == g_current_user) {
                    printf("  ❌ 不能禁用/启用自己\n");
                    menu_press_any_key();
                    break;
                }

                printf("  操作: 1=启用, 0=禁用: ");
                if (scanf("%d", &active_flag) != 1) { menu_flush_stdin(); break; }
                menu_flush_stdin();

                int ret = user_set_active(target_id, active_flag);
                if (ret == ERR_SUCCESS) {
                    printf("  ✅ 操作成功\n");
                    file_save_all(g_data_dir);
                } else {
                    printf("  ❌ 操作失败（错误码: %d）\n", ret);
                }
                menu_press_any_key();
                break;
            }

            case 0:
                printf("\n  已注销\n");
                g_current_user = 0;
                return;

            default:
                printf("  无效选项，请重新选择\n");
                menu_press_any_key();
                break;
        }
    } while (g_current_user > 0);
}

#endif /* WHALE_IMPLEMENTATION */
#endif /* WHALE_MENU_H */