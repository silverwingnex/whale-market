# WhaleMarket — 命令行交易平台 设计文档

> 版本: 1.0  
> 语言标准: C99  
> 存储: CSV 文本文件  
> 内存: 纯静态数组，无动态分配

---

## 一、数据结构设计

所有数据结构均以固定大小的静态数组存储，定义在全局作用域（或模块级 static）。

### 1.1 用户 (User)

| 字段 | 类型 | 长度/范围 | 约束规则 |
|------|------|-----------|----------|
| user_id | int | 1–20 | 主键，自增，不可重复；0 表示无效槽位，与数组容量 MAX_USERS 一致 |
| username | char[] | 1–31 字符 | 字母/数字/下划线，首位不能是数字；以 `\0` 结尾 |
| password | char[] | 6–31 字符 | 可见 ASCII (32–126)；以 `\0` 结尾，存储时可考虑简单哈希 |
| role | int | 0 或 1 | 0 = 普通用户 (buyer), 1 = 管理员 (admin) |
| is_active | int | 0 或 1 | 0 = 禁用, 1 = 活跃；新注册默认 1 |

```c
#define MAX_USERS      20
#define MAX_USERNAME   32   // 31 + '\0'
#define MAX_PASSWORD   32   // 31 + '\0'

typedef struct {
    int    user_id;          // 1-20, 0=invalid slot
    char   username[MAX_USERNAME];
    char   password[MAX_PASSWORD];
    int    role;             // 0=buyer, 1=admin
    int    is_active;        // 0=disabled, 1=active
} User;

User users[MAX_USERS];       // 全局数组，空闲槽位 user_id == 0
int   user_count;            // 当前有效用户数
```

### 1.2 商品 (Goods)

| 字段 | 类型 | 长度/范围 | 约束规则 |
|------|------|-----------|----------|
| goods_id | int | 1–200 | 主键，自增，不可重复；0 表示无效槽位，与数组容量 MAX_GOODS 一致 |
| name | char[] | 1–63 字符 | 任何可见字符；以 `\0` 结尾 |
| price | int | 0–99999999 | 以「分」为单位（避免浮点误差）；≥ 0 |
| stock | int | 0–9999 | 当前库存；≥ 0 |
| seller_id | int | 1–20 | 外键 → users[].user_id |
| is_active | int | 0 或 1 | 0 = 下架, 1 = 上架 |

```c
#define MAX_GOODS      200
#define MAX_GOODS_NAME 64    // 63 + '\0'

typedef struct {
    int    goods_id;         // 1-200, 0=invalid slot
    char   name[MAX_GOODS_NAME];
    int    price;            // in cents (分), 0-99999999
    int    stock;            // 0-9999
    int    seller_id;        // FK -> users.user_id (1-20)
    int    is_active;        // 0=offline, 1=online
} Goods;

Goods goods[MAX_GOODS];      // 全局数组
int   goods_count;
```

### 1.3 订单 (Order)

| 字段 | 类型 | 长度/范围 | 约束规则 |
|------|------|-----------|----------|
| order_id | int | 1–1000 | 主键，自增，不可重复；0 表示无效槽位，与数组容量 MAX_ORDERS 一致 |
| buyer_id | int | 1–20 | 外键 → users[].user_id |
| goods_id | int | 1–200 | 外键 → goods[].goods_id |
| quantity | int | 1–999 | 下单数量；≥ 1 |
| total_price | int | 0–99999999 | 下单时的快照价格 = price × quantity（分）|
| status | int | 0–3 | 见下方状态枚举 |
| order_time | char[] | 20 字符 | 格式 `YYYY-MM-DD HH:MM:SS`，以 `\0` 结尾 |

订单状态枚举：
```c
typedef enum {
    ORDER_PENDING   = 0,   // 待支付
    ORDER_PAID      = 1,   // 已支付
    ORDER_SHIPPED   = 2,   // 已发货
    ORDER_COMPLETED = 3    // 已完成
} OrderStatus;
```

```c
#define MAX_ORDERS     1000
#define TIME_STR_LEN   20   // "YYYY-MM-DD HH:MM:SS\0" = 19 + 1

typedef struct {
    int    order_id;        // 1-1000, 0=invalid slot
    int    buyer_id;        // FK -> users.user_id (1-20)
    int    goods_id;        // FK -> goods.goods_id (1-200)
    int    quantity;        // 1-999
    int    total_price;     // in cents, snapshot at order time
    int    status;          // 0=pending, 1=paid, 2=shipped, 3=completed
    char   order_time[TIME_STR_LEN];  // "YYYY-MM-DD HH:MM:SS"
} Order;

Order orders[MAX_ORDERS];   // 全局数组
int   order_count;
```

