/* whale_user.h
 * WhaleMarket 用户管理模块
 *
 * ── 设计原则 ──
 * 1. user_id = 数组索引 + 1，直接映射
 * 2. 查找最优槽位：遍历返回第一个 user_id == 0 的
 * 3. 登录后返回 user_id，main.c 中维护 current_user
 *
 * ── 数组映射规则 ──
 *   user_id = i + 1,  其中 i 是 users[] 索引
 *   users[user_id-1] 直接定位
 *   遍历寻找空闲时：找 i 使得 users[i].user_id == 0
 */

#ifndef WHALE_USER_H
#define WHALE_USER_H

#include <string.h>
#include "whale_types.h"
#include "whale_util.h"

/* ============================================================
 * 函数声明
 * ============================================================ */

int  user_find_by_id(int user_id);
int  user_find_by_name(const char *username);
int  user_find_slot(void);
int  user_login(const char *username, const char *password);
int  user_register(const char *username, const char *password, int role);
void user_list_all(void);
int  user_set_active(int user_id, int is_active);

/* ============================================================
 * 实现部分
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* ---------- user_find_by_id ----------
 * 按 user_id 查找用户
 * 返回对应数组索引，未找到返回 -1
 */
int user_find_by_id(int user_id)
{
    if (!IS_VALID_USER_ID(user_id))
        return -1;

    int idx = user_id - 1;
    if (users[idx].user_id == user_id)
        return idx;

    return -1;
}

/* ---------- user_find_by_name ----------
 * 按用户名查找（不区分已删除槽位，只找 user_id > 0 的）
 * 返回数组索引，未找到返回 -1
 *
 * ⚠ 遍历整个数组，O(n)，但对 MAX_USERS=20 完全可接受
 */
int user_find_by_name(const char *username)
{
    if (username == NULL || username[0] == '\0')
        return -1;

    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].user_id == 0)
            continue;
        if (strcmp(users[i].username, username) == 0)
            return i;
    }

    return -1;
}

/* ---------- user_find_slot ----------
 * 查找一个空闲槽位
 * 返回数组索引，满员返回 -1
 */
int user_find_slot(void)
{
    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].user_id == 0)
            return i;
    }
    return -1;
}

/* ---------- user_login ----------
 * 用户登录
 * @username:  用户名
 * @password:  密码
 * @return:    user_id（成功），负数（错误码）
 *
 * 常见错误码：
 *   ERR_USER_NOT_FOUND     — 用户名不存在
 *   ERR_USER_PASSWORD_WRONG — 密码错误
 *   ERR_USER_DISABLED       — 用户被禁用
 */
int user_login(const char *username, const char *password)
{
    if (username == NULL || password == NULL)
        return ERR_NULL_POINTER;

    int idx = user_find_by_name(username);
    if (idx < 0)
        return ERR_USER_NOT_FOUND;

    if (strcmp(users[idx].password, password) != 0)
        return ERR_USER_PASSWORD_WRONG;

    if (!users[idx].is_active)
        return ERR_USER_DISABLED;

    return users[idx].user_id;  /* 返回正数 ID 表示成功 */
}

/* ---------- user_register ----------
 * 用户注册
 * @username:  用户名
 * @password:  密码
 * @role:      0=普通用户, 1=管理员
 * @return:    user_id（成功），负数（错误码）
 *
 * 注册流程：
 *   1. 校验用户名和密码合法性
 *   2. 检查用户名是否已存在
 *   3. 查找空闲槽位
 *   4. 写入
 */
int user_register(const char *username, const char *password, int role)
{
    if (username == NULL || password == NULL)
        return ERR_NULL_POINTER;

    /* 校验合法性 */
    if (!util_str_is_valid_username(username))
        return ERR_USERNAME_INVALID;

    if (!util_str_is_valid_password(password))
        return ERR_PASSWORD_INVALID;

    /* 查重 */
    if (user_find_by_name(username) >= 0)
        return ERR_USER_EXISTS;

    /* 找空位 */
    int slot = user_find_slot();
    if (slot < 0)
        return ERR_USER_MAX_REACHED;

    /* 写入 */
    int new_id = slot + 1;
    users[slot].user_id = new_id;
    util_strcpy_safe(users[slot].username, username, sizeof(users[slot].username));
    util_strcpy_safe(users[slot].password, password, sizeof(users[slot].password));
    users[slot].role      = role;
    users[slot].is_active = 1;

    return new_id;
}

/* ---------- user_list_all ----------
 * 列出所有已注册用户
 * 仅供管理员使用
 */
void user_list_all(void)
{
    int count = 0;

    printf("┌─────────┬─────────────────┬──────────┬──────────┐\n");
    printf("│ 用户ID  │ 用户名           │ 角色      │ 状态     │\n");
    printf("├─────────┼─────────────────┼──────────┼──────────┤\n");

    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].user_id == 0)
            continue;

        const char *role_str = users[i].role ? "管理员" : "买家";
        const char *status   = users[i].is_active ? "正常" : "禁用";

        printf("│ %-7d │ %-15s │ %-8s │ %s        │\n",
               users[i].user_id,
               users[i].username,
               role_str,
               status);
        count++;
    }

    printf("└─────────┴─────────────────┴──────────┴──────────┘\n");

    if (count == 0) {
        printf("  （暂无用户）\n");
    } else {
        printf("  共 %d 位用户\n", count);
    }
}

/* ---------- user_set_active ----------
 * 启用或禁用用户
 * @user_id:    目标用户 ID
 * @is_active:  0=禁用, 1=启用
 * @return:     ERR_SUCCESS 或错误码
 */
int user_set_active(int user_id, int is_active)
{
    int idx = user_find_by_id(user_id);
    if (idx < 0)
        return ERR_USER_NOT_FOUND;

    users[idx].is_active = is_active;
    return ERR_SUCCESS;
}

#endif /* WHALE_IMPLEMENTATION */
#endif /* WHALE_USER_H */