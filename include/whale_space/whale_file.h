/* whale_file.h
 * WhaleMarket 文件持久化模块
 *
 * ── 设计核心 ──
 * 1. CSV 文本文件，可读、可 diff、可 git 追踪
 * 2. 写入用 tmp + rename 保证原子性
 * 3. 读取用 fgets + sscanf 逐行解析，安全可控
 *
 * ── 文件格式 ──
 *   users.txt:  user_id,username,password,role,is_active
 *   goods.txt:  goods_id,name,price,stock,seller_id,is_active
 *   orders.txt: order_id,buyer_id,goods_id,quantity,total_price,status,order_time
 */

#ifndef WHALE_FILE_H
#define WHALE_FILE_H

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include "whale_types.h"
#include "whale_util.h"

/* ============================================================
 * 函数声明
 * ============================================================ */

int file_load_users(const char *path);
int file_save_users(const char *path);
int file_load_goods(const char *path);
int file_save_goods(const char *path);
int file_load_orders(const char *path);
int file_save_orders(const char *path);
int file_load_all(const char *data_dir);
int file_save_all(const char *data_dir);

/* ============================================================
 * 实现部分
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* ---------- 内部辅助：构建路径 ---------- */
static void build_path(char *buf, size_t size, const char *dir, const char *fname)
{
    /* snprintf 保证不溢出，并总是 \0 结尾 */
    snprintf(buf, size, "%s/%s", dir, fname);
}


/* ---------- 内部辅助：读 CSV 并解析 ----------
 * 读取一行，按逗号分割，将第 n 列复制到 out 缓冲区
 * 列索引从 1 开始
 */
static int parse_csv_field(const char *line, int field_index, char *out, size_t out_size)
{
    const char *p = line;
    int current = 1;

    /* 跳到第 field_index 个字段 */
    while (current < field_index) {
        p = strchr(p, ',');
        if (p == NULL)
            return ERR_FILE_CORRUPT;
        p++;  /* 跳过逗号 */
        current++;
    }

    /* 找字段结束（逗号或行尾） */
    const char *end = strchr(p, ',');
    if (end == NULL)
        end = p + strlen(p);

    /* 取出字段中的换行符 */
    const char *nl = strchr(p, '\n');
    if (nl != NULL && nl < end)
        end = nl;

    size_t len = (size_t)(end - p);
    if (len >= out_size)
        return ERR_FILE_CORRUPT;

    memcpy(out, p, len);
    out[len] = '\0';

    return ERR_SUCCESS;
}

/* ---------- 按索引从 CSV 行解析 int ---------- */
static int parse_csv_int(const char *line, int field_index, int *out)
{
    char buf[64];
    int ret = parse_csv_field(line, field_index, buf, sizeof(buf));
    if (ret != ERR_SUCCESS)
        return ret;

    if (sscanf(buf, "%d", out) != 1)
        return ERR_FILE_CORRUPT;

    return ERR_SUCCESS;
}

/* ============================================================
 * file_load_users
 * 格式: user_id,username,password,role,is_active
 * 第1行是表头，跳过
 * ============================================================ */
int file_load_users(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        /* 首次运行文件不存在是正常的 */
        if (errno == ENOENT)
            return ERR_SUCCESS;  /* 静默跳过 */
        return ERR_FILE_OPEN;
    }

    char line[LINE_BUF_SIZE];
    int line_no = 0;
    int loaded = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;

        /* 跳过表头（第1行）和空行 */
        if (line_no == 1 || line[0] == '\n' || line[0] == '\0')
            continue;

        /* 去除末尾换行 */
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r'))
            line[--len] = '\0';

        if (len == 0)
            continue;

        /* 解析字段 */
        int user_id, role, is_active;
        char username[MAX_USERNAME];
        char password[MAX_PASSWORD];

        if (parse_csv_int(line, 1, &user_id) != ERR_SUCCESS ||
            parse_csv_field(line, 2, username, sizeof(username)) != ERR_SUCCESS ||
            parse_csv_field(line, 3, password, sizeof(password)) != ERR_SUCCESS ||
            parse_csv_int(line, 4, &role) != ERR_SUCCESS ||
            parse_csv_int(line, 5, &is_active) != ERR_SUCCESS) {
            fclose(fp);
            return ERR_FILE_CORRUPT;
        }

        /* 写入数组 */
        if (user_id >= 1 && user_id <= MAX_USERS) {
            int idx = user_id - 1;
            users[idx].user_id   = user_id;
            util_strcpy_safe(users[idx].username, username, sizeof(users[idx].username));
            util_strcpy_safe(users[idx].password, password, sizeof(users[idx].password));
            users[idx].role      = role;
            users[idx].is_active = is_active;
            loaded++;
        }
    }

    fclose(fp);
    return ERR_SUCCESS;
}

