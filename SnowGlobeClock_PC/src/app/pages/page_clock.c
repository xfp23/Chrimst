#include <stdio.h>
#include <time.h>

#include "app/pages/page_clock.h"

void Page_Clock_Draw(u8g2_t *u8g2)
{
    time_t now = time(NULL);
    struct tm *tm_now = localtime(&now);
    char date_text[24];
    char time_text[8];
    char seconds_text[4];

    if (tm_now != NULL)
    {
        (void)strftime(date_text, sizeof(date_text), "%a %Y-%m-%d", tm_now);
        (void)strftime(time_text, sizeof(time_text), "%H:%M", tm_now);
        (void)strftime(seconds_text, sizeof(seconds_text), "%S", tm_now);
    }
    else
    {
        (void)snprintf(date_text, sizeof(date_text), "Sun 2026-12-20");
        (void)snprintf(time_text, sizeof(time_text), "18:30");
        (void)snprintf(seconds_text, sizeof(seconds_text), "00");
    }

    /* Status bar: y=0..7, matching the UI specification's zone concept. */
    u8g2_SetFont(u8g2, u8g2_font_5x7_tf);
    u8g2_DrawStr(u8g2, 0, 7, date_text);
    u8g2_DrawFrame(u8g2, 108, 0, 20, 8);
    u8g2_DrawBox(u8g2, 110, 2, 3, 4);
    u8g2_DrawBox(u8g2, 115, 2, 3, 4);
    u8g2_DrawBox(u8g2, 120, 2, 3, 4);

    /* Main time. Font is provisional; final digits can use custom 16x32 glyphs. */
    u8g2_SetFont(u8g2, u8g2_font_logisoso16_tf);
    u8g2_DrawStr(u8g2, 16, 39, time_text);

    u8g2_SetFont(u8g2, u8g2_font_6x10_tf);
    u8g2_DrawStr(u8g2, 100, 38, seconds_text);

    u8g2_DrawHLine(u8g2, 0, 53, 128);
    u8g2_DrawStr(u8g2, 1, 63, "Xmas in 5 days");
    u8g2_DrawStr(u8g2, 94, 63, "23.5C");
}
