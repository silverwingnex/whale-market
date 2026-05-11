/* whale_util.h
 * WhaleMarket 通用工具模块
 * 标准: C99
 *
 * ── 设计核心 ──
 * 1. 安全输入：用 fgets 代替 scanf("%s")，防止缓冲区溢出
 * 2. 安全字符串：strncpy + 手动 \0 保证
 * 3. 通用校验函数，供其他模块调用
 */

#ifndef WHALE_UTIL_H
#define WHALE_UTIL_H

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "whale_types.h"

/* ============================================================
 * 函数声明
 * ============================================================ */

int   util_input_str(char *buf, size_t size, const char *prompt);
int   util_input_int(int *out, const char *prompt);
int   util_input_int_range(int *out, const char *prompt, int min, int max);
int   util_confirm(const char *prompt);
int   util_strcpy_safe(char *dst, const char *src, size_t dst_size);
int   util_str_is_valid_username(const char *name);
int   util_str_is_valid_password(const char *pwd);
int   util_str_is_valid_goods_name(const char *name);
char* util_get_time_str(char *buf);
void  util_clear_stdin(void);
void  util_pause(void);
char* util_price_to_str(int price_cents, char *buf);

/* ============================================================
 * 实现部分
 * ============================================================ */
#ifdef WHALE_IMPLEMENTATION

/* ---------- util_input_str ----------
 * 安全读取一行字符串
 *
 * ⚠️ 关键点：fgets 会保留换行符，必须手动去掉。
 *    如果输入超过 size-1，fgets 不读到换行，需要清空 stdin。
 *
 * 测试用例：
 *   输入 "hello\n"      → buf = "hello", return SUCCESS
 *   输入 "ABCD...123" (31 chars) → buf = full, 无换行, 清stdin
 *   输入 Ctrl+D        → buf = "", return ERR_UNKNOWN, feof(stdin)=1
 */
int util_input_str(char *buf, size_t size, const char *prompt)
{
    if (buf == NULL || size == 0)
        return ERR_NULL_POINTER;

    if (prompt != NULL)
        fputs(prompt, stdout);

    if (fgets(buf, (int)size, stdin) == NULL) {
        /* EOF 或读取错误 */
        buf[0] = '\0';
        clearerr(stdin);
        return feof(stdin) ? ERR_UNKNOWN : ERR_FILE_READ;
    }

    /* 去除末尾换行符：fgets 保留换行符 */
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /* 输入过长被截断，清空 stdin 残留 */
        util_clear_stdin();
    }

    return ERR_SUCCESS;
}

/* ---------- util_input_int ----------
 * 读取一行并用 sscanf 解析整数
 * 最多重试 3 次
 */
int util_input_int(int *out, const char *prompt)
{
    char line[32];
    int ret;
    int attempts = 3;

    while (attempts-- > 0) {
        ret = util_input_str(line, sizeof(line), prompt);
        if (ret != ERR_SUCCESS)
            return ret;

        if (sscanf(line, "%d", out) == 1)
            return ERR_SUCCESS;

        printf("  输入无效，请输入一个整数（剩余 %d 次）\n", attempts);
    }

    return ERR_INVALID_PARAM;
}

/* ---------- util_input_int_range ----------
 * 读取指定范围内的整数
 */
int util_input_int_range(int *out, const char *prompt, int min, int max)
{
    int ret = util_input_int(out, prompt);
    if (ret != ERR_SUCCESS)
        return ret;

    if (*out < min || *out > max) {
        printf("  输入超出范围 [%d, %d]\n", min, max);
        return ERR_INVALID_PARAM;
    }

    return ERR_SUCCESS;
}

/* ---------- util_confirm ----------
 * y/n 确认
 */
int util_confirm(const char *prompt)
{
    char buf[8];
    if (util_input_str(buf, sizeof(buf), prompt) != ERR_SUCCESS)
        return 0;

    return (buf[0] == 'y' || buf[0] == 'Y');
}