### 1.4 全局常量汇总

| 常量 | 值 | 含义 |
|------|-----|------|
| MAX_USERS | 20 | 最大用户数 |
| MAX_GOODS | 200 | 最大商品数 |
| MAX_ORDERS | 1000 | 最大订单数 |
| MAX_USERNAME | 32 | 用户名最大长度 (含 `\0`) |
| MAX_PASSWORD | 32 | 密码最大长度 (含 `\0`) |
| MAX_GOODS_NAME | 64 | 商品名最大长度 (含 `\0`) |
| TIME_STR_LEN | 20 | 时间字符串长度 (含 `\0`) |

---

## 二、文件格式设计

所有文件均为纯文本 CSV 格式，遵循以下规则：
- 编码: ASCII
- 分隔符: `,`（逗号）
- 字符串字段不含逗号和换行符（由输入校验保证）
- 首行为表头（header），运行时读取时跳过首行
- 每行一条记录，行末 `\n`
- 空行或不合法行应跳过并记录警告

### 2.1 users.txt

```
user_id,username,password,role,is_active
1,admin,abc123,1,1
2,alice,pass456,0,1
3,bob,qwerty,0,0
```

| 列名 | 说明 |
|------|------|
| user_id | 整型，1–20 |
| username | 字符串，无空格/逗号 |
| password | 字符串（存储时可存简单哈希或明文，教学用明文） |
| role | 0 或 1 |
| is_active | 0 或 1 |

### 2.2 goods.txt

```
goods_id,name,price,stock,seller_id,is_active
1,Apple,500,100,2,1
2,Banana,300,50,3,1
3,Orange,0,0,2,0
```

| 列名 | 说明 |
|------|------|
| goods_id | 整型，1–200 |
| name | 字符串，无逗号 |
| price | 整型，以「分」为单位（500 = 5.00 元） |
| stock | 整型 |
| seller_id | 整型，外键，范围 1–20 |
| is_active | 0 或 1 |

### 2.3 orders.txt

```
order_id,buyer_id,goods_id,quantity,total_price,status,order_time
1,2,1,2,1000,1,2026-05-10 10:30:00
2,2,2,1,300,0,2026-05-10 10:31:00
```

| 列名 | 说明 |
|------|------|
| order_id | 整型，1–1000 |
| buyer_id | 整型，外键，范围 1–20 |
| goods_id | 整型，外键，范围 1–200 |
| quantity | 整型 |
| total_price | 整型，分；下单时计算快照 |
| status | 0–3 |
| order_time | 固定格式 `YYYY-MM-DD HH:MM:SS`，无引号包裹 |

### 2.4 文件 I/O 安全策略

- 读取：使用 `fgets` + `sscanf` / `strtok`，每行最大缓冲区 = 256 字节
- 写入：使用 `fprintf` 格式化输出
- 文件打开失败时返回对应错误码，不允许直接 `exit()`
- 写入时采用「先写临时文件 → rename 覆盖原文件」策略防止中断损坏

---

## 三、模块接口设计

按功能划分模块，每个模块以 `whale_xxx.h` 声明、`whale_xxx.c` 实现。

### 3.1 核心类型模块 (whale_types.h)

此模块提供所有 struct 定义、常量宏、错误码枚举。

```c
// (内容已在第一章、第五章中给出，此处仅为接口清单)
// 无函数，仅有类型定义、常量宏、枚举
```

### 3.2 文件持久化模块 (whale_file.h)

```c
/* 从 users.txt 加载数据到全局 users 数组 */
int file_load_users(const char *path);

/* 将全局 users 数组写入 users.txt */
int file_save_users(const char *path);

/* 从 goods.txt 加载数据到全局 goods 数组 */
int file_load_goods(const char *path);

/* 将全局 goods 数组写入 goods.txt */
int file_save_goods(const char *path);

/* 从 orders.txt 加载数据到全局 orders 数组 */
int file_load_orders(const char *path);

/* 将全局 orders 数组写入 orders.txt */
int file_save_orders(const char *path);

/* 全量加载：依次调用上述三个 load 函数 */
int file_load_all(const char *data_dir);

/* 全量保存：依次调用上述三个 save 函数 */
int file_save_all(const char *data_dir);
```

