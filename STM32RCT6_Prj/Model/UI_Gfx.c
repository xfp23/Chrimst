
#include "UI_Gfx.h"
#include "UI_Config.h"
#include "UI_CjkFont.h"

/* 雪花：三条主轴及正向端点的两条分枝，负向端点做中心对称。 */
typedef struct { int8_t dx, dy; int8_t branch[2][2]; } FlakeAxis;
static const FlakeAxis k_flake[3] = {
    { 13,  0, {{-3,  3}, {-3, -3}} },
    {  6, 11, {{-4, -1}, { 1, -4}} },
    { -6, 11, {{-1, -4}, { 4, -1}} },
};

#define HEADER_H        12
#define LIST_ROWS       4U
#define LIST_Y0         25
#define LIST_ROW_H      12

static uint16_t NextCodepoint(const uint8_t **text)
{
    const uint8_t *p = *text;
    uint16_t codepoint;

    if (p[0] < 0x80U)
    {
        *text = p + 1;
        return p[0];
    }
    if (((p[0] & 0xF0U) == 0xE0U) && (p[1] != 0U) && (p[2] != 0U) &&
        ((p[1] & 0xC0U) == 0x80U) && ((p[2] & 0xC0U) == 0x80U))
    {
        codepoint = (uint16_t)(((uint16_t)(p[0] & 0x0FU) << 12) |
                               ((uint16_t)(p[1] & 0x3FU) << 6) |
                               (uint16_t)(p[2] & 0x3FU));
        *text = p + 3;
        return codepoint;
    }
    *text = p + 1;
    return (uint16_t)'?';
}

static int16_t FindCjkGlyph(uint16_t codepoint)
{
    uint16_t low = 0U;
    uint16_t high = UI_CJK_GLYPH_COUNT;

    while (low < high)
    {
        uint16_t mid = (uint16_t)(low + (high - low) / 2U);
        if (UI_CJK_CODEPOINTS[mid] < codepoint)
        {
            low = (uint16_t)(mid + 1U);
        }
        else
        {
            high = mid;
        }
    }
    return ((low < UI_CJK_GLYPH_COUNT) && (UI_CJK_CODEPOINTS[low] == codepoint))
               ? (int16_t)low
               : -1;
}

static uint8_t CjkGlyphSize(const u8g2_t *u)
{
    return (u->font_info.max_char_height <= 10) ? 10U : 12U;
}

u8g2_uint_t UI_Gfx_DrawText(u8g2_t *u, int16_t x, int16_t baseline, const char *text)
{
    const uint8_t *p = (const uint8_t *)text;
    uint8_t size = CjkGlyphSize(u);

    if (text == 0)
    {
        return (u8g2_uint_t)x;
    }
    while (*p < 0x80U)
    {
        if (*p == 0U)
        {
            return u8g2_DrawStr(u, (u8g2_uint_t)x, (u8g2_uint_t)baseline, text);
        }
        p++;
    }
    p = (const uint8_t *)text;
    while (*p != 0U)
    {
        uint16_t codepoint = NextCodepoint(&p);
        int16_t glyph_index;

        if (codepoint < 0x80U)
        {
            int8_t advance = u8g2_GetGlyphWidth(u, codepoint);
            u8g2_DrawGlyph(u, (u8g2_uint_t)x, (u8g2_uint_t)baseline, codepoint);
            x = (int16_t)(x + advance);
            continue;
        }

        glyph_index = FindCjkGlyph(codepoint);
        if (glyph_index < 0)
        {
            int8_t advance = u8g2_GetGlyphWidth(u, (uint16_t)'?');
            u8g2_DrawGlyph(u, (u8g2_uint_t)x, (u8g2_uint_t)baseline, (uint16_t)'?');
            x = (int16_t)(x + advance);
            continue;
        }

        {
            const uint8_t *bitmap = (size == 10U)
                                        ? UI_CJK_BITMAP10[glyph_index]
                                        : UI_CJK_BITMAP12[glyph_index];
            uint8_t row;
            uint8_t col;
            int16_t top = (int16_t)(baseline - size + 1);
            for (row = 0U; row < size; row++)
            {
                for (col = 0U; col < size; col++)
                {
                    uint16_t bit = (uint16_t)row * size + col;
                    if ((bitmap[bit / 8U] & (uint8_t)(0x80U >> (bit % 8U))) != 0U)
                    {
                        u8g2_DrawPixel(u, (u8g2_uint_t)(x + col), (u8g2_uint_t)(top + row));
                    }
                }
            }
            x = (int16_t)(x + size);
        }
    }
    return (u8g2_uint_t)x;
}

