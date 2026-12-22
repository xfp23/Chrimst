#include "MgrGui.h"
#include "UI_Interface.h"
#include "oled.h"
#include "u8x8.h"
#include "stm32f1xx_hal.h"

#ifndef U8X8_MSG_GPIO_RESET
#define U8X8_MSG_GPIO_RESET U8X8_MSG_GPIO(U8X8_PIN_RESET)
#endif

static u8g2_t gui_display;
static uint8_t gui_initialized;
static uint32_t rtc_start_tick;
static volatile uint8_t encoder_left_event, encoder_right_event, encoder_press_event;

static uint8_t gui_display_cb(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
    (void)u8x8;
    (void)arg_int;
    if (msg == U8X8_MSG_DISPLAY_INIT)
    {
        //        OLED_Init();
        return 1;
    }
    if (msg == U8X8_MSG_DISPLAY_DRAW_TILE)
    {
        const u8x8_tile_t *tile = (const u8x8_tile_t *)arg_ptr;
        uint8_t tile_index;
        uint8_t x;
        uint8_t y;

        if (tile->x_pos == 0 && tile->y_pos == 0)
            OLED_ClearBuffer();
        for (tile_index = 0; tile_index < tile->cnt; ++tile_index)
        {
            for (x = 0; x < 8; ++x)
            {
                uint8_t bits = tile->tile_ptr[tile_index * 8u + x];
                for (y = 0; y < 8; ++y)
                {
                    if ((bits & (uint8_t)(1u << y)) != 0u)
                    {
                        OLED_DrawPoint((uint8_t)((tile->x_pos + tile_index) * 8u + x),
                                       (uint8_t)(tile->y_pos * 8u + y));
                    }
                }
            }
        }
        if (tile->y_pos == 7u)
            OLED_Refresh();
        return 1;
    }
    return 1;
}

static uint8_t gui_noop_cb(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr)
{
    (void)u8x8;
    (void)msg;
    (void)arg_int;
    (void)arg_ptr;
    return 1;
}

void MgrGui_SetEncoderEvents(uint8_t left, uint8_t right, uint8_t short_press)
{
    if (left)
        encoder_left_event = 1;
    if (right)
        encoder_right_event = 1;
    if (short_press)
        encoder_press_event = 1;
}

void MgrGui_Init(void)
{
    OLED_Init();
    OLED_ColorTurn(0);   // 0正常显示，1 反色显示
    OLED_DisplayTurn(0); // 0正常显示 1 屏幕翻转显示
    u8g2_Setup_ssd1306_128x64_noname_f(&gui_display, U8G2_R0, gui_noop_cb, gui_noop_cb);
    u8g2_GetU8x8(&gui_display)->display_cb = gui_display_cb;
    u8g2_InitDisplay(&gui_display);
    u8g2_SetPowerSave(&gui_display, 0);
    UI_In.weekday = 1;
    UI_In.rtc_year = 2026;
    UI_In.rtc_month = 12;
    UI_In.rtc_day = 25;
    UI_In.battery_voltage = 3.8f;
    UI_In.battery_percent = 75;
    UI_In.ntc_temperature = 20.0f;
    UI_In.software_version = "v0.1";
    UI_In.hardware_version = "v0.3";
    UI_ScreenOffSeconds = 0;
    UI_KeyBeepEnabled = 1;
    UI_ShakeSnowEnabled = 1;
    UI_24HourMode = 1;
    UI_TempOnClock = 1;
    UI_ChimeEnabled = 1;
    UI_App_Init(&gui_display);
    rtc_start_tick = UI_TickMs;
    gui_initialized = 1;
}

void MgrGui_Task(void)
{
    uint8_t left;
    uint8_t right;
    uint8_t short_press;
    uint32_t primask;
    uint32_t elapsed_seconds;

    // if (!gui_initialized)
    //     MgrGui_Init();

    /* Snapshot ISR events and clear them before rendering. New edges stay queued. */
    primask = __get_PRIMASK();
    __disable_irq();
    left = encoder_left_event;
    right = encoder_right_event;
    short_press = encoder_press_event;
    encoder_left_event = 0;
    encoder_right_event = 0;
    encoder_press_event = 0;
    if (primask == 0u)
        __enable_irq();

    elapsed_seconds = (UI_TickMs - rtc_start_tick) / 1000u;
    UI_In.rtc_second = (uint8_t)(elapsed_seconds % 60u);
    UI_In.rtc_minute = (uint8_t)((30u + elapsed_seconds / 60u) % 60u);
    UI_In.rtc_hour = (uint8_t)((5u + (30u + elapsed_seconds / 60u) / 60u) % 24u);
    if (left)
        UI_In.encoder_left = 1u;
    if (right)
        UI_In.encoder_right = 1u;
    if (short_press)
        UI_In.middle_key = 1u;

    UI_App_Task();
}

void MgrGui_Termination(void)
{
    UI_App_Exit();
}