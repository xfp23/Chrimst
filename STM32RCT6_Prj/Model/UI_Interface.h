#ifndef UI_INTERFACE_H
#define UI_INTERFACE_H
#include <stdint.h>
#include "u8g2.h"

typedef enum
{
    UI_CHARGE_NONE,
    UI_CHARGE_CHARGING,
    UI_CHARGE_FULL
} UI_Charge;
typedef enum
{
    UI_EVENT_NONE,
    UI_EVENT_ROTATE_CW,
    UI_EVENT_ROTATE_CCW,
    UI_EVENT_PRESS_SHORT,
    UI_EVENT_PRESS_LONG,
    UI_EVENT_SHAKE,
    UI_EVENT_LAP,
    UI_EVENT_QUIT
} UI_Event;
typedef enum
{
    UI_BEEP_SILENT = 0,
    UI_BEEP_ALARM = 1,
    UI_BEEP_TIMER_DONE = 2
} UI_BuzzerMode;
typedef enum
{
    UI_POWER_COMMAND_NONE = 0,
    UI_POWER_COMMAND_SHUTDOWN = 1,
    UI_POWER_COMMAND_STANDBY = 2,
    UI_POWER_COMMAND_ON = 3
} UI_PowerCommand;
typedef enum
{
    UI_REPEAT_ONCE = 0,
    UI_REPEAT_DAILY = 1,
    UI_REPEAT_WEEKDAYS = 2
} UI_Repeat;
typedef struct
{
    uint8_t hour, minute, second, repeat, enabled;
} UI_Alarm;
typedef struct
{
    volatile uint16_t screen_off_seconds; /* 0=always on; otherwise seconds */
    volatile uint8_t key_beep_enabled; /* 0=off, 1=on */
    volatile uint8_t shake_snow_enabled; /* 0=off, 1=on */
    volatile uint8_t hour_24_mode; /* 0=12-hour, 1=24-hour */
    volatile uint8_t temperature_on_clock; /* 0=off, 1=on */
    volatile uint8_t chime_enabled; /* 0=off, 1=on */
    uint8_t xmas_month, xmas_day; /* 1-based calendar date */
    UI_Alarm alarms[3];
    uint8_t vaild;
    uint8_t life_led_enabled; /* 0=off, 1=on */
    uint8_t language; /* 0=Chinese, 1=English */
} UI_FlashParams;
typedef struct
{
    volatile uint8_t has_notification;
    unsigned char *notification_text;
    volatile uint8_t weekday; /* 1..7, Sunday=1 */
    const char *software_version;
    const char *hardware_version;
    volatile uint8_t encoder_left, encoder_right; /* one-shot events: left=down, right=up */
    volatile uint8_t middle_key;                  /* 0 none, 1 short, 2 long; one-shot event */
    volatile uint8_t vibration;
    volatile uint8_t rtc_hour, rtc_minute, rtc_second, rtc_day, rtc_month;
    volatile uint16_t rtc_year; /* full year, 2000..2099 */
    volatile uint8_t battery_charging, battery_full;
    volatile float battery_voltage; /* volts */
    volatile uint8_t battery_percent; /* 0..100 */
    volatile float ntc_temperature; /* Celsius */
    volatile uint8_t alarm_triggered, alarm_id; /* id 1..3 */
} UI_Input;
typedef struct
{
    volatile uint8_t settings_changed; /* UI_FlashParams must be persisted */
    volatile uint8_t alarms_changed;
    volatile uint8_t alarm_id; /* changed alarm id, 1..3 */
    volatile uint8_t rtc_changed;
    volatile uint8_t rtc_hour, rtc_minute, rtc_second, rtc_day, rtc_month;
    volatile uint8_t rtc_year; /* year offset from 2000, 0..99 */
    volatile uint8_t factory_reset;
    volatile UI_BuzzerMode buzzer;
    volatile UI_PowerCommand power_command; /* one-shot command; clear after handling */
    volatile uint8_t led_state; /* LIFE_LED level: 0=off, 1=on */
} UI_Output;

extern UI_Input UI_In;
extern UI_Output UI_Out;
extern UI_FlashParams UI_Flash;
extern volatile uint32_t UI_TickMs;
extern volatile uint8_t UI_App_DebugStage;
extern volatile uint8_t UI_App_DebugEvent;
extern volatile uint8_t UI_App_DebugAlarm;

void UI_App_Init(u8g2_t *display);
void UI_App_Task(void); /* call at 5–10 ms */
void UI_App_Exit(void);
void UI_Tick_1ms_ISR(void); /* only increments the tick */
#endif