### 3.3 用户管理模块 (whale_user.h)

```c
/* 用户注册：检查重名、槽位、密码合法性；插入 users 数组 */
int user_register(const char *username, const char *password, int role);

/* 用户登录：验证用户名密码，返回 user_id（>0）或错误码 */
int user_login(const char *username, const char *password);

/* 根据 user_id 查找用户指针，未找到返回 NULL */
User* user_find_by_id(int user_id);

/* 根据 username 查找用户指针，未找到返回 NULL */
User* user_find_by_name(const char *username);

/* 禁用/启用用户（仅管理员可调用） */
int user_set_active(int user_id, int is_active);

/* 获取当前用户数 */
int user_get_count(void);

/* 列出所有活跃用户（输出到控制台） */
int user_list_all(void);
```

### 3.4 商品管理模块 (whale_goods.h)

```c
/* 添加商品（seller_id 为当前登录用户） */
int goods_add(const char *name, int price, int stock, int seller_id);

/* 下架商品（软删除，仅卖家或管理员可操作） */
int goods_remove(int goods_id, int operator_id);

/* 修改商品信息（名称/价格/库存，仅卖家或管理员） */
int goods_modify(int goods_id, int operator_id,
                 const char *new_name, int new_price, int new_stock);

/* 根据 goods_id 查找商品指针 */
Goods* goods_find_by_id(int goods_id);

/* 按卖家列出商品 */
int goods_list_by_seller(int seller_id);

/* 列出所有上架商品（供买方浏览） */
int goods_list_available(void);

/* 搜索商品（按名称模糊匹配，仅上架商品） */
int goods_search(const char *keyword);
```

### 3.5 订单管理模块 (whale_order.h)

```c
/* 创建订单：检查库存 → 扣减库存 → 生成订单记录 */
int order_create(int buyer_id, int goods_id, int quantity);

/* 支付订单（买家确认支付，状态 PENDING → PAID） */
int order_pay(int order_id, int buyer_id);

/* 取消订单（仅 PENDING 状态可取消，恢复库存） */
int order_cancel(int order_id, int buyer_id);

/* 发货（仅管理员/卖家操作，PAID → SHIPPED） */
int order_ship(int order_id, int operator_id);

/* 确认收货（买家操作，SHIPPED → COMPLETED） */
int order_confirm(int order_id, int buyer_id);

/* 根据 order_id 查找订单指针 */
Order* order_find_by_id(int order_id);

/* 列出某用户的所有订单（买家看到的"我的订单"） */
int order_list_by_buyer(int buyer_id);

/* 列出某卖家的所有相关订单 */
int order_list_by_seller(int seller_id);

/* 列出所有订单（仅管理员） */
int order_list_all(void);
```

### 3.6 工具模块 (whale_util.h)

```c
/* 获取当前时间字符串 "YYYY-MM-DD HH:MM:SS" */
void util_get_time_str(char *buf, size_t buf_size);

/* 安全的字符串拷贝（带 NUL 终止保证） */
void util_strncpy_safe(char *dst, const char *src, size_t dst_size);

/* 裁剪字符串首尾空白符 */
void util_trim(char *str);

/* 检查字符串是否只包含字母/数字/下划线 */
int util_is_alnum_underscore(const char *str);

/* 暂停并等待用户按 Enter（用于分页显示） */
void util_pause(void);

/* 清屏（跨平台：ANSI 转义序列） */
void util_clear_screen(void);
```

### 3.7 菜单 / UI 模块 (whale_menu.h)

```c
/* 入口：显示欢迎页并进入登录/注册循环 */
void menu_welcome(void);

/* 主菜单（登录后根据角色显示不同选项） */
void menu_main(int user_id);

/* 管理员子菜单 */
void menu_admin(int user_id);

/* 买家子菜单 */
void menu_buyer(int user_id);

/* 卖家子菜单 */
void menu_seller(int user_id);
```

### 3.8 主程序入口 (main.c)

```c
/* main() 调用 file_load_all() 初始化，然后 menu_welcome() 进入循环；
 * 程序退出前调用 file_save_all() 持久化。
 */
int main(int argc, char *argv[]);
```

---

## 四、状态机设计

