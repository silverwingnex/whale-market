/* whale_types.h
 * WhaleMarket 核心类型定义
 * 标准: C99
 * 约束: 纯静态数组，无动态分配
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
#define LINE_BUF_SIZE   512 //配合fgets，截断溢出的留在缓冲区的字符

/* ============================================================
 * 订单状态枚举，为不同status命名
 * ============================================================ */

typedef enum {
    ORDER_PENDING   = 0,   /* 待支付 */
    ORDER_PAID      = 1,   /* 已支付 */
    ORDER_SHIPPED   = 2,   /* 已发货 */
    ORDER_COMPLETED = 3    /* 已完成 */
} OrderStatus;

/* 取消状态用 -1 表示，不在此枚举中 */

/* ============================================================
 * 统一错误码枚举
 * 规则: >= 0 成功（可返回正数 ID），< 0 错误
 * ============================================================ */

typedef enum {
    /* 通用成功/失败 (0 ~ -9) */
    ERR_SUCCESS               =  0,   /* 操作成功 */
    ERR_UNKNOWN               = -1,   /* 未知错误 */
    ERR_NULL_POINTER          = -2,   /* 空指针传入 */
    ERR_OUT_OF_MEMORY         = -3,   /* 数组已满（无空槽位） */
    ERR_INVALID_PARAM         = -4,   /* 参数不合法（范围/格式） */
    ERR_PERMISSION_DENIED     = -5,   /* 权限不足 */

    /* 文件 I/O 错误 (-10 ~ -19) */
    ERR_FILE_NOT_FOUND        = -10,  /* 文件不存在 */
    ERR_FILE_OPEN             = -11,  /* 文件打开失败 */
    ERR_FILE_WRITE            = -12,  /* 文件写入失败 */
    ERR_FILE_READ             = -13,  /* 文件读取失败 */
    ERR_FILE_CORRUPT          = -14,  /* 文件格式损坏（解析失败） */
    ERR_FILE_RENAME           = -15,  /* 临时文件重命名失败 */

    /* 用户相关错误 (-20 ~ -29) */
    ERR_USER_NOT_FOUND        = -20,  /* 用户不存在 */
    ERR_USER_EXISTS           = -21,  /* 用户名已存在 */
    ERR_USER_MAX_REACHED      = -22,  /* 用户数达到 MAX_USERS */
    ERR_USER_PASSWORD_WRONG   = -23,  /* 密码错误 */
    ERR_USER_DISABLED         = -24,  /* 用户已被禁用 */
    ERR_USERNAME_INVALID      = -25,  /* 用户名格式非法 */
    ERR_PASSWORD_INVALID      = -26,  /* 密码格式非法（长度/字符） */
    ERR_USER_CURRENT          = -27,  /* 不能对自己执行此操作（禁用自己） */

    /* 商品相关错误 (-30 ~ -39) */
    ERR_GOODS_NOT_FOUND       = -30,  /* 商品不存在 */
    ERR_GOODS_MAX_REACHED     = -31,  /* 商品数达到 MAX_GOODS */
    ERR_GOODS_OUT_OF_STOCK    = -32,  /* 库存不足 */
    ERR_GOODS_INACTIVE        = -33,  /* 商品已下架 */
    ERR_GOODS_PRICE_INVALID   = -34,  /* 价格不合法（负值） */
    ERR_GOODS_NAME_INVALID    = -35,  /* 商品名称格式非法 */

    /* 订单相关错误 (-40 ~ -49) */
    ERR_ORDER_NOT_FOUND       = -40,  /* 订单不存在 */
    ERR_ORDER_MAX_REACHED     = -41,  /* 订单数达到 MAX_ORDERS */
    ERR_ORDER_INVALID_STATUS  = -42,  /* 当前状态不允许此操作 */
    ERR_ORDER_NOT_YOURS       = -43,  /* 无权操作他人订单 */
    ERR_ORDER_CANNOT_CANCEL   = -44,  /* 订单已无法取消（非 PENDING） */
    ERR_ORDER_QUANTITY_INVALID= -45,  /* 数量不合法（≤0 或超出限制） */
    ERR_ORDER_EMPTY_CART      = -46,  /* 下单数量为零（保留） */

    /* 登录/会话错误 (-50 ~ -59) */
    ERR_NOT_LOGGED_IN         = -50,  /* 未登录 */
    ERR_LOGIN_FAILED          = -51,  /* 登录失败（综合用户名/密码错） */
} ErrorCode; //ai辅助的错误分类

/* ============================================================
 * 核心数据结构
 * ============================================================ */

/* 用户 */
typedef struct {
    int    user_id;                 /* 1-20, 0=无效槽位 */
    char   username[MAX_USERNAME];  /* 以 '\0' 结尾 */
    char   password[MAX_PASSWORD];  /* 以 '\0' 结尾 */
    int    role;                    /* 0=普通用户(buyer), 1=管理员(admin) */
    int    is_active;               /* 0=禁用, 1=活跃 */
} User;

/* 商品 */
typedef struct {
    int    goods_id;                /* 1-200, 0=无效槽位 */
    char   name[MAX_GOODS_NAME];    /* 以 '\0' 结尾 */
    int    price;                   /* 单位：分，0-99999999 */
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
    char   order_time[TIME_STR_LEN]; /* "YYYY-MM-DD HH:MM:SS\0" */
} Order;

/* ============================================================
 * 全局数据存储，方便多个源文件访问（定义在 src/whale_types.c，此处仅 extern 用于声明一个变量或函数是在别处定义的）
 * ============================================================ */

extern User   users[MAX_USERS];     /* 空闲槽位: user_id == 0 */
extern Goods  goods[MAX_GOODS];     /* 空闲槽位: goods_id == 0 */
extern Order  orders[MAX_ORDERS];   /* 空闲槽位: order_id == 0 */

/* ============================================================
 * 辅助宏
 * ============================================================ */

/* 安全数组大小（编译期确定） */
#define ARRAY_SIZE(arr)  (sizeof(arr) / sizeof((arr)[0]))

/* ID 合法性检查 */
#define IS_VALID_USER_ID(id)   ((id) >= 1 && (id) <= MAX_USERS)
#define IS_VALID_GOODS_ID(id)  ((id) >= 1 && (id) <= MAX_GOODS)
#define IS_VALID_ORDER_ID(id)  ((id) >= 1 && (id) <= MAX_ORDERS)

#endif /* WHALE_TYPES_H */