/* ---------- file_save_users ---------- */
int file_save_users(const char *path)
{
    char tmp_path[LINE_BUF_SIZE];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (fp == NULL)
        return ERR_FILE_OPEN;

    /* 写表头 */
    fprintf(fp, "user_id,username,password,role,is_active\n");

    /* 写数据行 */
    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].user_id == 0)
            continue;
        fprintf(fp, "%d,%s,%s,%d,%d\n",
                users[i].user_id,
                users[i].username,
                users[i].password,
                users[i].role,
                users[i].is_active);
    }

    fclose(fp);

    /* 原子重命名 */
    if (rename(tmp_path, path) != 0)
        return ERR_FILE_RENAME;

    return ERR_SUCCESS;
}

/* ============================================================
 * file_load_goods / file_save_goods
 * 格式: goods_id,name,price,stock,seller_id,is_active
 * ============================================================ */
int file_load_goods(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) return ERR_SUCCESS;
        return ERR_FILE_OPEN;
    }

    char line[LINE_BUF_SIZE];
    int line_no = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;
        if (line_no == 1 || line[0] == '\n' || line[0] == '\0')
            continue;

        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;

        int goods_id, price, stock, seller_id, is_active;
        char name[MAX_GOODS_NAME];

        if (parse_csv_int(line, 1, &goods_id) != ERR_SUCCESS ||
            parse_csv_field(line, 2, name, sizeof(name)) != ERR_SUCCESS ||
            parse_csv_int(line, 3, &price) != ERR_SUCCESS ||
            parse_csv_int(line, 4, &stock) != ERR_SUCCESS ||
            parse_csv_int(line, 5, &seller_id) != ERR_SUCCESS ||
            parse_csv_int(line, 6, &is_active) != ERR_SUCCESS) {
            fclose(fp);
            return ERR_FILE_CORRUPT;
        }

        if (goods_id >= 1 && goods_id <= MAX_GOODS) {
            int idx = goods_id - 1;
            goods[idx].goods_id   = goods_id;
            util_strcpy_safe(goods[idx].name, name, sizeof(goods[idx].name));
            goods[idx].price      = price;
            goods[idx].stock      = stock;
            goods[idx].seller_id  = seller_id;
            goods[idx].is_active  = is_active;
        }
    }

    fclose(fp);
    return ERR_SUCCESS;
}

int file_save_goods(const char *path)
{
    char tmp_path[LINE_BUF_SIZE];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (fp == NULL) return ERR_FILE_OPEN;

    fprintf(fp, "goods_id,name,price,stock,seller_id,is_active\n");

    for (int i = 0; i < MAX_GOODS; i++) {
        if (goods[i].goods_id == 0) continue;
        fprintf(fp, "%d,%s,%d,%d,%d,%d\n",
                goods[i].goods_id, goods[i].name,
                goods[i].price, goods[i].stock,
                goods[i].seller_id, goods[i].is_active);
    }

    fclose(fp);

    if (rename(tmp_path, path) != 0)
        return ERR_FILE_RENAME;

    return ERR_SUCCESS;
}

/* ============================================================
 * file_load_orders / file_save_orders
 * 格式: order_id,buyer_id,goods_id,quantity,total_price,status,order_time
 * ============================================================ */
