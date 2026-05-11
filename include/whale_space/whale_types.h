/* whale_types.h
 * WhaleMarket 核心类型定义
 * 标准: C99
 * 约束: 纯静态数组，无动态分配
 *
 * ── 使用方式 ──
 *   在唯一的一个 .c 文件中：
 *       #define WHALE_IMPLEMENTATION
 *       #include "whale_space/whale_types.h"
 *   其他 .c 文件只需：
 *       #include "whale_space/whale_types.h"
 *
 * ── 容量限制（为什么是这些值？） ──
 *   MAX_USERS   20   — 团队或个人小市场，够用且数组查找快
 *   MAX_GOODS   200  — 小型商品目录，覆盖教学需求
 *   MAX_ORDERS  1000 — 平均每个用户 50 单，足以演示
 *
 * ── 字符串长度设计 ──
 *   MAX_USERNAME  32  — 31 字符 + '\0'，比常见社交平台更宽松
 *   MAX_PASSWORD  32  — 31 字符，足够安全（真实项目应更长）
 *   MAX_GOODS_NAME 64  — 63 字符，能容纳较长商品名
 *   TIME_STR_LEN  20  — "YYYY-MM-DD HH:MM:SS" = 19 + '\0'
 *
 * ── 为什么用固定数组？ ──
 *   教学项目避免 malloc/free，数组越界由编译器和运行时检查，
 *   初学者不需要理解堆内存管理。
 *
 * ── 空闲槽位约定 ──
 *   user_id  / goods_id  / order_id == 0 → 该槽位空闲
 *   数组初始化时全部清零，天然满足此约定。
 */

#ifndef WHALE_TYPES_H
#define WHALE_TYPES_H

#include <stddef.h>  /* for size_t */

/* ============================================================
 * 容量常量
 * ============================================================ */

#define MAX_USERS       20
#define MAX_GOODS       200
#define MAX_ORDERS      1000

/* 字符串长度 = 有效字符数 + 1('\0') */
#define MAX_USERNAME    32   /* 31 字符 + '\0' */
#define MAX_PASSWORD    32   /* 31 字符 + '\0' */
#define MAX_GOODS_NAME  64   /* 63 字符 + '\0' */
#define TIME_STR_LEN    20   /* "YYYY-MM-DD HH:MM:SS\0" = 19 + 1 */

/* 行缓冲区（文件解析用） */
#define LINE_BUF_SIZE   512

/* 价格上限（分），约 999999.99 元，避免溢出 */
#define MAX_PRICE       99999999

/* ============================================================
 * 订单状态枚举
 * ============================================================ */

typedef enum {
    ORDER_PENDING   = 0,   /* 待支付 */
    ORDER_PAID      = 1,   /* 已支付 */
    ORDER_SHIPPED   = 2,   /* 已发货 */
    ORDER_COMPLETED = 3    /* 已完成 */
} OrderStatus;

/* 取消状态用 -1 表示，不在枚举中以区别于正常状态 */

/* ============================================================
 * 错误码枚举
 * 规则: >= 0 成功（正数可作 ID 返回），< 0 错误
 * ============================================================ */

