/* whale_order.h
 * WhaleMarket 订单管理模块
 *
 * ── 订单状态机 ──
 *
 *    PENDING ──(支付)──► PAID ──(发货)──► SHIPPED ──(确认收货)──► COMPLETED
 *       │
 *       └──(取消)──► status = -1 (CANCELLED)
 *
 * ── 设计原则 ──
 * 1. 订单 ID = 数组索引 + 1，与 user/goods 一致
 * 2. 下单时快照商品价格，后续价格变化不影响已有订单
 * 3. 取消订单时恢复库存
 *
 * ── 教学要点 ──
 * - order_create 中「总价 = 单价 * 数量」用 int 可能溢出
 *   但 MAX_PRICE=99999999, MAX_QUANTITY=999, 乘积 < INT_MAX
 * - 取消订单「回滚库存」是高频考点：必须在同一个事务中完成
 * - 状态转换检查：不允许 PAID→PENDING 这种倒流
 */

#ifndef WHALE_ORDER_H
#define WHALE_ORDER_H

#include <string.h>
#include "whale_types.h"
#include "whale_util.h"
#include "whale_goods.h"

/* ============================================================
 * 函数声明
 * ============================================================ */

int  order_find_by_id(int order_id);
int  order_find_slot(void);
int  order_create(int buyer_id, int goods_id, int quantity);
int  order_pay(int order_id, int buyer_id);
int  order_ship(int order_id, int seller_id);
int  order_complete(int order_id, int buyer_id);
int  order_cancel(int order_id, int buyer_id);
void order_list_by_buyer(int buyer_id);
void order_list_by_seller(int seller_id);
void order_list_all(void);

/* ============================================================
 * 实现部分
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* ---------- 内部辅助：订单状态中文描述 ---------- */
static const char* order_status_str(int status)
{
    switch (status) {
        case ORDER_PENDING:   return "待支付";
        case ORDER_PAID:      return "已支付";
        case ORDER_SHIPPED:   return "已发货";
        case ORDER_COMPLETED: return "已完成";
        case -1:              return "已取消";
        default:              return "未知";
    }
}

/* ---------- order_find_by_id ---------- */
int order_find_by_id(int order_id)
{
    if (!IS_VALID_ORDER_ID(order_id))
        return -1;

    int idx = order_id - 1;
    if (orders[idx].order_id == order_id)
        return idx;

    return -1;
}

/* ---------- order_find_slot ---------- */
int order_find_slot(void)
{
    for (int i = 0; i < MAX_ORDERS; i++) {
        if (orders[i].order_id == 0)
            return i;
    }
    return -1;
}

/* ---------- order_create ----------
 * 创建订单
 * @buyer_id:  买家 user_id
 * @goods_id:  商品 goods_id
 * @quantity:  购买数量
 * @return:    order_id（成功），负数（错误码）
 *
 * 注意事项：
 *   1. 检查买家存在且活跃
 *   2. 检查商品存在且上架
 *   3. 检查库存充足
 *   4. 计算总价（单价 × 数量）
 *   5. 减库存
 *   6. 创建订单记录
 *
 * ⚠️ 坑：如果订单创建后保存失败，库存已经减少了。
 *    教学项目中简化处理——不实现完整回滚。
 */
int order_create(int buyer_id, int goods_id, int quantity)
{
    /* 校验买家 */
    if (!IS_VALID_USER_ID(buyer_id))
        return ERR_USER_NOT_FOUND;

    int buyer_idx = buyer_id - 1;
    if (users[buyer_idx].user_id == 0 || !users[buyer_idx].is_active)
        return ERR_USER_NOT_FOUND;

    /* 校验商品 */
    int g_idx = goods_find_by_id(goods_id);
    if (g_idx < 0)
        return ERR_GOODS_NOT_FOUND;

    if (!goods[g_idx].is_active)
        return ERR_GOODS_INACTIVE;

    if (quantity <= 0 || quantity > 999)
        return ERR_ORDER_QUANTITY_INVALID;

    if (goods[g_idx].stock < quantity)
        return ERR_GOODS_OUT_OF_STOCK;

    /* 不能买自己的商品 */
    if (goods[g_idx].seller_id == buyer_id)
        return ERR_PERMISSION_DENIED;

    /* 找空闲订单槽位 */
    int slot = order_find_slot();
    if (slot < 0)
        return ERR_ORDER_MAX_REACHED;

    /* 计算总价 */
    int total_price = goods[g_idx].price * quantity;

    /* 减库存 */
    goods[g_idx].stock -= quantity;

    /* 创建订单 */
    int new_id = slot + 1;
    orders[slot].order_id    = new_id;
    orders[slot].buyer_id    = buyer_id;
    orders[slot].goods_id    = goods_id;
    orders[slot].quantity    = quantity;
    orders[slot].total_price = total_price;
    orders[slot].status      = ORDER_PENDING;

    char time_buf[TIME_STR_LEN];
    util_get_time_str(time_buf);
    util_strcpy_safe(orders[slot].order_time, time_buf, sizeof(orders[slot].order_time));

    return new_id;
}