int file_load_orders(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) return ERR_SUCCESS;
        return ERR_FILE_OPEN;
    }

    char line[LINE_BUF_SIZE];
    int line_no = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_no++;
        if (line_no == 1 || line[0] == '\n' || line[0] == '\0')
            continue;

        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;

        int order_id, buyer_id, goods_id, quantity, total_price, status;
        char order_time[TIME_STR_LEN];

        if (parse_csv_int(line, 1, &order_id) != ERR_SUCCESS ||
            parse_csv_int(line, 2, &buyer_id) != ERR_SUCCESS ||
            parse_csv_int(line, 3, &goods_id) != ERR_SUCCESS ||
            parse_csv_int(line, 4, &quantity) != ERR_SUCCESS ||
            parse_csv_int(line, 5, &total_price) != ERR_SUCCESS ||
            parse_csv_int(line, 6, &status) != ERR_SUCCESS ||
            parse_csv_field(line, 7, order_time, sizeof(order_time)) != ERR_SUCCESS) {
            fclose(fp);
            return ERR_FILE_CORRUPT;
        }

        if (order_id >= 1 && order_id <= MAX_ORDERS) {
            int idx = order_id - 1;
            orders[idx].order_id    = order_id;
            orders[idx].buyer_id    = buyer_id;
            orders[idx].goods_id    = goods_id;
            orders[idx].quantity    = quantity;
            orders[idx].total_price = total_price;
            orders[idx].status      = status;
            util_strcpy_safe(orders[idx].order_time, order_time, sizeof(orders[idx].order_time));
        }
    }

    fclose(fp);
    return ERR_SUCCESS;
}

int file_save_orders(const char *path)
{
    char tmp_path[LINE_BUF_SIZE];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (fp == NULL) return ERR_FILE_OPEN;

    fprintf(fp, "order_id,buyer_id,goods_id,quantity,total_price,status,order_time\n");

    for (int i = 0; i < MAX_ORDERS; i++) {
        if (orders[i].order_id == 0) continue;
        fprintf(fp, "%d,%d,%d,%d,%d,%d,%s\n",
                orders[i].order_id, orders[i].buyer_id,
                orders[i].goods_id, orders[i].quantity,
                orders[i].total_price, orders[i].status,
                orders[i].order_time);
    }

    fclose(fp);

    if (rename(tmp_path, path) != 0)
        return ERR_FILE_RENAME;

    return ERR_SUCCESS;
}

/* ============================================================
 * file_load_all / file_save_all
 * ============================================================ */
int file_load_all(const char *data_dir)
{
    char path[LINE_BUF_SIZE];
    int ret;

    build_path(path, sizeof(path), data_dir, "users.txt");
    ret = file_load_users(path);
    if (ret != ERR_SUCCESS && ret != ERR_FILE_NOT_FOUND)
        return ret;

    build_path(path, sizeof(path), data_dir, "goods.txt");
    ret = file_load_goods(path);
    if (ret != ERR_SUCCESS && ret != ERR_FILE_NOT_FOUND)
        return ret;

    build_path(path, sizeof(path), data_dir, "orders.txt");
    ret = file_load_orders(path);
    if (ret != ERR_SUCCESS && ret != ERR_FILE_NOT_FOUND)
        return ret;

    return ERR_SUCCESS;
}

int file_save_all(const char *data_dir)
{
    char path[LINE_BUF_SIZE];
    int ret;

    build_path(path, sizeof(path), data_dir, "users.txt");
    ret = file_save_users(path);
    if (ret != ERR_SUCCESS) return ret;

    build_path(path, sizeof(path), data_dir, "goods.txt");
    ret = file_save_goods(path);
    if (ret != ERR_SUCCESS) return ret;

    build_path(path, sizeof(path), data_dir, "orders.txt");
    ret = file_save_orders(path);
    if (ret != ERR_SUCCESS) return ret;

    return ERR_SUCCESS;
}

#endif /* WHALE_IMPLEMENTATION */
#endif /* WHALE_FILE_H */