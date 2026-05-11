# Makefile — WhaleMarket 交易平台
#
# 使用方式:
#   make          — 编译
#   make run      — 编译并运行
#   make clean    — 清理
#   make test     — 编译并运行测试数据
#   make init     — 创建 data 目录和示例数据文件

CC       = gcc
CFLAGS   = -std=c99 -Wall -Wextra -I include/whale_space -DWHALE_IMPLEMENTATION
LDFLAGS  =
SRCDIR   = src
BINDIR   = bin
DATADIR  = data

SRCS     = $(SRCDIR)/main.c
OBJS     = $(SRCS:.c=.o)
TARGET   = $(BINDIR)/whale

# ── 构建规则 ────────────────────────────────────────────────

all: $(TARGET)

$(TARGET): $(OBJS) | $(BINDIR)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BINDIR):
	mkdir -p $(BINDIR)

# ── 运行 ──────────────────────────────────────────────────────

run: $(TARGET)
	./$(TARGET) $(DATADIR)

# ── 测试（预置数据） ─────────────────────────────────────────

test: init $(TARGET)
	@echo "=== WhaleMarket 测试运行 ==="
	@./$(TARGET) $(DATADIR)

init: $(DATADIR)/users.txt $(DATADIR)/goods.txt $(DATADIR)/orders.txt

# ── 数据文件初始化 ──────────────────────────────────────────

$(DATADIR):
	mkdir -p $(DATADIR)

$(DATADIR)/users.txt: | $(DATADIR)
	@echo "创建示例用户数据..."
	@printf "user_id,username,password,role,is_active\n" > $(DATADIR)/users.txt
	@printf "1,admin,admin123,1,1\n" >> $(DATADIR)/users.txt
	@printf "2,alice,pass1234,0,1\n" >> $(DATADIR)/users.txt
	@printf "3,bob,pass5678,0,1\n" >> $(DATADIR)/users.txt

$(DATADIR)/goods.txt: | $(DATADIR)
	@echo "创建示例商品数据..."
	@printf "goods_id,name,price,stock,seller_id,is_active\n" > $(DATADIR)/goods.txt
	@printf "1,『C Primer Plus』中文版,6999,10,2,1\n" >> $(DATADIR)/goods.txt
	@printf "2,机械键盘青轴,29900,5,2,1\n" >> $(DATADIR)/goods.txt
	@printf "3,27寸4K显示器,199900,3,3,1\n" >> $(DATADIR)/goods.txt
	@printf "4,USB-C扩展坞,12900,20,3,1\n" >> $(DATADIR)/goods.txt

$(DATADIR)/orders.txt: | $(DATADIR)
	@echo "创建示例订单数据..."
	@printf "order_id,buyer_id,goods_id,quantity,total_price,status,order_time\n" > $(DATADIR)/orders.txt
	@printf "1,3,1,1,6999,2,2026-05-10 10:30:00\n" >> $(DATADIR)/orders.txt
	@printf "2,2,4,2,25800,1,2026-05-10 11:00:00\n" >> $(DATADIR)/orders.txt

# ── 清理 ──────────────────────────────────────────────────────

clean:
	rm -rf $(BINDIR) $(OBJS)

distclean: clean
	rm -rf $(DATADIR)

.PHONY: all run test init clean distclean