typedef enum {
    /* 通用 (0 ~ -9) */
    ERR_SUCCESS               =  0,
    ERR_UNKNOWN               = -1,
    ERR_NULL_POINTER          = -2,
    ERR_OUT_OF_MEMORY         = -3,
    ERR_INVALID_PARAM         = -4,
    ERR_PERMISSION_DENIED     = -5,

    /* 文件 I/O (-10 ~ -19) */
    ERR_FILE_NOT_FOUND        = -10,
    ERR_FILE_OPEN             = -11,
    ERR_FILE_WRITE            = -12,
    ERR_FILE_READ             = -13,
    ERR_FILE_CORRUPT          = -14,
    ERR_FILE_RENAME           = -15,

    /* 用户 (-20 ~ -29) */
    ERR_USER_NOT_FOUND        = -20,
    ERR_USER_EXISTS           = -21,
    ERR_USER_MAX_REACHED      = -22,
    ERR_USER_PASSWORD_WRONG   = -23,
    ERR_USER_DISABLED         = -24,
    ERR_USERNAME_INVALID      = -25,
    ERR_PASSWORD_INVALID      = -26,
    ERR_USER_CURRENT          = -27,

    /* 商品 (-30 ~ -39) */
    ERR_GOODS_NOT_FOUND       = -30,
    ERR_GOODS_MAX_REACHED     = -31,
    ERR_GOODS_OUT_OF_STOCK    = -32,
    ERR_GOODS_INACTIVE        = -33,
    ERR_GOODS_PRICE_INVALID   = -34,
    ERR_GOODS_NAME_INVALID    = -35,

    /* 订单 (-40 ~ -49) */
    ERR_ORDER_NOT_FOUND       = -40,
    ERR_ORDER_MAX_REACHED     = -41,
    ERR_ORDER_INVALID_STATUS  = -42,
    ERR_ORDER_NOT_YOURS       = -43,
    ERR_ORDER_CANNOT_CANCEL   = -44,
    ERR_ORDER_QUANTITY_INVALID= -45,
    ERR_ORDER_EMPTY_CART      = -46,

    /* 登录/会话 (-50 ~ -59) */
    ERR_NOT_LOGGED_IN         = -50,
    ERR_LOGIN_FAILED          = -51,
} ErrorCode;

/* ============================================================
 * 数据结构定义
 * ============================================================ */

/* 用户 */
typedef struct {
    int    user_id;                 /* 1-20, 0=无效槽位 */
    char   username[MAX_USERNAME];  /* 以 '\0' 结尾 */
    char   password[MAX_PASSWORD];  /* 以 '\0' 结尾 */
    int    role;                    /* 0=普通用户, 1=管理员 */
    int    is_active;               /* 0=禁用, 1=活跃 */
} User;

/* 商品 */
typedef struct {
    int    goods_id;                /* 1-200, 0=无效槽位 */
    char   name[MAX_GOODS_NAME];    /* 以 '\0' 结尾 */
    int    price;                   /* 单位：分，0-MAX_PRICE */
    int    stock;                   /* 0-9999 */
    int    seller_id;               /* 外键 → users[user_id-1] */
    int    is_active;               /* 0=下架, 1=上架 */
} Goods;

/* 订单 */
typedef struct {
    int    order_id;                /* 1-1000, 0=无效槽位 */
    int    buyer_id;                /* 外键 → users[user_id-1] */
    int    goods_id;                /* 外键 → goods[goods_id-1] */
    int    quantity;                /* 1-999 */
    int    total_price;             /* 单位：分，下单时快照 */
    int    status;                  /* 0-3 或 -1(取消) */
    char   order_time[TIME_STR_LEN];/* "YYYY-MM-DD HH:MM:SS" */
} Order;

/* ============================================================
 * 辅助宏
 * ============================================================ */

/* 安全数组大小（编译期确定） */
#define ARRAY_SIZE(arr)  (sizeof(arr) / sizeof((arr)[0]))

/* ID 合法性检查 */
#define IS_VALID_USER_ID(id)   ((id) >= 1 && (id) <= MAX_USERS)
#define IS_VALID_GOODS_ID(id)  ((id) >= 1 && (id) <= MAX_GOODS)
#define IS_VALID_ORDER_ID(id)  ((id) >= 1 && (id) <= MAX_ORDERS)

/* ============================================================
 * 实现部分（仅当定义了 WHALE_IMPLEMENTATION 时编译）
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* 全局数据存储 */
User   users[MAX_USERS]  = {0};
Goods  goods[MAX_GOODS]  = {0};
Order  orders[MAX_ORDERS] = {0};

#endif /* WHALE_IMPLEMENTATION */

#endif /* WHALE_TYPES_H */