int16_t UI_Gfx_GetTextWidth(u8g2_t *u, const char *text)
{
    const uint8_t *p = (const uint8_t *)text;
    int16_t width = 0;
    uint8_t size = CjkGlyphSize(u);

    if (text == 0)
    {
        return 0;
    }
    while (*p < 0x80U)
    {
        if (*p == 0U)
        {
            return (int16_t)u8g2_GetStrWidth(u, text);
        }
        p++;
    }
    p = (const uint8_t *)text;
    while (*p != 0U)
    {
        uint16_t codepoint = NextCodepoint(&p);
        if (codepoint < 0x80U)
        {
            width = (int16_t)(width + u8g2_GetGlyphWidth(u, codepoint));
        }
        else if (FindCjkGlyph(codepoint) >= 0)
        {
            width = (int16_t)(width + size);
        }
        else
        {
            width = (int16_t)(width + u8g2_GetGlyphWidth(u, (uint16_t)'?'));
        }
    }
    return width;
}

uint8_t UI_Gfx_BatteryBars(uint8_t percent)
{
    if (percent >= 75U) { return 4U; }
    if (percent >= 50U) { return 3U; }
    if (percent >= 25U) { return 2U; }
    return (percent > 0U) ? 1U : 0U;
}

void UI_Gfx_Battery(u8g2_t *u, int16_t x, int16_t y, uint8_t percent, bool charging)
{
    uint8_t n = UI_Gfx_BatteryBars(percent);
    uint8_t i;

    u8g2_DrawFrame(u, x, y, 17, 8);
    u8g2_DrawBox(u, x + 17, y + 2, 2, 4);
    for (i = 0U; i < n; i++) {
        u8g2_DrawBox(u, x + 2 + (int16_t)(i * 3U), y + 2, 2, 4);
    }
    if (charging) {   /* 闪电 */
        u8g2_DrawLine(u, x - 2, y + 1, x - 6, y + 4);
        u8g2_DrawLine(u, x - 6, y + 4, x - 3, y + 4);
        u8g2_DrawLine(u, x - 3, y + 4, x - 5, y + 7);
    }
}

void UI_Gfx_Bell(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawLine(u, x + 1, y + 6, x + 2, y + 3);
    u8g2_DrawLine(u, x + 2, y + 3, x + 4, y + 1);
    u8g2_DrawLine(u, x + 4, y + 1, x + 6, y + 3);
    u8g2_DrawLine(u, x + 6, y + 3, x + 7, y + 6);
    u8g2_DrawHLine(u, x, y + 7, 9);
    u8g2_DrawPixel(u, x + 4, y);
    u8g2_DrawDisc(u, x + 4, y + 8, 1, U8G2_DRAW_ALL);
}

void UI_Gfx_Tree(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawPixel(u, x + 16, y);
    u8g2_DrawLine(u, x + 16, y + 2, x + 7,  y + 12);
    u8g2_DrawLine(u, x + 16, y + 2, x + 25, y + 12);
    u8g2_DrawLine(u, x + 7,  y + 12, x + 25, y + 12);
    u8g2_DrawLine(u, x + 16, y + 8, x + 4,  y + 21);
    u8g2_DrawLine(u, x + 16, y + 8, x + 28, y + 21);
    u8g2_DrawLine(u, x + 4,  y + 21, x + 28, y + 21);
    u8g2_DrawLine(u, x + 16, y + 15, x + 1,  y + 29);
    u8g2_DrawLine(u, x + 16, y + 15, x + 31, y + 29);
    u8g2_DrawLine(u, x + 1,  y + 29, x + 31, y + 29);
    u8g2_DrawBox(u, x + 13, y + 29, 7, 4);
}

