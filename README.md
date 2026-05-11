# 🐋 WhaleMarket 命令行交易平台

> 教学项目 | 纯 C99 | 静态数组 + CSV 持久化 | 零动态内存

一个面向 C 语言初学者的命令行交易系统教学项目，模拟了**多用户 B2C 电商平台**的核心业务流程：用户注册登录、商品管理、下单支付、订单生命周期管理。

---

## 目录

- [快速开始](#快速开始)
- [项目结构](#项目结构)
- [用户角色](#用户角色)
- [功能清单](#功能清单)
- [编译与运行](#编译与运行)
- [数据文件](#数据文件)
- [常见问题](#常见问题)
- [项目维护指南](#项目维护指南)

---

## 快速开始

```bash
# 1. 进入项目
cd ~/projects/whale market

# 2. 编译并初始化测试数据（一键到位）
make test

# 3. 测试账号
#    管理员: admin / admin123
#    普通用户: alice / pass1234
#    普通用户: bob   / pass5678

# 4. 或者手动启动
make run
```

---

## 项目结构

```
whale market/
├── Makefile                      # 构建系统
├── README.md                     # 本文件
├── NOTES.md                      # 教学要点（为什么这么设计 + 常见坑）
├── include/                      # 头文件（也是源码，.h-only 单文件架构）
│   └── whale_space/
│       ├── whale_types.h         # 核心类型：结构体、枚举、常量
│       ├── whale_util.h          # 工具函数：安全字符串、时间
│       ├── whale_file.h          # 文件 I/O：CSV 读写、持久化
│       ├── whale_user.h          # 用户模块：注册、登录、管理
│       ├── whale_goods.h         # 商品模块：CRUD、搜索、上下架
│       ├── whale_order.h         # 订单模块：创建、支付、取消、完成
│       └── whale_menu.h          # 菜单系统：主菜单、买家菜单、管理员菜单
└── src/
    └── main.c                    # 程序入口（唯一 .c 文件）
```

### 为什么只有一个 .c 文件？

这是 **单文件头文件库（.h-only）** 架构。所有代码写在 `.h` 里，`main.c` 只需：

```c
#define WHALE_IMPLEMENTATION   // ← 告诉头文件"把实现编译进来"
#include "whale_menu.h"         // ← 展开所有模块
```

对初学者来说的好处：
- 没有链接错误（`undefined reference`）
- 不用写 CMakeLists.txt 或处理多文件编译
- 一个 `gcc` 命令就能编译
- 模块依然清晰分离（按头文件划分）

---

## 用户角色

| 角色 | 说明 | 权限 |
|------|------|------|
| **管理员** (`role=1`) | 系统运营者 | 管理所有用户（禁用/启用）、查看所有商品和订单 |
| **普通用户** (`role=0`) | 买家兼卖家 | 既是卖家可发布商品，也是买家可购买他人商品 |

> **设计特点**：每个用户同时拥有买家身份和卖家身份，不需要切换账号即可卖东西和买东西。

---

## 功能清单

### 未登录状态（主菜单）

| 选项 | 功能 | 说明 |
|------|------|------|
| 1 | 登录 | 用户名 + 密码验证 |
| 2 | 注册新用户 | 自动分配 user_id |
| 3 | 浏览商品 | 只读查看所有上架商品 |
| 4 | 搜索商品 | 按关键字模糊匹配 |
| 0 | 退出系统 | 自动保存数据 |

### 买家/卖家菜单（登录后）

**买家功能：**

| 选项 | 功能 | 说明 |
|------|------|------|
| 1 | 浏览商品 | 查看所有上架商品 |
| 2 | 搜索商品 | 关键字搜索 |
| 3 | 购买商品 | 输入商品 ID + 数量 → 自动计算总价 |
| 4 | 我的订单 | 查看自己的所有订单 |
| 5 | 取消订单 | 仅限**待支付**状态的订单 |
| 6 | 支付订单 | 将待支付 → 已支付 |
| 7 | 确认收货 | 将已发货/已支付 → 已完成 |

**卖家功能：**

| 选项 | 功能 | 说明 |
|------|------|------|
| 8 | 我的商品 | 查看自己发布的商品 |
| 9 | 添加商品 | 填写名称、价格、库存 |
| 10 | 修改商品 | 修改名称/价格/库存 |
| 11 | 上架/下架 | 控制商品是否可见可购买 |

### 管理员菜单

| 选项 | 功能 | 说明 |
|------|------|------|
| 1 | 用户管理 | 查看所有用户信息 |
| 2 | 所有商品 | 含下架商品 |
| 3 | 所有订单 | 所有用户的订单 |
| 4 | 搜索商品 | 全局搜索 |
| 5 | 禁用/启用用户 | 不能操作自己 |

---

## 编译与运行

### 基本命令

```bash
make              # 编译（生成 bin/whale）
make run          # 编译 + 运行
make test         # 编译 + 初始化测试数据 + 运行
make clean        # 清理生成的二进制和 .o
make distclean    # 清理数据文件 + 二进制
```

### 手动编译

```bash
gcc -std=c99 -Wall -Wextra -I include/whale_space \
    -DWHALE_IMPLEMENTATION src/main.c -o bin/whale
```

### 指定数据目录

```bash
./bin/whale ./my_data
# 默认使用 ./data/
```

### 快捷运行（不重新编译）

```bash
./bin/whale
```

---

## 数据文件

所有数据存储在 **CSV 文本文件**中，可用 Excel / VSCode 直接打开编辑。

### `data/users.txt`

```
user_id,username,password,role,is_active
1,admin,admin123,1,1
2,alice,pass1234,0,1
3,bob,pass5678,0,1
```

| 字段 | 类型 | 约束 |
|------|------|------|
| user_id | int | 1–20，自动分配 |
| username | string | 1–31 字符，字母/数字/下划线，不能数字开头 |
| password | string | 6–31 可见字符 |
| role | int | 0=普通用户, 1=管理员 |
| is_active | int | 0=禁用, 1=活跃 |

### `data/goods.txt`

```
goods_id,name,price,stock,seller_id,is_active
1,『C Primer Plus』中文版,6999,10,2,1
2,机械键盘青轴,29900,5,2,1
3,27寸4K显示器,199900,3,3,1
```

| 字段 | 类型 | 约束 |
|------|------|------|
| goods_id | int | 1–200，自动分配 |
| name | string | 1–63 字符，**不能含逗号** |
| price | int | 单位：分，0–99999999（≈¥999,999） |
| stock | int | 0–9999 |
| seller_id | int | 外键 → user_id |
| is_active | int | 0=下架, 1=上架 |

> **价格单位是"分"**。例如 `6999` = ¥69.99。显示时自动转为 `¥69.99`。

### `data/orders.txt`

```
order_id,buyer_id,goods_id,quantity,total_price,status,order_time
1,3,1,1,6999,2,2026-05-10 10:30:00
2,2,4,2,25800,1,2026-05-10 11:00:00
```

| 字段 | 类型 | 约束 |
|------|------|------|
| order_id | int | 1–1000，自动分配 |
| buyer_id | int | 外键 → user_id |
| goods_id | int | 外键 → goods_id |
| quantity | int | 1–999 |
| total_price | int | 下单时快照（分） |
| status | int | 0=待支付, 1=已支付, 2=已发货, 3=已完成, -1=已取消 |
| order_time | string | `YYYY-MM-DD HH:MM:SS` |

### 修改数据文件

直接编辑 CSV 文件后重新运行程序即可，程序启动时自动加载。

```bash
# 示例：手动添加一个商品
echo "5,蓝牙耳机,15900,50,2,1" >> data/goods.txt

# 重新运行
make run
```

---

## 常见问题

### Q: 编译报错 `undefined reference`

确保在编译时传递了 `-DWHALE_IMPLEMENTATION` 标志。Makefile 已自动处理，手动编译时注意加上。

### Q: 数据文件不见了

首次运行会自动创建空的 CSV 文件（含表头）。如果删了 data 目录，运行 `make init` 或 `make test` 重建示例数据。

### Q: 提示"用户不存在"

测试账号仅 `admin / admin123`、`alice / pass1234`、`bob / pass5678`。或者注册一个新用户。

### Q: 商品名输不了中文

在 Windows CMD 中需切换到 UTF-8 编码：`chcp 65001`。Linux/macOS 终端默认 UTF-8，无此问题。

### Q: 价格显示不对

价格内部以"分"为单位存储。`9999` 分 = ¥99.99。检查 goods.txt 中的价格字段是否正确。

### Q: 买了东西不想付钱怎么办

在订单状态为**待支付**时，使用"取消订单"功能即可取消，库存会自动恢复。

---

## 项目维护指南

### 给助教/维护者的检查清单

每次提交代码前检查：

```bash
# 1. 零警告编译
make clean && make
# 预期输出：无 warning

# 2. 测试运行
make test
# 手动测试：登录 → 注册 → 购买 → 支付 → 确认收货

# 3. 检查所有 .h 文件有 include guard
grep -l "ifndef" include/whale_space/*.h | wc -l
# 预期输出：7（所有 7 个头文件都有 guard）
```

### 添加新功能的标准流程

1. 在 `whale_types.h` 中添加结构体/枚举
2. 创建新模块的头文件（如 `whale_cart.h`）
3. 在 `whale_menu.h` 的 buyer_menu 中添加菜单选项
4. 在 `whale_file.h` 中添加 `file_load_xxx` / `file_save_xxx`
5. 在 `main.c` 的 `main()` 中添加 load 和 save 调用

### 代码规范

- 文件名：`whale_模块名.h`（全部小写）
- 函数名前缀：`模块_功能()`，如 `user_login()`
- 错误码：负值，函数声明为 `int` 返回类型
- 字符串操作：必须用 `util_strcpy_safe()`，禁止裸 `strcpy`
- 数组访问：先用 `IS_VALID_XXX_ID()` 宏检查
- 变量声明：C99 要求在代码块开头，但在 `for` 循环内声明允许

### 备份与恢复

所有用户数据存储在 `data/` 目录。备份只需：

```bash
cp -r data/ data_backup/
```

恢复：

```bash
rm -rf data/
cp -r data_backup/ data/
```

### 重置为初始状态

```bash
make distclean   # 清除数据文件和二进制
make test        # 重建示例数据
```

### 使用 Git 管理

```bash
# 初始化
git init
git add -A
git commit -m "init: WhaleMarket v1.0"

# .gitignore 建议
echo "bin/" > .gitignore
echo "data/" >> .gitignore
echo "*.o" >> .gitignore
echo "*.tmp" >> .gitignore
```

---

## 设计决策

详细设计决策请参阅 [NOTES.md](NOTES.md) 的"教学要点"和"常见陷阱"章节。

核心设计哲学：
- **C99 标准**：跨平台兼容，不依赖 C11+ 特性
- **零动态内存**：避开 malloc/free 的复杂性，专注于逻辑
- **CSV 文本文件**：可读可编辑，便于调试和教学检查
- **WHALE_IMPLEMENTATION 模式**：单文件编译，降低构建复杂度

---

> 本项目仅用于教学目的。请勿用于生产环境。
> 版本: v1.0 | 最后更新: 2026-05-11