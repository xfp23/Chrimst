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
    volatile uint8_t has_notification;
    const unsigned char *notification_text;
    volatile uint8_t weekday; /* 1..7, Sunday=1 */
    const char *software_version;
    const char *hardware_version;
    volatile uint8_t encoder_left, encoder_right; /* one-shot events */
    volatile uint8_t middle_key;                  /* 0 none, 1 short, 2 long; one-shot event */
    volatile uint8_t vibration;
    volatile uint8_t rtc_hour, rtc_minute, rtc_second, rtc_day, rtc_month;
    volatile uint16_t rtc_year;
    volatile uint8_t battery_charging, battery_full;
    volatile float battery_voltage;
    volatile uint8_t battery_percent;
    volatile float ntc_temperature;
    volatile uint8_t alarm_triggered, alarm_id; /* id 1..3 */
} UI_Input;
typedef struct
{
    volatile uint8_t settings_changed;
    volatile uint8_t alarms_changed;
    volatile uint8_t alarm_id;
    UI_Alarm alarms[3];
    volatile uint8_t rtc_changed;
    volatile uint8_t rtc_hour, rtc_minute, rtc_second, rtc_day, rtc_month, rtc_year;
    volatile uint16_t screen_off_seconds;
    volatile uint8_t factory_reset;
    volatile UI_BuzzerMode buzzer;
} UI_Output;

extern UI_Input UI_In;
extern UI_Output UI_Out;
extern volatile uint32_t UI_TickMs;
extern volatile uint8_t UI_App_DebugStage;
extern volatile uint8_t UI_App_DebugEvent;
extern volatile uint8_t UI_App_DebugAlarm;
/* Settings shared with the host. Host loads these from Flash before UI_App_Init. */
extern volatile uint16_t UI_ScreenOffSeconds;
extern volatile uint8_t UI_KeyBeepEnabled, UI_ShakeSnowEnabled;
extern volatile uint8_t UI_24HourMode, UI_TempOnClock, UI_ChimeEnabled;

void UI_App_Init(u8g2_t *display);
void UI_App_Task(void); /* call at 5–10 ms */
void UI_App_Exit(void);
void UI_Tick_1ms_ISR(void); /* only increments the tick */
#endif