/* ---------- order_pay ----------
 * 支付订单
 * @order_id:  订单 ID
 * @buyer_id:  买家 ID（验证所有权）
 * @return:    ERR_SUCCESS 或错误码
 */
int order_pay(int order_id, int buyer_id)
{
    int idx = order_find_by_id(order_id);
    if (idx < 0)
        return ERR_ORDER_NOT_FOUND;

    if (orders[idx].buyer_id != buyer_id)
        return ERR_ORDER_NOT_YOURS;

    if (orders[idx].status != ORDER_PENDING)
        return ERR_ORDER_INVALID_STATUS;

    orders[idx].status = ORDER_PAID;
    return ERR_SUCCESS;
}

/* ---------- order_ship ----------
 * 发货（卖家调用）
 * @order_id:  订单 ID
 * @seller_id: 卖家 ID（验证商品所有权）
 * @return:    ERR_SUCCESS 或错误码
 */
int order_ship(int order_id, int seller_id)
{
    int idx = order_find_by_id(order_id);
    if (idx < 0)
        return ERR_ORDER_NOT_FOUND;

    /* 验证卖家是否是该商品的所有者（或管理员） */
    int logged_user_idx = user_find_by_id(seller_id);
    if (logged_user_idx < 0)
        return ERR_USER_NOT_FOUND;

    int g_idx = goods_find_by_id(orders[idx].goods_id);
    if (g_idx < 0)
        return ERR_GOODS_NOT_FOUND;

    /* 非管理员且不是商品卖家 → 无权限 */
    if (users[logged_user_idx].role != 1 && goods[g_idx].seller_id != seller_id)
        return ERR_PERMISSION_DENIED;

    if (orders[idx].status != ORDER_PAID)
        return ERR_ORDER_INVALID_STATUS;

    orders[idx].status = ORDER_SHIPPED;
    return ERR_SUCCESS;
}

/* ---------- order_complete ----------
 * 确认收货
 * @order_id:  订单 ID
 * @buyer_id:  买家 ID
 * @return:    ERR_SUCCESS 或错误码
 */
int order_complete(int order_id, int buyer_id)
{
    int idx = order_find_by_id(order_id);
    if (idx < 0)
        return ERR_ORDER_NOT_FOUND;

    if (orders[idx].buyer_id != buyer_id)
        return ERR_ORDER_NOT_YOURS;

    if (orders[idx].status != ORDER_SHIPPED)
        return ERR_ORDER_INVALID_STATUS;

    orders[idx].status = ORDER_COMPLETED;
    return ERR_SUCCESS;
}

/* ---------- order_cancel ----------
 * 取消订单
 * @order_id:  订单 ID
 * @buyer_id:  买家 ID
 * @return:    ERR_SUCCESS 或错误码
 *
 * 取消规则：
 *   仅 PENDING 状态的订单可取消
 *   取消后恢复库存
 */
int order_cancel(int order_id, int buyer_id)
{
    int idx = order_find_by_id(order_id);
    if (idx < 0)
        return ERR_ORDER_NOT_FOUND;

    if (orders[idx].buyer_id != buyer_id)
        return ERR_ORDER_NOT_YOURS;

    if (orders[idx].status != ORDER_PENDING)
        return ERR_ORDER_CANNOT_CANCEL;

    /* 回滚库存 */
    int g_idx = goods_find_by_id(orders[idx].goods_id);
    if (g_idx >= 0) {
        goods[g_idx].stock += orders[idx].quantity;
    }

    /* 标记为取消 */
    orders[idx].status = -1;
    return ERR_SUCCESS;
}