void UI_Gfx_AlarmClock(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawCircle(u, x + 16, y + 17, 9, U8G2_DRAW_ALL);
    u8g2_DrawLine(u, x + 16, y + 17, x + 16, y + 11);
    u8g2_DrawLine(u, x + 16, y + 17, x + 21, y + 19);
    u8g2_DrawLine(u, x + 8,  y + 6,  x + 11, y + 3);
    u8g2_DrawLine(u, x + 11, y + 3,  x + 14, y + 6);
    u8g2_DrawLine(u, x + 18, y + 6,  x + 21, y + 3);
    u8g2_DrawLine(u, x + 21, y + 3,  x + 24, y + 6);
    u8g2_DrawLine(u, x + 11, y + 25, x + 8,  y + 29);
    u8g2_DrawLine(u, x + 21, y + 25, x + 24, y + 29);
}

static void DrawHourglass(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawHLine(u, x + 5, y + 3, 22);
    u8g2_DrawHLine(u, x + 5, y + 28, 22);
    u8g2_DrawLine(u, x + 7,  y + 4,  x + 7,  y + 8);
    u8g2_DrawLine(u, x + 25, y + 4,  x + 25, y + 8);
    u8g2_DrawLine(u, x + 7,  y + 8,  x + 15, y + 15);
    u8g2_DrawLine(u, x + 25, y + 8,  x + 17, y + 15);
    u8g2_DrawLine(u, x + 15, y + 17, x + 7,  y + 24);
    u8g2_DrawLine(u, x + 17, y + 17, x + 25, y + 24);
    u8g2_DrawLine(u, x + 7,  y + 24, x + 7,  y + 27);
    u8g2_DrawLine(u, x + 25, y + 24, x + 25, y + 27);
    u8g2_DrawHLine(u, x + 12, y + 21, 8);
}

static void DrawStopwatchIcon(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawCircle(u, x + 16, y + 17, 10, U8G2_DRAW_ALL);
    u8g2_DrawLine(u, x + 16, y + 17, x + 22, y + 11);
    u8g2_DrawLine(u, x + 16, y + 17, x + 16, y + 9);
    u8g2_DrawHLine(u, x + 12, y + 3, 8);
    u8g2_DrawVLine(u, x + 16, y + 3, 4);
}

static void DrawSnowflake(u8g2_t *u, int16_t x, int16_t y)
{
    int16_t cx = x + 16;
    int16_t cy = y + 16;
    uint8_t i;
    uint8_t b;

    for (i = 0U; i < 3U; i++) {
        const FlakeAxis *a = &k_flake[i];
        u8g2_DrawLine(u, cx - a->dx, cy - a->dy, cx + a->dx, cy + a->dy);
        {
            int8_t side;
            for (side = -1; side <= 1; side = (int8_t)(side + 2)) {
                int16_t ex = cx + side * a->dx;
                int16_t ey = cy + side * a->dy;
                for (b = 0U; b < 2U; b++) {
                    u8g2_DrawLine(u, ex, ey,
                                  ex + side * a->branch[b][0],
                                  ey + side * a->branch[b][1]);
                }
            }
        }
    }
}

static void DrawBatteryIcon(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawFrame(u, x + 5, y + 9, 21, 15);
    u8g2_DrawBox(u, x + 26, y + 13, 3, 7);
    u8g2_DrawLine(u, x + 15, y + 11, x + 11, y + 17);
    u8g2_DrawLine(u, x + 11, y + 17, x + 17, y + 17);
    u8g2_DrawLine(u, x + 17, y + 17, x + 14, y + 22);
}

static void DrawGear(u8g2_t *u, int16_t x, int16_t y)
{
    int16_t cx = x + 16;
    int16_t cy = y + 16;

    u8g2_DrawCircle(u, cx, cy, 8, U8G2_DRAW_ALL);
    u8g2_DrawCircle(u, cx, cy, 3, U8G2_DRAW_ALL);
    u8g2_DrawBox(u, cx - 2,  cy - 15, 5, 6);
    u8g2_DrawBox(u, cx - 2,  cy + 9,  5, 6);
    u8g2_DrawBox(u, cx - 15, cy - 2,  6, 5);
    u8g2_DrawBox(u, cx + 9,  cy - 2,  6, 5);
    u8g2_DrawBox(u, cx - 12, cy - 12, 5, 5);
    u8g2_DrawBox(u, cx + 7,  cy - 12, 5, 5);
    u8g2_DrawBox(u, cx - 12, cy + 7,  5, 5);
    u8g2_DrawBox(u, cx + 7,  cy + 7,  5, 5);
}

