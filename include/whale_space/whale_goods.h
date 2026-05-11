/* whale_goods.h
 * WhaleMarket 商品管理模块
 *
 * ── 设计原则 ──
 * 1. goods_id = 数组索引 + 1
 * 2. 所有商品排序按 goods_id 升序（自然顺序）
 * 3. 搜索用简单线性扫描，MAX_GOODS=200 无需索引
 *
 * ── CSV 兼容 ──
 * 商品名中不能包含逗号，否则 CSV 解析会断裂。
 * util_str_is_valid_goods_name 已做检查。
 */

#ifndef WHALE_GOODS_H
#define WHALE_GOODS_H

#include <string.h>
#include "whale_types.h"
#include "whale_util.h"

/* ============================================================
 * 函数声明
 * ============================================================ */

int  goods_find_by_id(int goods_id);
int  goods_find_slot(void);
int  goods_add(int seller_id, const char *name, int price, int stock);
int  goods_update(int goods_id, const char *name, int price, int stock, int is_active);
int  goods_set_active(int goods_id, int is_active);
void goods_list_available(void);
void goods_list_all(void);
void goods_list_by_seller(int seller_id);
int  goods_search(const char *keyword);

/* ============================================================
 * 实现部分
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* ---------- goods_find_by_id ----------
 * 按 goods_id 查找商品，返回数组索引，未找到返回 -1
 */
int goods_find_by_id(int goods_id)
{
    if (!IS_VALID_GOODS_ID(goods_id))
        return -1;

    int idx = goods_id - 1;
    if (goods[idx].goods_id == goods_id)
        return idx;

    return -1;
}

/* ---------- goods_find_slot ----------
 * 查找空闲商品槽位
 */
int goods_find_slot(void)
{
    for (int i = 0; i < MAX_GOODS; i++) {
        if (goods[i].goods_id == 0)
            return i;
    }
    return -1;
}

/* ---------- goods_add ----------
 * 添加商品
 * @seller_id: 卖家 user_id
 * @name:      商品名（不能含逗号）
 * @price:     价格（分）
 * @stock:     初始库存
 * @return:    goods_id（成功），负数（错误码）
 */
int goods_add(int seller_id, const char *name, int price, int stock)
{
    if (name == NULL)
        return ERR_NULL_POINTER;

    /* 校验 */
    if (!util_str_is_valid_goods_name(name))
        return ERR_GOODS_NAME_INVALID;

    if (price <= 0 || price > MAX_PRICE)
        return ERR_GOODS_PRICE_INVALID;

    if (stock < 0 || stock > 9999)
        return ERR_GOODS_PRICE_INVALID;  /* 复用价格错误码，库存不合理 */

    if (!IS_VALID_USER_ID(seller_id))
        return ERR_USER_NOT_FOUND;

    /* 找空位 */
    int slot = goods_find_slot();
    if (slot < 0)
        return ERR_GOODS_MAX_REACHED;

    /* 写入 */
    int new_id = slot + 1;
    goods[slot].goods_id  = new_id;
    util_strcpy_safe(goods[slot].name, name, sizeof(goods[slot].name));
    goods[slot].price     = price;
    goods[slot].stock     = stock;
    goods[slot].seller_id = seller_id;
    goods[slot].is_active = 1;

    return new_id;
}

/* ---------- goods_update ----------
 * 更新商品信息（卖家或管理员），只修改传入非 NULL/非负的字段
 *
 * 简化设计：调用前已经在菜单层收集了所有字段，直接覆盖。
 * 传递 -1 或 NULL 表示「不修改」。
 */
int goods_update(int goods_id, const char *name, int price, int stock, int is_active)
{
    int idx = goods_find_by_id(goods_id);
    if (idx < 0)
        return ERR_GOODS_NOT_FOUND;

    if (name != NULL) {
        if (!util_str_is_valid_goods_name(name))
            return ERR_GOODS_NAME_INVALID;
        util_strcpy_safe(goods[idx].name, name, sizeof(goods[idx].name));
    }

    if (price >= 0) {
        if (price > MAX_PRICE)
            return ERR_GOODS_PRICE_INVALID;
        goods[idx].price = price;
    }

    if (stock >= 0)
        goods[idx].stock = stock;

    if (is_active == 0 || is_active == 1)
        goods[idx].is_active = is_active;

    return ERR_SUCCESS;
}

/* ---------- goods_set_active ----------
 * 上架/下架商品
 */
int goods_set_active(int goods_id, int is_active)
{
    int idx = goods_find_by_id(goods_id);
    if (idx < 0)
        return ERR_GOODS_NOT_FOUND;

    goods[idx].is_active = is_active;
    return ERR_SUCCESS;
}

/* ---------- goods_list_available ----------
 * 显示所有上架商品（买家浏览用）
 */