/* ---------- 内部辅助：打印单条订单 ---------- */
static void print_order_row(int idx)
{
    char price_buf[16];
    util_price_to_str(orders[idx].total_price, price_buf);

    /* 查询商品名 */
    const char *goods_name = "(已删除)";
    int g_idx = goods_find_by_id(orders[idx].goods_id);
    if (g_idx >= 0)
        goods_name = goods[g_idx].name;

    printf("│ %-7d │ %-7d │ %-23s │ %-4d │ %-8s │ %-8s │ %-19s │\n",
           orders[idx].order_id,
           orders[idx].buyer_id,
           goods_name,
           orders[idx].quantity,
           price_buf,
           order_status_str(orders[idx].status),
           orders[idx].order_time);
}

/* ---------- order_list_by_buyer ----------
 * 列出某买家的所有订单
 */
void order_list_by_buyer(int buyer_id)
{
    int count = 0;

    printf("┌─────────┬─────────┬─────────────────────────┬──────┬──────────┬──────────┬─────────────────────┐\n");
    printf("│ 订单ID  │ 买家ID  │ 商品名                  │ 数量 │ 总价(元) │ 状态     │ 下单时间            │\n");
    printf("├─────────┼─────────┼─────────────────────────┼──────┼──────────┼──────────┼─────────────────────┤\n");

    for (int i = 0; i < MAX_ORDERS; i++) {
        if (orders[i].order_id == 0 || orders[i].buyer_id != buyer_id)
            continue;
        print_order_row(i);
        count++;
    }

    printf("└─────────┴─────────┴─────────────────────────┴──────┴──────────┴──────────┴─────────────────────┘\n");

    if (count == 0)
        printf("  暂无订单\n");
    else
        printf("  共 %d 笔订单\n", count);
}

/* ---------- order_list_by_seller ----------
 * 列出某卖家收到的所有订单
 * 通过 goods 表找到该卖家的商品，再找对应订单
 */
void order_list_by_seller(int seller_id)
{
    int count = 0;

    printf("┌─────────┬─────────┬─────────────────────────┬──────┬──────────┬──────────┬─────────────────────┐\n");
    printf("│ 订单ID  │ 买家ID  │ 商品名                  │ 数量 │ 总价(元) │ 状态     │ 下单时间            │\n");
    printf("├─────────┼─────────┼─────────────────────────┼──────┼──────────┼──────────┼─────────────────────┤\n");

    for (int i = 0; i < MAX_ORDERS; i++) {
        if (orders[i].order_id == 0)
            continue;

        /* 检查该订单的商品是否属于该卖家 */
        int g_idx = goods_find_by_id(orders[i].goods_id);
        if (g_idx < 0 || goods[g_idx].seller_id != seller_id)
            continue;

        print_order_row(i);
        count++;
    }

    printf("└─────────┴─────────┴─────────────────────────┴──────┴──────────┴──────────┴─────────────────────┘\n");

    if (count == 0)
        printf("  暂无订单\n");
    else
        printf("  共 %d 笔订单\n", count);
}

/* ---------- order_list_all ----------
 * 列出所有订单（管理员用）
 */
void order_list_all(void)
{
    int count = 0;

    printf("┌─────────┬─────────┬─────────────────────────┬──────┬──────────┬──────────┬─────────────────────┐\n");
    printf("│ 订单ID  │ 买家ID  │ 商品名                  │ 数量 │ 总价(元) │ 状态     │ 下单时间            │\n");
    printf("├─────────┼─────────┼─────────────────────────┼──────┼──────────┼──────────┼─────────────────────┤\n");

    for (int i = 0; i < MAX_ORDERS; i++) {
        if (orders[i].order_id == 0)
            continue;
        print_order_row(i);
        count++;
    }

    printf("└─────────┴─────────┴─────────────────────────┴──────┴──────────┴──────────┴─────────────────────┘\n");

    if (count == 0)
        printf("  暂无订单\n");
    else
        printf("  共 %d 笔订单\n", count);
}

#endif /* WHALE_IMPLEMENTATION */
#endif /* WHALE_ORDER_H */