### 4.1 顶层状态流转

```
 ┌─────────────────────────────────────────────────────────────┐
 │                        PROGRAM START                        │
 │  main() → file_load_all() 加载数据                          │
 └─────────────────────┬───────────────────────────────────────┘
                       │
                       ▼
              ┌─────────────────┐
              │  WELCOME SCREEN │  (menu_welcome)
              │  [1] 登录       │
              │  [2] 注册       │
              │  [0] 退出系统   │
              └────┬─────┬──────┘
                   │     │
          ┌────────┘     └────────┐
          ▼                       ▼
   ┌────────────┐          ┌──────────────┐
   │  登录流程   │          │  注册流程     │
   │ user_login │          │ user_register │
   └──────┬─────┘          └──────┬───────┘
          │                       │
          │ 成功                  │ 成功
          ▼                       │
   ┌──────────────┐               │
   │  角色判断     │◄──────────────┘
   │  user.role   │
   └──┬────┬────┬─┘
      │    │    │
      ▼    ▼    ▼
  管理员  买家  卖家
   │       │     │
   ▼       ▼     ▼
 ┌─────┐ ┌───┐ ┌───┐
 │ADMIN│ │BUY│ │SEL│
 │ MENU│ │MENU│ │MENU│
 └──┬──┘ └─┬─┘ └─┬─┘
    │      │      │
    └──────┴──────┘
           │
           ▼
    ┌──────────────┐
    │  按 [0] 返回  │
    │  WELCOME → 退 │
    │  出前保存数据  │
    └──────────────┘
```

### 4.2 管理员菜单 (menu_admin)

```
 ┌─────────────────────────────┐
 │      ADMIN MENU             │
 │ [1] 商品管理                 │
 │     ├─ [1] 查看所有商品       │
 │     ├─ [2] 添加商品 (自选卖家)│
 │     ├─ [3] 修改商品           │
 │     ├─ [4] 下架商品           │
 │     └─ [0] 返回上级           │
 │ [2] 用户管理                 │
 │     ├─ [1] 查看所有用户       │
 │     ├─ [2] 启用/禁用用户      │
 │     └─ [0] 返回上级           │
 │ [3] 订单管理                 │
 │     ├─ [1] 查看所有订单       │
 │     ├─ [2] 发货操作           │
 │     └─ [0] 返回上级           │
 │ [0] 退出登录 → WELCOME       │
 └─────────────────────────────┘
```

### 4.3 买家菜单 (menu_buyer)

```
 ┌─────────────────────────────┐
 │      BUYER MENU             │
 │ [1] 浏览商品 (列出所有上架)   │
 │ [2] 搜索商品                 │
 │ [3] 购买商品                 │
 │     → 输入 goods_id + 数量   │
 │     → 确认 → order_create()  │
 │ [4] 我的订单                 │
 │     ├─ 列出所有本用户订单     │
 │     ├─ 选择订单：             │
 │     │   ├─ [P] 支付           │
 │     │   ├─ [C] 取消(待支付)   │
 │     │   └─ [F] 确认收货       │
 │     └─ [0] 返回               │
 │ [0] 退出登录 → WELCOME       │
 └─────────────────────────────┘
```

### 4.4 卖家菜单 (menu_seller)

```
 ┌─────────────────────────────┐
 │      SELLER MENU            │
 │ [1] 我的商品 (列出自有商品)   │
 │ [2] 添加商品                 │
 │ [3] 修改商品                 │
 │ [4] 下架商品                 │
 │ [5] 订单管理 (本店订单)       │
 │     ├─ 列出与本店相关的订单    │
 │     ├─ 选择订单 → 发货        │
 │     └─ [0] 返回               │
 │ [0] 退出登录 → WELCOME       │
 └─────────────────────────────┘
```

### 4.5 订单状态机 (每个订单内部)

```
                  order_create()
                       │
                       ▼
                 ┌────────────┐
          ┌─────│ PENDING (0) │──────┐
          │     └──────┬──────┘      │
          │            │             │
     用户取消      用户支付        管理员取消
          │            │             │
          ▼            ▼             ▼
     ┌────────┐  ┌────────┐    ┌────────┐
     │CANCELLED│  │PAID (1)│    │CANCELLED│
     │(status=-1)│  └──┬─────┘    │(status=-1)│
     └──────────┘     │           └──────────┘
                      │
                   管理员/卖家发货
                      │
                      ▼
                ┌───────────┐
                │SHIPPED (2)│
                └─────┬─────┘
                      │
                   用户确认收货
                      │
                      ▼
                ┌────────────┐
                │COMPLETED(3)│
                └────────────┘
```

