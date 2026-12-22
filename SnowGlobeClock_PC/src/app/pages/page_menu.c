#include "app/pages/page_menu.h"

static const char *const s_items[] =
{
    "Timer", "Stopwatch", "Pomodoro", "Xmas",
    "Alarm", "Status", "Settings"
};

#define MENU_ITEM_COUNT ((int)(sizeof(s_items) / sizeof(s_items[0])))

static int s_selected;

void Page_Menu_Init(void)
{
    s_selected = 0;
}

void Page_Menu_Event(InputEvent_t event)
{
    if (event == INPUT_ROTATE_CW)
        s_selected = (s_selected + 1) % MENU_ITEM_COUNT;
    else if (event == INPUT_ROTATE_CCW)
        s_selected = (s_selected + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT;
}

void Page_Menu_Draw(u8g2_t *u8g2)
{
    int i;
    int x;

    u8g2_SetFont(u8g2, u8g2_font_6x10_tf);
    u8g2_DrawStr(u8g2, 0, 9, "MENU");

    /* Seven position markers, selected item is a filled square. */
    for (i = 0; i < MENU_ITEM_COUNT; ++i)
    {
        x = 38 + i * 12;
        if (i == s_selected)
            u8g2_DrawBox(u8g2, x, 15, 5, 5);
        else
            u8g2_DrawFrame(u8g2, x, 15, 5, 5);
    }

    /* Placeholder 32x32 icon area. */
    u8g2_DrawFrame(u8g2, 48, 25, 32, 27);
    u8g2_DrawLine(u8g2, 52, 29, 75, 48);
    u8g2_DrawLine(u8g2, 75, 29, 52, 48);

    u8g2_SetFont(u8g2, u8g2_font_8x13B_tf);
    {
        const char *name = s_items[s_selected];
        int width = u8g2_GetStrWidth(u8g2, name);
        int text_x = (128 - width) / 2;
        u8g2_DrawStr(u8g2, (u8g2_uint_t)text_x, 63, name);
    }
}