/* ---------- util_strcpy_safe ----------
 * 安全字符串复制：始终 \0 结尾，截断返回错误
 *
 * ⚠️ 坑：strncpy(dst, src, n) 在 src 长度 ≥ n 时不加 \0！
 *    本函数强制 dst[dst_size-1] = '\0'
 */
int util_strcpy_safe(char *dst, const char *src, size_t dst_size)
{
    if (dst == NULL || src == NULL)
        return ERR_NULL_POINTER;
    if (dst_size == 0)
        return ERR_INVALID_PARAM;

    size_t src_len = strlen(src);
    if (src_len >= dst_size) {
        /* 截断：复制 dst_size-1 字节，末尾置 \0，返回错误 */
        memcpy(dst, src, dst_size - 1);
        dst[dst_size - 1] = '\0';
        return ERR_INVALID_PARAM;
    }

    memcpy(dst, src, src_len + 1);  /* 包括 \0 */
    return ERR_SUCCESS;
}

/* ---------- util_str_is_valid_username ----------
 * 规则：1-31 字符，字母/数字/下划线，首位不能是数字
 */
int util_str_is_valid_username(const char *name)
{
    if (name == NULL || name[0] == '\0')
        return 0;

    size_t len = strlen(name);
    if (len > MAX_USERNAME - 1)  /* 留 1 给 \0 */
        return 0;

    /* 首位不能是数字 */
    if (isdigit((unsigned char)name[0]))
        return 0;

    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (!isalnum(c) && c != '_')
            return 0;
    }

    return 1;
}

/* ---------- util_str_is_valid_password ----------
 * 规则：6-31 字符，可见 ASCII（32-126）
 */
int util_str_is_valid_password(const char *pwd)
{
    if (pwd == NULL || pwd[0] == '\0')
        return 0;

    size_t len = strlen(pwd);
    if (len < 6 || len > MAX_PASSWORD - 1)
        return 0;

    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)pwd[i];
        if (c < 32 || c > 126)
            return 0;
    }

    return 1;
}

/* ---------- util_str_is_valid_goods_name ----------
 * 规则：1-63 字符，可见字符，不含逗号
 * 不含逗号是为了 CSV 兼容
 */
int util_str_is_valid_goods_name(const char *name)
{
    if (name == NULL || name[0] == '\0')
        return 0;

    size_t len = strlen(name);
    if (len > MAX_GOODS_NAME - 1)
        return 0;

    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c < 32 || c > 126 || c == ',')
            return 0;
    }

    return 1;
}

/* ---------- util_get_time_str ----------
 * 获取当前时间字符串 "YYYY-MM-DD HH:MM:SS"
 */
char* util_get_time_str(char *buf)
{
    if (buf == NULL)
        return NULL;

    time_t now = time(NULL);
    struct tm *tm_local = localtime(&now);

    strftime(buf, TIME_STR_LEN, "%Y-%m-%d %H:%M:%S", tm_local);
    return buf;
}

/* ---------- util_clear_stdin ----------
 * 清空标准输入缓冲区
 *
 * 场景：fgets 截断后，残留字符会污染下一次输入
 */
void util_clear_stdin(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/* ---------- util_pause ----------
 * 按任意键继续
 */
void util_pause(void)
{
    printf("\n按 Enter 键继续...");
    while (getchar() != '\n' && getchar() != EOF)
        ;
}

/* ---------- util_price_to_str ----------
 * 将分转换为元字符串
 * 示例：19900 → "199.00", 500 → "5.00"
 */
char* util_price_to_str(int price_cents, char *buf)
{
    if (buf == NULL)
        return NULL;

    int yuan  = price_cents / 100;
    int jiao  = (price_cents / 10) % 10;
    int fen   = price_cents % 10;
    snprintf(buf, 16, "%d.%d%d", yuan, jiao, fen);
    return buf;
}

#endif /* WHALE_IMPLEMENTATION */
#endif /* WHALE_UTIL_H */