> 注：CANCELLED 状态由 `order_cancel()` 实现，将 `status` 设为 -1 表示逻辑删除，同时恢复对应商品的库存。

---

## 五、错误码设计

### 5.1 统一错误码枚举

```c
typedef enum {
    /* 通用成功/失败 (0 ~ -9) */
    ERR_SUCCESS               =  0,   // 操作成功
    ERR_UNKNOWN               = -1,   // 未知错误
    ERR_NULL_POINTER          = -2,   // 空指针传入
    ERR_OUT_OF_MEMORY         = -3,   // 数组已满（无空槽位）
    ERR_INVALID_PARAM         = -4,   // 参数不合法（范围/格式）
    ERR_PERMISSION_DENIED     = -5,   // 权限不足

    /* 文件 I/O 错误 (-10 ~ -19) */
    ERR_FILE_NOT_FOUND        = -10,  // 文件不存在
    ERR_FILE_OPEN             = -11,  // 文件打开失败
    ERR_FILE_WRITE            = -12,  // 文件写入失败
    ERR_FILE_READ             = -13,  // 文件读取失败
    ERR_FILE_CORRUPT          = -14,  // 文件格式损坏（解析失败）
    ERR_FILE_RENAME           = -15,  // 临时文件重命名失败

    /* 用户相关错误 (-20 ~ -29) */
    ERR_USER_NOT_FOUND        = -20,  // 用户不存在
    ERR_USER_EXISTS           = -21,  // 用户名已存在
    ERR_USER_MAX_REACHED      = -22,  // 用户数达到 MAX_USERS
    ERR_USER_PASSWORD_WRONG   = -23,  // 密码错误
    ERR_USER_DISABLED         = -24,  // 用户已被禁用
    ERR_USERNAME_INVALID      = -25,  // 用户名格式非法
    ERR_PASSWORD_INVALID      = -26,  // 密码格式非法（长度/字符）
    ERR_USER_CURRENT          = -27,  // 不能对自己执行此操作（禁用自己）

    /* 商品相关错误 (-30 ~ -39) */
    ERR_GOODS_NOT_FOUND       = -30,  // 商品不存在
    ERR_GOODS_MAX_REACHED     = -31,  // 商品数达到 MAX_GOODS
    ERR_GOODS_OUT_OF_STOCK    = -32,  // 库存不足
    ERR_GOODS_INACTIVE        = -33,  // 商品已下架
    ERR_GOODS_PRICE_INVALID   = -34,  // 价格不合法（负值）
    ERR_GOODS_NAME_INVALID    = -35,  // 商品名称格式非法

    /* 订单相关错误 (-40 ~ -49) */
    ERR_ORDER_NOT_FOUND       = -40,  // 订单不存在
    ERR_ORDER_MAX_REACHED     = -41,  // 订单数达到 MAX_ORDERS
    ERR_ORDER_INVALID_STATUS  = -42,  // 当前状态不允许此操作
    ERR_ORDER_NOT_YOURS       = -43,  // 无权操作他人订单
    ERR_ORDER_CANNOT_CANCEL   = -44,  // 订单已无法取消（非 PENDING）
    ERR_ORDER_QUANTITY_INVALID= -45,  // 数量不合法（≤0 或超出限制）
    ERR_ORDER_EMPTY_CART      = -46,  // 下单数量为零（保留）

    /* 登录/会话错误 (-50 ~ -59) */
    ERR_NOT_LOGGED_IN         = -50,  // 未登录
    ERR_LOGIN_FAILED          = -51,  // 登录失败（综合用户名/密码错）
} ErrorCode;
```

### 5.2 错误码使用规则

1. 所有函数均返回 `int`，`>= 0` 表示成功（在某些函数中返回正数 ID），`< 0` 表示错误。
2. 调用方通过比较 `== ERR_SUCCESS (0)` 判断成功。
3. 错误码按模块分组，每组预留 10 个位置，便于后续扩展。
4. 全局统一错误码避免各模块各自定义 `#define` 导致的冲突或重复。

---

## 六、设计决策

### 6.1 为什么用数组而不是链表？