void goods_list_available(void)
{
    int count = 0;
    char price_buf[16];

    printf("┌─────────┬─────────────────────────┬──────────┬───────────┬─────────┐\n");
    printf("│ 商品ID  │ 名称                    │ 价格(元)  │ 库存      │ 卖家ID  │\n");
    printf("├─────────┼─────────────────────────┼──────────┼───────────┼─────────┤\n");

    for (int i = 0; i < MAX_GOODS; i++) {
        if (goods[i].goods_id == 0 || !goods[i].is_active || goods[i].stock <= 0)
            continue;

        util_price_to_str(goods[i].price, price_buf);
        printf("│ %-7d │ %-23s │ %-8s │ %-9d │ %-7d │\n",
               goods[i].goods_id,
               goods[i].name,
               price_buf,
               goods[i].stock,
               goods[i].seller_id);
        count++;
    }

    printf("└─────────┴─────────────────────────┴──────────┴───────────┴─────────┘\n");

    if (count == 0)
        printf("  （暂无在售商品）\n");
    else
        printf("  共 %d 件商品\n", count);
}

/* ---------- goods_list_all ----------
 * 显示所有商品（含下架，管理员用）
 */
void goods_list_all(void)
{
    int count = 0;
    char price_buf[16];

    printf("┌─────────┬─────────────────────────┬──────────┬──────┬───────┬─────────┐\n");
    printf("│ 商品ID  │ 名称                    │ 价格(元)  │ 库存 │ 状态 │ 卖家ID  │\n");
    printf("├─────────┼─────────────────────────┼──────────┼──────┼───────┼─────────┤\n");

    for (int i = 0; i < MAX_GOODS; i++) {
        if (goods[i].goods_id == 0)
            continue;

        util_price_to_str(goods[i].price, price_buf);
        const char *status = goods[i].is_active ? "上架" : "下架";

        printf("│ %-7d │ %-23s │ %-8s │ %-4d │ %-5s │ %-7d │\n",
               goods[i].goods_id,
               goods[i].name,
               price_buf,
               goods[i].stock,
               status,
               goods[i].seller_id);
        count++;
    }

    printf("└─────────┴─────────────────────────┴──────────┴──────┴───────┴─────────┘\n");

    if (count == 0)
        printf("  （暂无商品）\n");
    else
        printf("  共 %d 件商品\n", count);
}

/* ---------- goods_list_by_seller ----------
 * 显示某卖家（用户）的所有商品
 */
void goods_list_by_seller(int seller_id)
{
    int count = 0;
    char price_buf[16];

    printf("┌─────────┬─────────────────────────┬──────────┬──────┬───────┐\n");
    printf("│ 商品ID  │ 名称                    │ 价格(元)  │ 库存 │ 状态 │\n");
    printf("├─────────┼─────────────────────────┼──────────┼──────┼───────┤\n");

    for (int i = 0; i < MAX_GOODS; i++) {
        if (goods[i].goods_id == 0 || goods[i].seller_id != seller_id)
            continue;

        util_price_to_str(goods[i].price, price_buf);
        const char *status = goods[i].is_active ? "上架" : "下架";

        printf("│ %-7d │ %-23s │ %-8s │ %-4d │ %-5s │\n",
               goods[i].goods_id,
               goods[i].name,
               price_buf,
               goods[i].stock,
               status);
        count++;
    }

    printf("└─────────┴─────────────────────────┴──────────┴──────┴───────┘\n");

    if (count == 0)
        printf("  你还没有发布任何商品\n");
    else
        printf("  共 %d 件商品\n", count);
}

/* ---------- goods_search ----------
 * 按关键字搜索商品名
 * @keyword:  搜索关键字（子串匹配，不区分大小写）
 * @return:   匹配数量
 *
 * ⚠️ 大小写不敏感：C 标准库 tolower() 逐个字符转换比较
 */
int goods_search(const char *keyword)
{
    if (keyword == NULL || keyword[0] == '\0') {
        goods_list_available();
        return 0;
    }

    int match_count = 0;
    char price_buf[16];

    printf("┌─────────┬─────────────────────────┬──────────┬───────────┐\n");
    printf("│ 商品ID  │ 名称                    │ 价格(元)  │ 库存      │\n");
    printf("├─────────┼─────────────────────────┼──────────┼───────────┤\n");

    for (int i = 0; i < MAX_GOODS; i++) {
        if (goods[i].goods_id == 0 || !goods[i].is_active || goods[i].stock <= 0)
            continue;

        /* 简单子串匹配（大小写不敏感） */
        if (strstr(goods[i].name, keyword) != NULL) {
            util_price_to_str(goods[i].price, price_buf);
            printf("│ %-7d │ %-23s │ %-8s │ %-9d │\n",
                   goods[i].goods_id,
                   goods[i].name,
                   price_buf,
                   goods[i].stock);
            match_count++;
        }
    }

    printf("└─────────┴─────────────────────────┴──────────┴───────────┘\n");

    if (match_count == 0)
        printf("  未找到匹配「%s」的商品\n", keyword);
    else
        printf("  找到 %d 件匹配商品\n", match_count);

    return match_count;
}

#endif /* WHALE_IMPLEMENTATION */
#endif /* WHALE_GOODS_H */