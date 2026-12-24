/**
 * @file    UI_Fmt.h
 * @brief   不依赖 stdio/libm 的有界字符串拼接与浮点转定点。
 * @note    嵌入式上不要用 sprintf/snprintf 打印 float：newlib 会占用约 1KB 栈，
 *          打印 %f 还会调用 malloc，栈/堆配置不足时会直接 HardFault。
 */
#ifndef UI_FMT_H
#define UI_FMT_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    char   *buf;
    uint8_t cap;     /* 缓冲区总容量（含结尾 '\0'） */
    uint8_t len;
} UI_Str;

void        UI_Str_Init(UI_Str *s, char *buf, uint8_t cap);
void        UI_Str_PutChar(UI_Str *s, char c);
void        UI_Str_Put(UI_Str *s, const char *text);
/** 十进制无符号数，不足 min_digits 位前补 0。 */
void        UI_Str_PutUInt(UI_Str *s, uint32_t value, uint8_t min_digits);
/** 定点数：scaled 为放大 10^decimals 倍的整数，例如 (235, 1) -> "23.5"。 */
void        UI_Str_PutFixed(UI_Str *s, int32_t scaled, uint8_t decimals);
const char *UI_Str_Get(const UI_Str *s);

/**
 * float -> 定点整数，带范围检查。NaN、Inf、超出 [min_scaled, max_scaled] 时返回 false，
 * 不会产生未定义行为，也不会让后续格式化写出超长字符串。
 */
bool UI_Fmt_FloatToFixed(float value, int32_t scale, int32_t min_scaled, int32_t max_scaled, int32_t *out);

#endif /* UI_FMT_H */
