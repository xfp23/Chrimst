/**
 * @file    UI_Gfx.h
 * @brief   通用绘制元素：电池、铃铛、圣诞树、菜单图标、标题栏、列表。
 * @note    全部只使用整数运算，不依赖 libm。
 */
#ifndef UI_GFX_H
#define UI_GFX_H

#include <stdint.h>
#include <stdbool.h>
#include "u8g2.h"

#define UI_MENU_ICON_COUNT 6U

/** 电池电量 -> 格数（0~4）。 */
uint8_t UI_Gfx_BatteryBars(uint8_t percent);
void UI_Gfx_Battery(u8g2_t *u, int16_t x, int16_t y, uint8_t percent, bool charging);
void UI_Gfx_Bell(u8g2_t *u, int16_t x, int16_t y);
void UI_Gfx_Tree(u8g2_t *u, int16_t x, int16_t y);
void UI_Gfx_AlarmClock(u8g2_t *u, int16_t x, int16_t y);
void UI_Gfx_MenuIcon(u8g2_t *u, uint8_t index, int16_t x, int16_t y);
u8g2_uint_t UI_Gfx_DrawText(u8g2_t *u, int16_t x, int16_t baseline, const char *text);
int16_t UI_Gfx_GetTextWidth(u8g2_t *u, const char *text);

/** 标题栏：左侧标题、右侧电池、下方分隔线。 */
void UI_Gfx_Header(u8g2_t *u, const char *title, uint8_t battery_percent, bool charging);
/** 4 行可滚动列表，选中行反白，右侧滚动条。 */
void UI_Gfx_List(u8g2_t *u, const char *const *items, uint8_t count, uint8_t top, uint8_t selected);
/** 底部反白提示条。 */
void UI_Gfx_Banner(u8g2_t *u, const char *text, bool small_font);

#endif /* UI_GFX_H */
