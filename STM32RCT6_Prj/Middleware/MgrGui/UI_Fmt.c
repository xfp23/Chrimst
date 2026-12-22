/**
 * @file    UI_Fmt.c
 * @brief   有界字符串拼接实现。所有写入都检查容量，永不越界。
 */
#include "UI_Fmt.h"

#define FMT_MAX_DIGITS 10U

void UI_Str_Init(UI_Str *s, char *buf, uint8_t cap)
{
    if (s == 0) { return; }
    s->buf = buf;
    s->cap = (buf != 0) ? cap : 0U;
    s->len = 0U;
    if (s->cap > 0U) { s->buf[0] = '\0'; }
}

void UI_Str_PutChar(UI_Str *s, char c)
{
    if ((s == 0) || (s->cap == 0U)) { return; }
    if ((uint8_t)(s->len + 1U) < s->cap) {
        s->buf[s->len] = c;
        s->len++;
        s->buf[s->len] = '\0';
    }
}

void UI_Str_Put(UI_Str *s, const char *text)
{
    if (text == 0) { return; }
    while (*text != '\0') {
        UI_Str_PutChar(s, *text);
        text++;
    }
}

void UI_Str_PutUInt(UI_Str *s, uint32_t value, uint8_t min_digits)
{
    char    tmp[FMT_MAX_DIGITS];
    uint8_t n = 0U;

    if (min_digits > FMT_MAX_DIGITS) { min_digits = (uint8_t)FMT_MAX_DIGITS; }
    do {
        tmp[n] = (char)('0' + (value % 10U));
        value /= 10U;
        n++;
    } while ((value != 0U) && (n < FMT_MAX_DIGITS));

    while (min_digits > n) {
        UI_Str_PutChar(s, '0');
        min_digits--;
    }
    while (n > 0U) {
        n--;
        UI_Str_PutChar(s, tmp[n]);
    }
}

void UI_Str_PutFixed(UI_Str *s, int32_t scaled, uint8_t decimals)
{
    uint32_t mag = (scaled < 0) ? (0U - (uint32_t)scaled) : (uint32_t)scaled;
    uint32_t div = 1U;
    uint8_t  i;

    if (decimals > 6U) { decimals = 6U; }
    for (i = 0U; i < decimals; i++) { div *= 10U; }

    if (scaled < 0) { UI_Str_PutChar(s, '-'); }
    UI_Str_PutUInt(s, mag / div, 1U);
    if (decimals > 0U) {
        UI_Str_PutChar(s, '.');
        UI_Str_PutUInt(s, mag % div, decimals);
    }
}

const char *UI_Str_Get(const UI_Str *s)
{
    return ((s != 0) && (s->buf != 0)) ? s->buf : "";
}

bool UI_Fmt_FloatToFixed(float value, int32_t scale, int32_t min_scaled, int32_t max_scaled, int32_t *out)
{
    float scaled;

    if ((out == 0) || (scale <= 0)) { return false; }
    scaled = value * (float)scale;
    /* NaN 与 Inf 会使下面的比较为假，直接被拒绝 */
    if (!((scaled >= (float)min_scaled) && (scaled <= (float)max_scaled))) { return false; }
    scaled += (scaled >= 0.0f) ? 0.5f : -0.5f;
    *out = (int32_t)scaled;
    return true;
}