1. **任务约束明确要求**：用户最大 20、商品 200、订单 1000，均为已知的小规模上限，数组完全胜任。
2. **无动态内存分配**：本项目为C99 教学项目，禁止 `malloc`/`free`，数组是唯一合规的集合方案。
3. **内存连续、访问快速**：数组顺序存储在栈或数据段，CPU cache 友好；链表需要额外存储 `next`/`prev` 指针，插入删除虽为 O(1)，但遍历和随机访问均为 O(n) 且局部性差。
4. **简化实现与调试**：数组可用下标直接索引（`users[i]`），调试时可在 IDE 中直接查看整个数组内容；链表的手动指针操作容易引入悬挂指针、内存泄漏等难以排查的错误。
5. **删除策略**：数组删除可采用「惰性标记」（如 `user_id = 0`）而非物理移动，以避免 O(n) 搬移开销；仅在必要时（如文件序列化）跳过无效槽位。

**结论**：给定规模上限小、禁动态分配、教学优先的场景，数组是比链表更合适的选择。

### 6.2 为什么用文本文件而不是二进制？

1. **可读性 & 教学目的**：CSV 文本文件可用任何编辑器（vim, nano, VS Code）直接查看和修改，学员可以直观理解数据是如何存储的。二进制文件需要额外工具（`od`, `hexdump`）才能解读。
2. **调试便利**：运行时若数据异常，直接 `cat users.txt` 即可确认内容；二进制则需要专门编写 dump 函数。
3. **跨平台 & 版本控制友好**：文本文件 diff 清晰，适合放在 Git 仓库中追踪变更；二进制文件的 diff 基本不可读。
4. **解析简单**：对于本项目的小数据量（最多 1000 条订单 × 7 列），`fgets`+`strtok`/`sscanf` 的解析开销完全可以忽略。
5. **关于性能**：在 200 条商品、1000 条订单的规模下，文本解析的额外耗时低于 1ms，不构成性能瓶颈。二进制格式的优势（紧凑、解析快）在小数据量下毫无意义。

**结论**：教学与调试优先级远高于微小的性能差异，文本 CSV 是最佳选择。

### 6.3 错误码为什么这样设计？

1. **统一枚举而非分散 #define**：同一项目中可能出现多个头文件定义 `#define SUCCESS 0` 导致重定义冲突。使用 `enum` 由编译器保证符号唯一性。
2. **按功能域分组 + 预留区间**：
   - 通用错误 (0 ~ -9)：指针、参数等基础检查。
   - 文件错误 (-10 ~ -19)：I/O 相关，与业务逻辑解耦。
   - 用户错误 (-20 ~ -29)、商品错误 (-30 ~ -39)、订单错误 (-40 ~ -49)：各业务模块独立区间。
   - 每组预留 10 个位置，后续扩展新错误码时不会打乱已有编号。
3. **正数表示成功（或返回 ID）**：很多函数如 `user_register()` 调用成功后需返回新用户的 `user_id`（>0），返回值 `>= 0` 统一表示成功，`< 0` 表示错误，无需设计输出参数。
4. **层级细化而非笼统**：例如区分 `ERR_FILE_NOT_FOUND` 和 `ERR_FILE_OPEN`，调用方可以根据不同的错误码向用户展示不同的提示信息，而不是笼统地报"文件错误"。

**结论**：按功能分组的统一枚举，兼顾了可扩展性、可读性和 C 语言的类型安全性。

---

### 6.4 附：ID 范围与数组容量的关系

有读者可能会问：user_id 范围为什么是 1–20（而不是更大）？

- `MAX_USERS = 20` 是数组的物理容量，user_id 本质上是数组的「逻辑索引」。既然数组最多放 20 人，ID 上限也应设为 20，这样 user_id 可以直接用作数组下标（`users[user_id - 1]`），或者至少让范围与容量直观对应，避免混淆。
- 如果设为 1–9999 会给读者以「系统支持 9999 个用户」的错觉，但实际上 `users[20]` 只存得下 20 个。要么扩容数组（改变 MAX_USERS），要么缩小 ID 范围——对于教学项目，让 ID 范围等于数组容量是最直观的做法。
- 同理 goods_id 上限 = MAX_GOODS = 200，order_id 上限 = MAX_ORDERS = 1000。

> 如需支持更多用户，只需修改 `MAX_USERS` 常量即可同步扩展 ID 范围。