static void DrawPowerIcon(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawCircle(u, x + 16, y + 17, 10, U8G2_DRAW_ALL);
    u8g2_DrawVLine(u, x + 16, y + 1, 15);
}

static void DrawFlashlightIcon(u8g2_t *u, int16_t x, int16_t y)
{
    u8g2_DrawFrame(u, x + 11, y + 5, 10, 8);
    u8g2_DrawBox(u, x + 13, y + 13, 6, 12);
    u8g2_DrawHLine(u, x + 12, y + 26, 8);
}

void UI_Gfx_MenuIcon(u8g2_t *u, uint8_t index, int16_t x, int16_t y)
{
    switch (index) {
    case 0U: DrawHourglass(u, x, y);     break;
    case 1U: DrawStopwatchIcon(u, x, y); break;
    case 2U: DrawSnowflake(u, x, y);     break;
    case 3U: UI_Gfx_AlarmClock(u, x, y); break;
    case 4U: DrawBatteryIcon(u, x, y);   break;
    case 5U: DrawGear(u, x, y);          break;
    case 6U: DrawPowerIcon(u, x, y);     break;
    case 7U: DrawFlashlightIcon(u, x, y); break;
    default: break;
    }
}

void UI_Gfx_Header(u8g2_t *u, const char *title, uint8_t battery_percent, bool charging)
{
    int16_t title_width;

    u8g2_SetFont(u, u8g2_font_5x7_tf);
    title_width = UI_Gfx_GetTextWidth(u, title);
    if (title_width > 94)
    {
        title_width = 94;
    }
    u8g2_DrawRBox(u, 0, 0, (u8g2_uint_t)(title_width + 6), 11, 2);
    u8g2_SetDrawColor(u, 0);
    UI_Gfx_DrawText(u, 3, 9, title);
    u8g2_SetDrawColor(u, 1);
    UI_Gfx_Battery(u, 104, 0, battery_percent, charging);
    u8g2_DrawHLine(u, 0, HEADER_H - 1, UI_SCREEN_W);
}

void UI_Gfx_List(u8g2_t *u, const char *const *items, uint8_t count, uint8_t top, uint8_t selected)
{
    uint8_t i;

    u8g2_SetFont(u, u8g2_font_6x10_tf);
    u8g2_SetDrawColor(u, 1);
    for (i = 0U; (i < LIST_ROWS) && ((uint8_t)(top + i) < count); i++) {
        int16_t y = (int16_t)(LIST_Y0 + (int16_t)i * LIST_ROW_H);
        if ((uint8_t)(top + i) == selected) {
            u8g2_DrawRBox(u, 1, y - 10, UI_SCREEN_W - 8U, 11, 2);
            u8g2_SetDrawColor(u, 0);
        }
        UI_Gfx_DrawText(u, 5, y, items[top + i]);
        u8g2_SetDrawColor(u, 1);
    }
    if (count > LIST_ROWS) {
        u8g2_DrawFrame(u, 123, 15, 4, 47);
        u8g2_DrawBox(u, 124, 16 + (int16_t)((selected * 40U) / count), 2, 8);
    }
}

void UI_Gfx_Banner(u8g2_t *u, const char *text, bool small_font)
{
    u8g2_SetDrawColor(u, 1);
    u8g2_DrawRBox(u, 1, 52, UI_SCREEN_W - 2U, 12, 2);
    u8g2_SetDrawColor(u, 0);
    u8g2_SetFont(u, small_font ? u8g2_font_4x6_tf : u8g2_font_5x7_tf);
    UI_Gfx_DrawText(u, 4, 62, text);
    u8g2_SetDrawColor(u, 1);
}
