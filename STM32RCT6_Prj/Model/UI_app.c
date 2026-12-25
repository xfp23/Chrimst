/**
 * @file    UI_App.c
 * @brief   Snow Globe Clock 的页面状态机与绘制。
 *
 * 设计要点：
 *  - 全部使用整数运算；不使用 sprintf/snprintf、float 打印、libm、malloc。
 *  - 每个页面一对函数（事件处理 + 绘制），由 k_screens[] 表分发。
 *  - 倒计时与秒表各有独立上下文，切换页面后在后台继续运行。
 *  - UI_In 在每次任务开头读一次快照并做范围检查，之后只使用快照。
 *  - 刷新率限制为 UI_FRAME_MS，避免 I2C/SPI 发送占满 CPU。
 */
#include "UI_Interface.h"
#include "UI_Config.h"
#include "UI_Fmt.h"
#include "UI_Gfx.h"
#include "u8g2.h"

/* ========================================================================== */
/* 类型与常量                                                                  */
/* ========================================================================== */

typedef enum
{
    SCR_CLOCK = 0,
    SCR_MENU,
    SCR_TIMER_LIST,
    SCR_TIMER_EDIT,
    SCR_TIMER_RUN,
    SCR_STOPWATCH,
    SCR_XMAS,
    SCR_XMAS_EDIT,
    SCR_ALARM_LIST,
    SCR_ALARM_EDIT,
    SCR_STATUS,
    SCR_SETTINGS,
    SCR_SET_VALUE,
    SCR_SET_TIME,
    SCR_ABOUT,
    SCR_RESET,
    SCR_RING,
    SCR_POWER,
    SCR_FLASHLIGHT,
    SCR_COUNT
} Screen;

typedef enum
{
    RUN_IDLE = 0,
    RUN_READY,
    RUN_RUNNING,
    RUN_PAUSED
} RunState;
typedef enum
{
    RING_NONE = 0,
    RING_TIMER,
    RING_ALARM
} RingKind;

typedef struct
{ /* RTC 快照（已做范围检查） */
    uint16_t year;
    uint8_t mon, day, hour, min, sec, wday;
} Rtc;

typedef struct
{ /* 电源快照 */
    uint8_t percent;
    bool charging;
    bool full;
    bool mv_valid;
    int32_t mv;
    bool temp_valid;
    int32_t temp_x10;
} Power;

typedef struct
{ /* 一帧绘制所需的全部输入 */
    u8g2_t *u;
    Power pw;
    Rtc rtc;
    uint32_t now;
} Frame;

typedef void (*EventFn)(UI_Event e, uint32_t now);
typedef void (*DrawFn)(const Frame *f);
typedef struct
{
    EventFn on_event;
    DrawFn draw;
} ScreenOps;

typedef struct
{
    RunState state;
    uint32_t total_ms;
    uint32_t remain_ms;
    uint32_t last_ms;
} TimerCtx;

#define STOPWATCH_LAP_HISTORY 64U

typedef struct
{
    RunState state;
    uint32_t elapsed_ms;
    uint32_t last_ms;
    uint32_t lap_ms[STOPWATCH_LAP_HISTORY];
    uint16_t lap_number[STOPWATCH_LAP_HISTORY];
    uint16_t lap_count;
    uint8_t lap_stored;
    uint8_t lap_view;
} StopwatchCtx;

typedef struct
{
    uint16_t year;
    uint8_t mon, day, hour, min, sec;
    uint8_t field;
} TimeEdit;

#define MENU_COUNT 8U
#define SETTINGS_COUNT 11U
#define STOPWATCH_MAX_MS 359999990UL /* 99:59:59.99 */
#define BIG_FONT u8g2_font_logisoso32_tf
#define MID_FONT u8g2_font_logisoso16_tf

enum
{
    ST_TIME = 0,
    ST_SCREEN_OFF,
    ST_KEY_BEEP,
    ST_SHAKE_SNOW,
    ST_24H,
    ST_TEMP,
    ST_CHIME,
    ST_LIFE_LED,
    ST_LANGUAGE,
    ST_RESET,
    ST_ABOUT
};

static const char *const k_menu[MENU_COUNT] = {
    "\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", "\xE7\xA7\x92\xE8\xA1\xA8", "\xE5\x9C\xA3\xE8\xAF\x9E", "\xE9\x97\xB9\xE9\x92\x9F", "\xE7\x8A\xB6\xE6\x80\x81", "\xE8\xAE\xBE\xE7\xBD\xAE", "\xE7\x94\xB5\xE6\xBA\x90", "\xE6\x89\x8B\xE7\x94\xB5\xE7\xAD\x92"};
static const char *const k_settings[SETTINGS_COUNT] = {
    "\xE6\x97\xB6\xE9\x97\xB4\xE6\x97\xA5\xE6\x9C\x9F", "\xE6\x81\xAF\xE5\xB1\x8F\xE6\x97\xB6\xE9\x97\xB4", "\xE6\x8C\x89\xE9\x94\xAE\xE9\x9F\xB3", "\xE6\x91\x87\xE5\x8A\xA8\xE9\xA3\x98\xE9\x9B\xAA", "24" "\xE5\xB0\x8F\xE6\x97\xB6\xE5\x88\xB6",
    "\xE6\x98\xBE\xE7\xA4\xBA\xE6\xB8\xA9\xE5\xBA\xA6", "\xE6\x95\xB4\xE7\x82\xB9\xE6\x8A\xA5\xE6\x97\xB6", "\xE6\x8F\x90\xE7\xA4\xBA\xE7\x81\xAF", "\xE4\xB8\xAD" "/EN", "\xE6\x81\xA2\xE5\xA4\x8D\xE9\xBB\x98\xE8\xAE\xA4", "\xE5\x85\xB3\xE4\xBA\x8E"};
static const char *const k_presets[UI_TIMER_PRESETS] = {"5" "\xE5\x88\x86\xE9\x92\x9F", "10" "\xE5\x88\x86\xE9\x92\x9F", "15" "\xE5\x88\x86\xE9\x92\x9F", "20" "\xE5\x88\x86\xE9\x92\x9F", "30" "\xE5\x88\x86\xE9\x92\x9F", "50" "\xE5\x88\x86\xE9\x92\x9F", "\xE8\x87\xAA\xE5\xAE\x9A\xE4\xB9\x89"};
static const char *const k_presets_en[UI_TIMER_PRESETS] = {"5 min", "10 min", "15 min", "20 min", "30 min", "50 min", "Custom"};
static const char *const k_settings_en[SETTINGS_COUNT] = {
    "Time & Date", "Screen off", "Key beep", "Shake snow", "24h mode",
    "Temp on clock", "Hourly chime", "Alert LED", "Language", "Factory reset", "About"};
static const char *const k_power_options[2] = {"\xE5\x85\xB3\xE6\x9C\xBA", "\xE9\x87\x8D\xE5\x90\xAF"};
static const char *const k_power_options_en[2] = {"Shutdown", "Restart"};
static const char *const k_language_options[2] = {"CN", "EN"};
static const char *const k_language_options_en[2] = {"Chinese", "English"};
static const uint8_t k_preset_min[6] = {5U, 10U, 15U, 20U, 30U, 50U};
static const char *const k_weekday[8] = {"---", "\xE5\x91\xA8\xE6\x97\xA5", "\xE5\x91\xA8\xE4\xB8\x80", "\xE5\x91\xA8\xE4\xBA\x8C", "\xE5\x91\xA8\xE4\xB8\x89", "\xE5\x91\xA8\xE5\x9B\x9B", "\xE5\x91\xA8\xE4\xBA\x94", "\xE5\x91\xA8\xE5\x85\xAD"};
static const char *const k_weekday_en[8] = {"---", "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char *const k_month[13] = {"---", "1" "\xE6\x9C\x88", "2" "\xE6\x9C\x88", "3" "\xE6\x9C\x88", "4" "\xE6\x9C\x88", "5" "\xE6\x9C\x88", "6" "\xE6\x9C\x88",
                                        "7" "\xE6\x9C\x88", "8" "\xE6\x9C\x88", "9" "\xE6\x9C\x88", "10" "\xE6\x9C\x88", "11" "\xE6\x9C\x88", "12" "\xE6\x9C\x88"};
static const char *const k_month_en[13] = {"---", "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const char *const k_on_off[2] = {"\xE5\x85\xB3\xE9\x97\xAD", "\xE5\xBC\x80\xE5\x90\xAF"};
static const char *const k_on_off_en[2] = {"Off", "On"};
static const char *const k_hour_mode[2] = {"12" "\xE5\xB0\x8F\xE6\x97\xB6\xE5\x88\xB6", "24" "\xE5\xB0\x8F\xE6\x97\xB6\xE5\x88\xB6"};
static const char *const k_hour_mode_en[2] = {"12 hour", "24 hour"};
static const char *const k_screen_off[4] = {"10" "\xE7\xA7\x92", "30" "\xE7\xA7\x92", "60" "\xE7\xA7\x92", "\xE5\xB8\xB8\xE4\xBA\xAE"};
static const char *const k_screen_off_en[4] = {"10 sec", "30 sec", "60 sec", "Always on"};
static const uint16_t k_screen_off_s[4] = {10U, 30U, 60U, 0U};
static const char *const k_repeat[3] = {"\xE5\x8D\x95\xE6\xAC\xA1", "\xE6\xAF\x8F\xE5\xA4\xA9", "\xE5\xB7\xA5\xE4\xBD\x9C\xE6\x97\xA5"};
static const char *const k_repeat_en[3] = {"Once", "Daily", "Weekdays"};
static const uint8_t k_days_in_month[13] = {0U, 31U, 29U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};

typedef struct
{
    const char *zh;
    const char *en;
} TextTranslation;

static const TextTranslation k_translations[] = {
    {"\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", "Timer"},
    {"\xE7\xA7\x92\xE8\xA1\xA8", "Stopwatch"},
    {"\xE5\x9C\xA3\xE8\xAF\x9E", "Xmas"},
    {"\xE5\x9C\xA3\xE8\xAF\x9E\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", "Xmas Timer"},
    {"\xE7\x8A\xB6\xE6\x80\x81", "Status"},
    {"\xE8\xAE\xBE\xE7\xBD\xAE", "Settings"},
    {"\xE7\x94\xB5\xE6\xBA\x90", "Power"},
    {"\xE6\x89\x8B\xE7\x94\xB5\xE7\xAD\x92", "Flashlight"},
    {"\xE8\x8F\x9C\xE5\x8D\x95", "Menu"},
    {"\xE6\x97\xB6\xE9\x97\xB4\xE6\x97\xA5\xE6\x9C\x9F", "Time & Date"},
    {"\xE6\x81\xAF\xE5\xB1\x8F\xE6\x97\xB6\xE9\x97\xB4", "Screen off"},
    {"\xE6\x8C\x89\xE9\x94\xAE\xE9\x9F\xB3", "Key beep"},
    {"\xE6\x91\x87\xE5\x8A\xA8\xE9\xA3\x98\xE9\x9B\xAA", "Shake snow"},
    {"24" "\xE5\xB0\x8F\xE6\x97\xB6\xE5\x88\xB6", "24h mode"},
    {"\xE6\x98\xBE\xE7\xA4\xBA\xE6\xB8\xA9\xE5\xBA\xA6", "Temp on clock"},
    {"\xE6\x95\xB4\xE7\x82\xB9\xE6\x8A\xA5\xE6\x97\xB6", "Hourly chime"},
    {"\xE6\x8F\x90\xE7\xA4\xBA\xE7\x81\xAF", "Alert LED"},
    {"\xE4\xB8\xAD" "/EN", "Language"},
    {"\xE6\x81\xA2\xE5\xA4\x8D\xE9\xBB\x98\xE8\xAE\xA4", "Factory reset"},
    {"\xE5\x85\xB3\xE4\xBA\x8E", "About"},
    {"\xE5\x85\xB3\xE6\x9C\xBA", "Shutdown"},
    {"\xE9\x87\x8D\xE5\x90\xAF", "Restart"},
    {"\xE5\xB0\x8F\xE6\x97\xB6\xE5\x88\xB6", "hour mode"},
    {"\xE5\x9C\xA3\xE8\xAF\x9E\xE6\x97\xA5\xE6\x9C\x9F", "Xmas Date"},
    {"\xE9\x9B\xAA\xE6\x99\xAF\xE6\x97\xB6\xE9\x92\x9F", "Snow Clock"},
    {"\xE8\xAE\xBE\xE7\xBD\xAE\xE5\x88\x86\xE9\x92\x9F", "Set minutes"},
    {"\xE8\xAE\xBE\xE7\xBD\xAE\xE7\xA7\x92\xE6\x95\xB0", "Set seconds"},
    {"\xE5\xB7\xB2\xE4\xBF\x9D\xE5\xAD\x98", "Saved"},
    {"\xE5\xB7\xB2\xE5\x8F\x96\xE6\xB6\x88", "Cancelled"},
    {"\xE9\x97\xB9\xE9\x92\x9F\xE5\xB7\xB2\xE4\xBF\x9D\xE5\xAD\x98", "Alarm saved"},
    {"\xE6\x97\xB6\xE9\x97\xB4\xE5\xB7\xB2\xE8\xAE\xBE\xE7\xBD\xAE", "Time set"},
    {"\xE6\x81\xA2\xE5\xA4\x8D\xE5\xAE\x8C\xE6\x88\x90", "Defaults restored"},
    {"\xE7\x94\xB5\xE9\x87\x8F\xE4\xBD\x8E", "LOW BATTERY"},
    {"\xE5\x9C\xA3\xE8\xAF\x9E\xE5\xBF\xAB\xE4\xB9\x90!", "Merry Christmas!"},
    {"\xE5\x9C\xA3\xE8\xAF\x9E\xE8\xBF\x98\xE6\x9C\x89", "Xmas in "},
    {"\xE7\x9B\xAE\xE6\xA0\x87", "Target "},
    {"\xE6\x97\xA5", " "},
    {"\xE6\x9C\x88\xE4\xBB\xBD" " ", "Month "},
    {"\xE6\x97\xA5\xE6\x9C\x9F" " ", "Day "},
    {"\xE9\x97\xB9\xE9\x92\x9F", "Alarm"},
    {"\xE5\xBC\x80", "On"},
    {"\xE5\x85\xB3", "Off"},
    {"\xE7\xBC\x96\xE8\xBE\x91\xE9\x97\xB9\xE9\x92\x9F", "Edit Alarm"},
    {" " "\xE7\xAC\xAC", " #"},
    {"/4" "\xE6\xAD\xA5", "/4"},
    {"\xE5\xB0\x8F\xE6\x97\xB6" " ", "Hour "},
    {"\xE5\x88\x86\xE9\x92\x9F" " ", "Min "},
    {"\xE9\x87\x8D\xE5\xA4\x8D" " ", "Repeat "},
    {"\xE5\x90\xAF\xE7\x94\xA8" " ", "Enabled "},
    {"\xE8\xAE\xBE\xE5\xA4\x87\xE7\x8A\xB6\xE6\x80\x81", "Device Status"},
    {"\xE7\x94\xB5\xE9\x87\x8F" " ", "Battery "},
    {"\xE7\x8A\xB6\xE6\x80\x81" " ", "Status "},
    {"\xE5\x85\x85\xE7\x94\xB5\xE4\xB8\xAD", "Charging"},
    {"\xE5\xB7\xB2\xE5\x85\x85\xE6\xBB\xA1", "Full"},
    {"\xE6\x9C\xAA\xE5\x85\x85\xE7\x94\xB5", "Not charging"},
    {"\xE6\xB8\xA9\xE5\xBA\xA6" " ", "Temp "},
    {"\xE8\xAE\xBE\xE7\xBD\xAE\xE6\x97\xB6\xE9\x97\xB4", "Set Time"},
    {"\xE8\xBD\xAF\xE4\xBB\xB6\xE7\x89\x88\xE6\x9C\xAC", "Software version"},
    {"\xE7\xA1\xAC\xE4\xBB\xB6\xE7\x89\x88\xE6\x9C\xAC", "Hardware version"},
    {"\xE6\x81\xA2\xE5\xA4\x8D\xE9\xBB\x98\xE8\xAE\xA4" "?", "Reset defaults?"},
    {"\xE7\x9F\xAD\xE6\x8C\x89\xE7\xA1\xAE\xE8\xAE\xA4\xE6\x81\xA2\xE5\xA4\x8D", "Short: confirm reset"},
    {"\xE9\x95\xBF\xE6\x8C\x89\xE8\xBF\x94\xE5\x9B\x9E", "Hold: go back"},
    {"\xE6\x97\xB6\xE9\x97\xB4\xE5\x88\xB0", "Time is up"},
    {"\xE9\x97\xB9\xE9\x92\x9F\xE5\x93\x8D", "Alarm ringing"},
    {"\xE6\x8C\x89\xE9\x94\xAE\xE5\x81\x9C\xE6\xAD\xA2", "Press to stop"},
    {"\xE5\xB8\xB8\xE4\xBA\xAE", "On"},
    {"\xE5\x85\xB3\xE9\x97\xAD", "Off"},
    {"\xE7\x9F\xAD\xE6\x8C\x89\xE5\x88\x87\xE6\x8D\xA2", "Click: toggle"},
    {"\xE9\x95\xBF\xE6\x8C\x89\xE8\xBF\x94\xE5\x9B\x9E", "Hold: go back"},
    {"\xE4\xBB\x8A\xE5\xA4\xA9", "Today"},
    {"\xE5\xA4\xA9", " days"},
    {"\xE5\x91\xA8\xE6\x97\xA5", "Sun"},
    {"\xE5\x91\xA8\xE4\xB8\x80", "Mon"},
    {"\xE5\x91\xA8\xE4\xBA\x8C", "Tue"},
    {"\xE5\x91\xA8\xE4\xB8\x89", "Wed"},
    {"\xE5\x91\xA8\xE5\x9B\x9B", "Thu"},
    {"\xE5\x91\xA8\xE4\xBA\x94", "Fri"},
    {"\xE5\x91\xA8\xE5\x85\xAD", "Sat"},
};

static bool IsEnglish(void) { return UI_Flash.language == 1U; }

static bool TextEquals(const char *a, const char *b)
{
    while ((*a != '\0') && (*a == *b))
    {
        a++;
        b++;
    }
    return (*a == '\0') && (*b == '\0');
}

static const char *LocalizeText(const char *text)
{
    uint8_t i;
    if (!IsEnglish())
    {
        return text;
    }
    for (i = 0U; i < (uint8_t)(sizeof(k_translations) / sizeof(k_translations[0])); i++)
    {
        if (TextEquals(text, k_translations[i].zh))
        {
            return k_translations[i].en;
        }
    }
    return text;
}

static void PutLocalized(UI_Str *s, const char *text) { UI_Str_Put(s, LocalizeText(text)); }

#define UI_Str_Put(s, text) PutLocalized((s), (text))
#define u8g2_DrawStr(u, x, y, text) UI_Gfx_DrawText((u), (int16_t)(x), (int16_t)(y), LocalizeText(text))
#define u8g2_GetStrWidth(u, text) UI_Gfx_GetTextWidth((u), LocalizeText(text))
#define UI_Gfx_Header(u, title, percent, charging) \
    UI_Gfx_Header((u), LocalizeText(title), (percent), (charging))

/* ========================================================================== */
/* 模块状态                                                                    */
/* ========================================================================== */

volatile uint32_t UI_TickMs;
volatile uint8_t UI_App_DebugStage;
volatile uint8_t UI_App_DebugEvent;
volatile uint8_t UI_App_DebugAlarm;
UI_Input UI_In;
UI_Output UI_Out;
UI_FlashParams UI_Flash = {
    .screen_off_seconds = 30U,
    .key_beep_enabled = 1U,
    .shake_snow_enabled = 1U,
    .hour_24_mode = 1U,
    .temperature_on_clock = 1U,
    .chime_enabled = 1U,
    .xmas_month = UI_XMAS_DEFAULT_MON,
    .xmas_day = UI_XMAS_DEFAULT_DAY,
    .life_led_enabled = 0U,
    .language = 0U};

static u8g2_t *s_display;
static Screen s_screen;
static bool s_awake;
static bool s_shutdown;
static bool s_dirty;
static uint32_t s_last_frame;
static uint32_t s_last_activity;
static uint32_t s_boot_start;

static uint8_t s_menu_sel, s_timer_sel, s_alarm_sel, s_settings_sel, s_value_sel;
static uint8_t s_power_sel;
static bool s_flashlight_on;
static bool s_notification_active;
static bool s_notification_flash;
static uint32_t s_notification_flash_start;
static uint8_t s_edit_field;
static uint16_t s_edit_val;

static TimerCtx s_timer;
static StopwatchCtx s_sw;
static TimeEdit s_time_edit;
static UI_Alarm s_alarm[UI_ALARM_COUNT];
static UI_Alarm s_alarm_edit;
static uint8_t s_xmas_mon = UI_XMAS_DEFAULT_MON;
static uint8_t s_xmas_day = UI_XMAS_DEFAULT_DAY;
static uint8_t s_xmas_edit_mon;
static uint8_t s_xmas_edit_day;

static RingKind s_ring;
static uint32_t s_ring_start;
static uint8_t s_ring_alarm_idx;

static uint32_t s_snow_until;
static char s_toast[24];
static uint32_t s_toast_until;

#if UI_APP_DEBUG
#define UI_DBG(x)                         \
    do                                    \
    {                                     \
        UI_App_DebugStage = (uint8_t)(x); \
    } while (0)
#else
#define UI_DBG(x) \
    do            \
    {             \
    } while (0)
#endif

/* ========================================================================== */
/* 工具函数                                                                    */
/* ========================================================================== */

static uint8_t ClampU8(uint8_t v, uint8_t lo, uint8_t hi)
{
    if (v < lo)
    {
        return lo;
    }
    return (v > hi) ? hi : v;
}

static uint8_t DaysInMonth(uint16_t year, uint8_t mon)
{
    bool leap = (((year % 4U) == 0U) && ((year % 100U) != 0U)) || ((year % 400U) == 0U);
    if ((mon < 1U) || (mon > 12U))
    {
        return 30U;
    }
    if ((mon == 2U) && (!leap))
    {
        return 28U;
    }
    return k_days_in_month[mon];
}

/** 距 1970-01-01 的天数（公历，整数算法）。 */
static int32_t DaysFromCivil(int32_t y, int32_t m, int32_t d)
{
    int32_t era, yoe, doy, doe;

    y -= (m <= 2) ? 1 : 0;
    era = ((y >= 0) ? y : (y - 399)) / 400;
    yoe = y - era * 400;
    doy = (153 * (m + ((m > 2) ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

/** 距离下一个 mon/day 还有几天；今天就是目标日返回 0。 */
static uint16_t DaysUntil(const Rtc *r, uint8_t mon, uint8_t day)
{
    int32_t today = DaysFromCivil(r->year, r->mon, r->day);
    int32_t target = DaysFromCivil(r->year, mon, day);

    if (target < today)
    {
        target = DaysFromCivil((int32_t)r->year + 1, mon, day);
    }
    return (uint16_t)(target - today);
}

static void ReadRtc(Rtc *r)
{
    uint16_t year = UI_In.rtc_year;
    uint8_t wd = UI_In.weekday;

    r->year = (year < 2000U) ? 2000U : ((year > 2099U) ? 2099U : year);
    r->mon = ClampU8(UI_In.rtc_month, 1U, 12U);
    r->day = ClampU8(UI_In.rtc_day, 1U, 31U);
    r->hour = ClampU8(UI_In.rtc_hour, 0U, 23U);
    r->min = ClampU8(UI_In.rtc_minute, 0U, 59U);
    r->sec = ClampU8(UI_In.rtc_second, 0U, 59U);
    r->wday = (wd <= 7U) ? wd : 0U;
}

static void ReadPower(Power *p)
{
    int32_t mv;
    int32_t t10;
    uint8_t pct = UI_In.battery_percent;

    p->percent = (pct > 100U) ? 100U : pct;
    p->charging = (UI_In.battery_charging != 0U);
    p->full = (UI_In.battery_full != 0U);
    p->mv_valid = UI_Fmt_FloatToFixed(UI_In.battery_voltage, 1000, 0, 6000, &mv);
    p->mv = p->mv_valid ? mv : 0;
    p->temp_valid = UI_Fmt_FloatToFixed(UI_In.ntc_temperature, 10, -400, 1250, &t10);
    p->temp_x10 = p->temp_valid ? t10 : 0;
}

static void Toast(const char *text, uint32_t now)
{
    UI_Str s;
    UI_Str_Init(&s, s_toast, (uint8_t)sizeof(s_toast));
    UI_Str_Put(&s, text);
    s_toast_until = now + UI_TOAST_MS;
    s_dirty = true;
}

static void GoTo(Screen next)
{
    s_screen = next;
    s_dirty = true;
}

static void RequestShutdown(void)
{
    UI_Out.power_command = UI_POWER_COMMAND_SHUTDOWN;
    s_flashlight_on = false;
    UI_Out.led_state = 0U;
    s_shutdown = true;
    s_awake = false;
    s_screen = SCR_CLOCK;
    s_dirty = false;
    u8g2_SetPowerSave(s_display, 1U);
}

static void ResetAppState(uint32_t now)
{
    s_screen = SCR_CLOCK;
    s_awake = true;
    s_shutdown = false;
    s_dirty = true;
    s_last_frame = 0U;
    s_last_activity = now;
    s_boot_start = now;

    s_menu_sel = 0U;
    s_timer_sel = 0U;
    s_alarm_sel = 0U;
    s_settings_sel = 0U;
    s_value_sel = 0U;
    s_power_sel = 0U;
    s_edit_field = 0U;
    s_edit_val = 0U;
    s_time_edit.year = 0U;
    s_time_edit.mon = 0U;
    s_time_edit.day = 0U;
    s_time_edit.hour = 0U;
    s_time_edit.min = 0U;
    s_time_edit.sec = 0U;
    s_time_edit.field = 0U;
    s_alarm_edit.hour = 0U;
    s_alarm_edit.minute = 0U;
    s_alarm_edit.second = 0U;
    s_alarm_edit.repeat = 0U;
    s_alarm_edit.enabled = 0U;
    s_xmas_edit_mon = s_xmas_mon;
    s_xmas_edit_day = s_xmas_day;

    s_timer.state = RUN_IDLE;
    s_timer.total_ms = 0U;
    s_timer.remain_ms = 0U;
    s_timer.last_ms = now;
    s_sw.state = RUN_IDLE;
    s_sw.elapsed_ms = 0U;
    s_sw.last_ms = now;
    s_sw.lap_count = 0U;
    s_sw.lap_stored = 0U;
    s_sw.lap_view = 0U;
    s_flashlight_on = false;

    s_ring = RING_NONE;
    s_ring_start = 0U;
    s_ring_alarm_idx = 0U;
    s_snow_until = 0U;
    s_toast[0] = '\0';
    s_toast_until = 0U;
    UI_In.encoder_left = 0U;
    UI_In.encoder_right = 0U;
    UI_In.middle_key = 0U;
    UI_In.vibration = 0U;
    UI_Out.buzzer = UI_BEEP_SILENT;
    UI_Out.led_state = 0U;
    if (s_display != 0)
    {
        u8g2_SetPowerSave(s_display, 0U);
    }
}

/** 把 "Label " + 数值 拼成一行并绘制。 */
static void DrawLabelInt(u8g2_t *u, int16_t x, int16_t y, const char *label, uint32_t value, uint8_t digits)
{
    char line[24];
    UI_Str s;
    UI_Str_Init(&s, line, (uint8_t)sizeof(line));
    UI_Str_Put(&s, label);
    UI_Str_PutUInt(&s, value, digits);
    u8g2_DrawStr(u, x, y, UI_Str_Get(&s));
}

/** 取主机通知文本：有界复制并过滤不可打印字符，避免野指针内容破坏显示。 */
static uint8_t CopyNotification(char *dst, uint8_t cap)
{
    const unsigned char *p = UI_In.notification_text;
    uint8_t n = 0U;

    if ((p == 0) || (cap == 0U))
    {
        return 0U;
    }
    while ((n < UI_NOTIFY_MAX_CHARS) && ((uint8_t)(n + 1U) < cap) && (p[n] != 0U))
    {
        if ((p[n] >= 32U) && (p[n] < 127U))
        {
            dst[n] = (char)p[n];
            n++;
        }
        else if (((p[n] & 0xF0U) == 0xE0U) && (p[n + 1U] != 0U) && (p[n + 2U] != 0U) &&
                 ((p[n + 1U] & 0xC0U) == 0x80U) && ((p[n + 2U] & 0xC0U) == 0x80U) &&
                 ((uint8_t)(n + 3U) <= UI_NOTIFY_MAX_CHARS) && ((uint8_t)(n + 3U) < cap))
        {
            dst[n] = (char)p[n];
            dst[n + 1U] = (char)p[n + 1U];
            dst[n + 2U] = (char)p[n + 2U];
            n = (uint8_t)(n + 3U);
        }
        else
        {
            dst[n] = '?';
            n++;
        }
    }
    dst[n] = '\0';
    return n;
}

/* ========================================================================== */
/* 后台任务：倒计时、秒表、响铃                                                  */
/* ========================================================================== */

static void StartRing(RingKind kind, uint32_t now)
{
    s_ring = kind;
    s_ring_start = now;
    UI_Out.buzzer = (kind == RING_TIMER) ? UI_BEEP_TIMER_DONE : UI_BEEP_ALARM;
    GoTo(SCR_RING);
}

static void StopRing(void)
{
    s_ring = RING_NONE;
    UI_Out.buzzer = UI_BEEP_SILENT;
    GoTo(SCR_CLOCK);
}

static void TimerStart(uint32_t seconds)
{
    s_timer.total_ms = seconds * 1000UL;
    s_timer.remain_ms = s_timer.total_ms;
    s_timer.state = RUN_READY;
}

static void UpdateBackground(uint32_t now)
{
    uint32_t dt;

    if (s_timer.state == RUN_RUNNING)
    {
        dt = now - s_timer.last_ms;
        s_timer.last_ms = now;
        if (dt >= s_timer.remain_ms)
        {
            s_timer.remain_ms = 0U;
            s_timer.state = RUN_IDLE;
            StartRing(RING_TIMER, now);
        }
        else
        {
            s_timer.remain_ms -= dt;
        }
    }
    if (s_sw.state == RUN_RUNNING)
    {
        dt = now - s_sw.last_ms;
        s_sw.last_ms = now;
        s_sw.elapsed_ms += dt;
        if (s_sw.elapsed_ms > STOPWATCH_MAX_MS)
        {
            s_sw.elapsed_ms = STOPWATCH_MAX_MS;
        }
    }
    if ((s_ring != RING_NONE) && ((uint32_t)(now - s_ring_start) > UI_RING_TIMEOUT_MS))
    {
        StopRing();
    }
    if (s_dirty == false)
    {
        /* 运行中的计时页每帧都要刷新，由帧率限制器节流 */
        if ((s_screen == SCR_TIMER_RUN) || (s_screen == SCR_STOPWATCH) || (s_screen == SCR_RING))
        {
            s_dirty = true;
        }
        if ((s_snow_until != 0U) && ((int32_t)(s_snow_until - now) > 0))
        {
            s_dirty = true;
        }
        if ((s_screen == SCR_CLOCK) && (s_last_frame == 0U))
        {
            s_dirty = true;
        }
    }
}

/* ========================================================================== */
/* 绘制：时钟与菜单                                                             */
/* ========================================================================== */

static void DrawClock(const Frame *f)
{
    u8g2_t *u = f->u;
    char line[32];
    UI_Str s;
    uint8_t hour = f->rtc.hour;
    int16_t wh, wc, wm, x;
    char hh[3], mm[3];
    UI_Str sh, sm;
    uint8_t n;

    /* 日期行 + 电池 + 通知铃铛 */
    u8g2_SetFont(u, u8g2_font_5x7_tf);
    UI_Str_Init(&s, line, (uint8_t)sizeof(line));
    UI_Str_PutUInt(&s, f->rtc.year, 4U);
    UI_Str_PutChar(&s, '-');
    UI_Str_PutUInt(&s, f->rtc.mon, 2U);
    UI_Str_PutChar(&s, '-');
    UI_Str_PutUInt(&s, f->rtc.day, 2U);
    UI_Str_PutChar(&s, ' ');
    UI_Str_Put(&s, k_weekday[f->rtc.wday]);
    u8g2_DrawStr(u, 2, 9, UI_Str_Get(&s));
    UI_Gfx_Battery(u, 104, 0, f->pw.percent, f->pw.charging);
    if (UI_In.has_notification != 0U)
    {
        UI_Gfx_Bell(u, 88, 0);
    }

    /* 大号时间，冒号每秒闪烁 */
    if (UI_Flash.hour_24_mode == 0U)
    {
        hour = (uint8_t)(hour % 12U);
        if (hour == 0U)
        {
            hour = 12U;
        }
    }
    UI_Str_Init(&sh, hh, (uint8_t)sizeof(hh));
    UI_Str_Init(&sm, mm, (uint8_t)sizeof(mm));
    UI_Str_PutUInt(&sh, hour, 2U);
    UI_Str_PutUInt(&sm, f->rtc.min, 2U);
    u8g2_SetFont(u, BIG_FONT);
    wh = (int16_t)u8g2_GetStrWidth(u, hh);
    wc = (int16_t)u8g2_GetStrWidth(u, ":");
    wm = (int16_t)u8g2_GetStrWidth(u, mm);
    x = (int16_t)((int16_t)UI_SCREEN_W - wh - wc - wm) / 2;
    u8g2_DrawStr(u, x, 43, hh);
    if ((f->rtc.sec & 1U) == 0U)
    {
        u8g2_DrawStr(u, x + wh, 43, ":");
    }
    u8g2_DrawStr(u, x + wh + wc, 43, mm);

    /* 底部：通知 > 低电量 > 圣诞倒计时 + 温度 */
    n = CopyNotification(line, (uint8_t)sizeof(line));
    if ((UI_In.has_notification != 0U) && (n > 0U))
    {
        UI_Gfx_Banner(u, line, true);
    }
    else if (f->pw.mv_valid && (f->pw.mv < UI_LOW_BATTERY_MV) && (!f->pw.charging))
    {
        u8g2_SetDrawColor(u, 1);
        u8g2_DrawBox(u, 0, 54, UI_SCREEN_W, 10);
        u8g2_SetDrawColor(u, 0);
        u8g2_SetFont(u, u8g2_font_4x6_tf);
        u8g2_DrawStr(u, 48, 63, "\xE7\x94\xB5\xE9\x87\x8F\xE4\xBD\x8E");
        u8g2_SetDrawColor(u, 1);
    }
    else
    {
        uint16_t days = DaysUntil(&f->rtc, s_xmas_mon, s_xmas_day);
        u8g2_DrawHLine(u, 0, 53, UI_SCREEN_W);
        u8g2_SetFont(u, u8g2_font_5x7_tf);
        UI_Str_Init(&s, line, (uint8_t)sizeof(line));
        if (days == 0U)
        {
            UI_Str_Put(&s, "\xE5\x9C\xA3\xE8\xAF\x9E\xE5\xBF\xAB\xE4\xB9\x90" "!");
        }
        else
        {
            UI_Str_Put(&s, "\xE5\x9C\xA3\xE8\xAF\x9E\xE8\xBF\x98\xE6\x9C\x89");
            UI_Str_PutUInt(&s, days, 1U);
            UI_Str_Put(&s, "\xE5\xA4\xA9");
        }
        u8g2_DrawStr(u, 0, 63, UI_Str_Get(&s));
        if (UI_Flash.temperature_on_clock != 0U)
        {
            UI_Str_Init(&s, line, (uint8_t)sizeof(line));
            if (f->pw.temp_valid)
            {
                UI_Str_PutFixed(&s, f->pw.temp_x10, 1U);
            }
            else
            {
                UI_Str_Put(&s, "--.-");
            }
            UI_Str_PutChar(&s, 'C');
            u8g2_DrawStr(u, 99, 63, UI_Str_Get(&s));
        }
    }
}

static void OnClock(UI_Event e, uint32_t now)
{
    (void)now;
    if (e == UI_EVENT_PRESS_SHORT)
    {
        s_menu_sel = 0U;
        GoTo(SCR_MENU);
    }
    else if (e == UI_EVENT_PRESS_LONG)
    {
        s_power_sel = 0U;
        GoTo(SCR_POWER);
    }
}

static void DrawMenu(const Frame *f)
{
    u8g2_t *u = f->u;
    uint8_t i;
    int16_t w;

    UI_Gfx_Header(u, "\xE8\x8F\x9C\xE5\x8D\x95", f->pw.percent, f->pw.charging);
    for (i = 0U; i < MENU_COUNT; i++)
    {
        int16_t x = (int16_t)(12U + ((UI_SCREEN_W - 24U) * i) / (MENU_COUNT - 1U));
        if (i == s_menu_sel)
        {
            u8g2_DrawDisc(u, x, 18, 3, U8G2_DRAW_ALL);
        }
        else
        {
            u8g2_DrawCircle(u, x, 18, 2, U8G2_DRAW_ALL);
        }
    }
    UI_Gfx_MenuIcon(u, s_menu_sel, 48, 24);
    u8g2_SetFont(u, u8g2_font_8x13B_tf);
    w = (int16_t)u8g2_GetStrWidth(u, k_menu[s_menu_sel]);
    u8g2_DrawStr(u, ((int16_t)UI_SCREEN_W - w) / 2, 63, k_menu[s_menu_sel]);
}

static void OnMenu(UI_Event e, uint32_t now)
{
    (void)now;
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_CLOCK);
        break;
    case UI_EVENT_ROTATE_CW:
        s_menu_sel = (uint8_t)((s_menu_sel + 1U) % MENU_COUNT);
        break;
    case UI_EVENT_ROTATE_CCW:
        s_menu_sel = (uint8_t)((s_menu_sel + MENU_COUNT - 1U) % MENU_COUNT);
        break;
    case UI_EVENT_PRESS_SHORT:
        switch (s_menu_sel)
        {
        case 0U:
            s_timer_sel = 0U;
            GoTo((s_timer.state != RUN_IDLE) ? SCR_TIMER_RUN : SCR_TIMER_LIST);
            break;
        case 1U:
            GoTo(SCR_STOPWATCH);
            break;
        case 2U:
            GoTo(SCR_XMAS);
            break;
        case 3U:
            s_alarm_sel = 0U;
            GoTo(SCR_ALARM_LIST);
            break;
        case 4U:
            GoTo(SCR_STATUS);
            break;
        case 5U:
            s_settings_sel = 0U;
            GoTo(SCR_SETTINGS);
            break;
        case 6U:
            s_power_sel = 0U;
            GoTo(SCR_POWER);
            break;
        case 7U:
            GoTo(SCR_FLASHLIGHT);
            break;
        }
        break;
    default:
        break;
    }
}

static void DrawPower(const Frame *f)
{
    UI_Gfx_Header(f->u, "\xE7\x94\xB5\xE6\xBA\x90", f->pw.percent, f->pw.charging);
    UI_Gfx_List(f->u, IsEnglish() ? k_power_options_en : k_power_options, 2U, 0U, s_power_sel);
}

static void OnPower(UI_Event e, uint32_t now)
{
    (void)now;
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_MENU);
        break;
    case UI_EVENT_ROTATE_CW:
        s_power_sel = (uint8_t)((s_power_sel + 1U) % 2U);
        break;
    case UI_EVENT_ROTATE_CCW:
        s_power_sel = (uint8_t)((s_power_sel + 1U) % 2U);
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_power_sel == 0U)
        {
            RequestShutdown();
        }
        else
        {
            ResetAppState(now);
        }
        break;
    default:
        break;
    }
}

static void DrawFlashlight(const Frame *f)
{
    const char *k_prompt = IsEnglish() ? "Click: toggle  Hold: exit"
                                        : "\xE7\x9F\xAD\xE6\x8C\x89\xE5\x88\x87\xE6\x8D\xA2" " " "\xE9\x95\xBF\xE6\x8C\x89\xE8\xBF\x94\xE5\x9B\x9E";
    int16_t prompt_width;

    UI_Gfx_Header(f->u, "\xE6\x89\x8B\xE7\x94\xB5\xE7\xAD\x92", f->pw.percent, f->pw.charging);
    u8g2_SetFont(f->u, u8g2_font_8x13B_tf);
    u8g2_DrawStr(f->u, 52, 37, s_flashlight_on ? "\xE5\xB8\xB8\xE4\xBA\xAE" : "\xE5\x85\xB3\xE9\x97\xAD");
    u8g2_SetFont(f->u, u8g2_font_5x7_tf);
    prompt_width = (int16_t)u8g2_GetStrWidth(f->u, k_prompt);
    u8g2_DrawStr(f->u, ((int16_t)UI_SCREEN_W - prompt_width) / 2, 58, k_prompt);
}

static void OnFlashlight(UI_Event e, uint32_t now)
{
    (void)now;
    if (e == UI_EVENT_PRESS_SHORT)
    {
        s_flashlight_on = !s_flashlight_on;
    }
    else if (e == UI_EVENT_PRESS_LONG)
    {
        GoTo(SCR_MENU);
    }
}

/* ========================================================================== */
/* 倒计时                                                                       */
/* ========================================================================== */

static uint8_t ListTop(uint8_t sel) { return (sel < 4U) ? 0U : (uint8_t)(sel - 3U); }

static void DrawTimerList(const Frame *f)
{
    UI_Gfx_Header(f->u, "\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", f->pw.percent, f->pw.charging);
    UI_Gfx_List(f->u, IsEnglish() ? k_presets_en : k_presets, UI_TIMER_PRESETS, ListTop(s_timer_sel), s_timer_sel);
}

static void OnTimerList(UI_Event e, uint32_t now)
{
    (void)now;
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_MENU);
        break;
    case UI_EVENT_ROTATE_CW:
        s_timer_sel = (uint8_t)((s_timer_sel + 1U) % UI_TIMER_PRESETS);
        break;
    case UI_EVENT_ROTATE_CCW:
        s_timer_sel = (uint8_t)((s_timer_sel + UI_TIMER_PRESETS - 1U) % UI_TIMER_PRESETS);
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_timer_sel < 6U)
        {
            TimerStart((uint32_t)k_preset_min[s_timer_sel] * 60UL);
            GoTo(SCR_TIMER_RUN);
        }
        else
        {
            s_edit_field = 0U;
            s_edit_val = 1U;
            s_time_edit.min = 1U;
            s_time_edit.sec = 0U;
            GoTo(SCR_TIMER_EDIT);
        }
        break;
    default:
        break;
    }
}

static void DrawTimerEdit(const Frame *f)
{
    u8g2_t *u = f->u;
    UI_Gfx_Header(u, "\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", f->pw.percent, f->pw.charging);
    u8g2_SetFont(u, u8g2_font_6x10_tf);
    u8g2_DrawStr(u, 4, 28, (s_edit_field == 0U) ? "\xE8\xAE\xBE\xE7\xBD\xAE\xE5\x88\x86\xE9\x92\x9F" : "\xE8\xAE\xBE\xE7\xBD\xAE\xE7\xA7\x92\xE6\x95\xB0");
    DrawLabelInt(u, 4, 46, "\xE5\x88\x86\xE9\x92\x9F" " ", s_time_edit.min, 2U);
    DrawLabelInt(u, 4, 58, "\xE7\xA7\x92" " ", s_time_edit.sec, 2U);
    u8g2_DrawHLine(u, 4, (s_edit_field == 0U) ? 48 : 60, 62);
}

static void OnTimerEdit(UI_Event e, uint32_t now)
{
    (void)now;
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_TIMER_LIST);
        break;
    case UI_EVENT_ROTATE_CW:
        if (s_edit_field == 0U)
        {
            if (s_time_edit.min < UI_TIMER_MAX_MIN)
            {
                s_time_edit.min++;
            }
        }
        else
        {
            s_time_edit.sec = (uint8_t)((s_time_edit.sec + 1U) % 60U);
        }
        break;
    case UI_EVENT_ROTATE_CCW:
        if (s_edit_field == 0U)
        {
            if (s_time_edit.min > 0U)
            {
                s_time_edit.min--;
            }
        }
        else
        {
            s_time_edit.sec = (uint8_t)((s_time_edit.sec + 59U) % 60U);
        }
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_edit_field == 0U)
        {
            s_edit_field = 1U;
        }
        else if ((s_time_edit.min != 0U) || (s_time_edit.sec != 0U))
        {
            TimerStart((uint32_t)s_time_edit.min * 60UL + s_time_edit.sec);
            GoTo(SCR_TIMER_RUN);
        }
        break;
    default:
        break;
    }
}

/** 绘制 mm:ss（大号）和 .cc（小号），供倒计时与秒表共用。 */
static void DrawBigTime(u8g2_t *u, uint32_t ms)
{
    char buf[8];
    UI_Str s;
    uint32_t total_s = ms / 1000UL;

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_PutUInt(&s, total_s / 60UL, 2U);
    UI_Str_PutChar(&s, ':');
    UI_Str_PutUInt(&s, total_s % 60UL, 2U);
    u8g2_SetFont(u, BIG_FONT);
    u8g2_DrawStr(u, 9, 47, UI_Str_Get(&s));

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_PutChar(&s, '.');
    UI_Str_PutUInt(&s, (ms / 10UL) % 100UL, 2U);
    u8g2_SetFont(u, u8g2_font_6x10_tf);
    u8g2_DrawStr(u, 98, 40, UI_Str_Get(&s));
}

static void DrawTimerRun(const Frame *f)
{
    u8g2_t *u = f->u;
    uint32_t fill;

    UI_Gfx_Header(u, "\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", f->pw.percent, f->pw.charging);
    if ((s_timer.state != RUN_PAUSED) || (((f->now / 500UL) & 1UL) == 0UL))
    { /* 暂停时数字闪烁 */
        DrawBigTime(u, s_timer.remain_ms);
    }
    u8g2_DrawFrame(u, 2, 52, 124, 7);
    fill = (s_timer.total_ms != 0U) ? (uint32_t)(((uint64_t)s_timer.remain_ms * 122ULL) / s_timer.total_ms) : 0U;
    if (fill > 0U)
    {
        u8g2_DrawBox(u, 3, 53, (u8g2_uint_t)fill, 5);
    }
}

static void OnTimerRun(UI_Event e, uint32_t now)
{
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        if (s_timer.state == RUN_PAUSED)
        {
            s_timer.state = RUN_READY;
            s_timer.remain_ms = s_timer.total_ms;
            s_timer.last_ms = now;
        } /* 暂停时第一次返回：恢复到设定时长，仍留在倒计时页面 */
        else
        {
            if (s_timer.state == RUN_READY)
            {
                s_timer.state = RUN_IDLE;
            }
            GoTo(SCR_TIMER_LIST);
        } /* 运行中的计时继续在后台运行 */
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_timer.state == RUN_RUNNING)
        {
            s_timer.state = RUN_PAUSED;
        }
        else
        {
            s_timer.last_ms = now;
            s_timer.state = RUN_RUNNING;
        }
        break;
    default:
        break;
    }
}

/* ========================================================================== */
/* 秒表                                                                         */
/* ========================================================================== */

static void DrawLap(u8g2_t *u, int16_t y, uint16_t number, uint32_t ms, bool selected)
{
    char buf[24];
    UI_Str s;
    uint32_t sec = ms / 1000UL;
    uint32_t hour = sec / 3600UL;

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    if (selected)
    {
        UI_Str_PutChar(&s, '>');
    }
    UI_Str_PutChar(&s, 'L');
    UI_Str_PutUInt(&s, number, 1U);
    UI_Str_Put(&s, "  ");
    UI_Str_PutUInt(&s, hour, 2U);
    UI_Str_PutChar(&s, ':');
    UI_Str_PutUInt(&s, (sec / 60UL) % 60UL, 2U);
    UI_Str_PutChar(&s, ':');
    UI_Str_PutUInt(&s, sec % 60UL, 2U);
    UI_Str_PutChar(&s, '.');
    UI_Str_PutUInt(&s, (ms / 10UL) % 100UL, 2U);
    u8g2_DrawStr(u, 4, y, UI_Str_Get(&s));
}

static void DrawStopwatchTime(u8g2_t *u, uint32_t ms)
{
    char buf[12];
    UI_Str s;
    uint32_t total_sec = ms / 1000UL;
    uint32_t hour = total_sec / 3600UL;
    int16_t width;

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_PutUInt(&s, hour, 2U);
    UI_Str_PutChar(&s, ':');
    UI_Str_PutUInt(&s, (total_sec / 60UL) % 60UL, 2U);
    UI_Str_PutChar(&s, ':');
    UI_Str_PutUInt(&s, total_sec % 60UL, 2U);
    u8g2_SetFont(u, MID_FONT);
    width = (int16_t)u8g2_GetStrWidth(u, UI_Str_Get(&s));
    u8g2_DrawStr(u, ((int16_t)UI_SCREEN_W - width) / 2, 40, UI_Str_Get(&s));

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_PutChar(&s, '.');
    UI_Str_PutUInt(&s, (ms / 10UL) % 100UL, 2U);
    u8g2_SetFont(u, u8g2_font_6x10_tf);
    u8g2_DrawStr(u, 91, 51, UI_Str_Get(&s));
}

static void DrawStopwatch(const Frame *f)
{
    u8g2_t *u = f->u;
    uint8_t first;
    uint8_t i;

    UI_Gfx_Header(u, "\xE7\xA7\x92\xE8\xA1\xA8", f->pw.percent, f->pw.charging);
    DrawStopwatchTime(u, s_sw.elapsed_ms);
    u8g2_SetFont(u, u8g2_font_5x7_tf);
    if (s_sw.state == RUN_PAUSED)
    {
        first = (s_sw.lap_view > 0U) ? (uint8_t)(s_sw.lap_view - 1U) : 0U;
    }
    else
    {
        first = (s_sw.lap_stored > 2U) ? (uint8_t)(s_sw.lap_stored - 2U) : 0U;
    }
    for (i = 0U; (i < 2U) && ((uint8_t)(first + i) < s_sw.lap_stored); i++)
    {
        uint8_t index = (uint8_t)(first + i);
        DrawLap(u, (int16_t)(55 + (int16_t)i * 8),
                s_sw.lap_number[index], s_sw.lap_ms[index],
                (s_sw.state == RUN_PAUSED) && (index == s_sw.lap_view));
    }
}

static void OnStopwatch(UI_Event e, uint32_t now)
{
    uint8_t i;

    switch (e)
    {
    case UI_EVENT_PRESS_SHORT:
        if (s_sw.state == RUN_RUNNING)
        {
            s_sw.state = RUN_PAUSED;
            if (s_sw.lap_stored > 0U)
            {
                s_sw.lap_view = (uint8_t)(s_sw.lap_stored - 1U);
            }
        }
        else
        {
            s_sw.last_ms = now;
            s_sw.state = RUN_RUNNING;
        }
        break;
    case UI_EVENT_LAP:
        if ((s_sw.state == RUN_RUNNING) && (s_sw.elapsed_ms > 0U))
        {
            if (s_sw.lap_count < 0xFFFFU)
            {
                s_sw.lap_count++;
            }
            if (s_sw.lap_stored == STOPWATCH_LAP_HISTORY)
            {
                for (i = 0U; i < (STOPWATCH_LAP_HISTORY - 1U); i++)
                {
                    s_sw.lap_ms[i] = s_sw.lap_ms[i + 1U];
                    s_sw.lap_number[i] = s_sw.lap_number[i + 1U];
                }
                s_sw.lap_stored--;
            }
            s_sw.lap_ms[s_sw.lap_stored] = s_sw.elapsed_ms;
            s_sw.lap_number[s_sw.lap_stored] = s_sw.lap_count;
            s_sw.lap_stored++;
            s_sw.lap_view = (uint8_t)(s_sw.lap_stored - 1U);
        }
        break;
    case UI_EVENT_ROTATE_CW:
        if ((s_sw.state == RUN_PAUSED) &&
            (s_sw.lap_view + 1U < s_sw.lap_stored))
        {
            s_sw.lap_view++;
        }
        break;
    case UI_EVENT_ROTATE_CCW:
        if ((s_sw.state == RUN_PAUSED) && (s_sw.lap_view > 0U))
        {
            s_sw.lap_view--;
        }
        break;
    case UI_EVENT_PRESS_LONG:
        if ((s_sw.state == RUN_RUNNING) || (s_sw.elapsed_ms > 0U) || (s_sw.lap_count > 0U))
        {
            s_sw.state = RUN_IDLE;
            s_sw.elapsed_ms = 0U;
            s_sw.last_ms = now;
            s_sw.lap_count = 0U;
            s_sw.lap_stored = 0U;
            s_sw.lap_view = 0U;
        }
        else
        {
            GoTo(SCR_MENU);
        }
        break;
    default:
        break;
    }
}

/* ========================================================================== */
/* 圣诞倒计时                                                                   */
/* ========================================================================== */

static void DrawXmas(const Frame *f)
{
    u8g2_t *u = f->u;
    uint16_t days = DaysUntil(&f->rtc, s_xmas_mon, s_xmas_day);
    char buf[24];
    UI_Str s;
    int16_t w;

    UI_Gfx_Header(u, "\xE5\x9C\xA3\xE8\xAF\x9E\xE5\x80\x92\xE8\xAE\xA1\xE6\x97\xB6", f->pw.percent, f->pw.charging);
    UI_Gfx_Tree(u, 83, 17);
    if (days == 0U)
    {
        u8g2_SetFont(u, u8g2_font_8x13B_tf);
        u8g2_DrawStr(u, 3, 36, IsEnglish() ? "Today!" : "\xE4\xBB\x8A\xE5\xA4\xA9" "!");
    }
    else
    {
        UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
        UI_Str_PutUInt(&s, days, 1U);
        u8g2_SetFont(u, MID_FONT);
        u8g2_DrawStr(u, 3, 39, UI_Str_Get(&s));
        w = (int16_t)u8g2_GetStrWidth(u, UI_Str_Get(&s));
        u8g2_SetFont(u, u8g2_font_6x10_tf);
        u8g2_DrawStr(u, 3 + w + 5, 38, IsEnglish() ? ((days == 1U) ? "day" : "days") : "\xE5\xA4\xA9");
    }
    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE7\x9B\xAE\xE6\xA0\x87");
    UI_Str_Put(&s, IsEnglish() ? k_month_en[ClampU8(s_xmas_mon, 1U, 12U)]
                               : k_month[ClampU8(s_xmas_mon, 1U, 12U)]);
    UI_Str_PutUInt(&s, s_xmas_day, 1U);
    UI_Str_Put(&s, "\xE6\x97\xA5");
    u8g2_SetFont(u, u8g2_font_5x7_tf);
    u8g2_DrawStr(u, 2, 51, UI_Str_Get(&s));
}

static void OnXmas(UI_Event e, uint32_t now)
{
    (void)now;
    if (e == UI_EVENT_PRESS_LONG)
    {
        GoTo(SCR_MENU);
    }
    else if (e == UI_EVENT_PRESS_SHORT)
    {
        s_xmas_edit_mon = s_xmas_mon;
        s_xmas_edit_day = s_xmas_day;
        s_edit_field = 0U;
        GoTo(SCR_XMAS_EDIT);
    }
}

static void DrawXmasEdit(const Frame *f)
{
    u8g2_t *u = f->u;

    UI_Gfx_Header(u, "\xE5\x9C\xA3\xE8\xAF\x9E\xE6\x97\xA5\xE6\x9C\x9F", f->pw.percent, f->pw.charging);
    u8g2_SetFont(u, u8g2_font_6x10_tf);
    DrawLabelInt(u, 8, 32, "\xE6\x9C\x88\xE4\xBB\xBD" " ", s_xmas_edit_mon, 2U);
    DrawLabelInt(u, 8, 46, "\xE6\x97\xA5\xE6\x9C\x9F" " ", s_xmas_edit_day, 2U);
    u8g2_DrawHLine(u, 8, (s_edit_field == 0U) ? 34 : 48, 48);
}

static void OnXmasEdit(UI_Event e, uint32_t now)
{
    uint8_t dim;

    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_XMAS);
        break;
    case UI_EVENT_ROTATE_CW:
    case UI_EVENT_ROTATE_CCW:
        if (s_edit_field == 0U)
        {
            s_xmas_edit_mon = (e == UI_EVENT_ROTATE_CW) ? (uint8_t)((s_xmas_edit_mon % 12U) + 1U)
                                                        : (uint8_t)((s_xmas_edit_mon + 10U) % 12U + 1U);
        }
        else
        {
            dim = DaysInMonth(2000U, s_xmas_edit_mon); /* 用闰年长度，保证 2/29 可选 */
            s_xmas_edit_day = (e == UI_EVENT_ROTATE_CW) ? (uint8_t)((s_xmas_edit_day % dim) + 1U)
                                                        : (uint8_t)((s_xmas_edit_day + dim - 2U) % dim + 1U);
        }
        dim = DaysInMonth(2000U, s_xmas_edit_mon);
        if (s_xmas_edit_day > dim)
        {
            s_xmas_edit_day = dim;
        }
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_edit_field == 0U)
        {
            s_edit_field = 1U;
        }
        else
        {
            s_xmas_mon = s_xmas_edit_mon;
            s_xmas_day = s_xmas_edit_day;
            UI_Flash.xmas_month = s_xmas_mon;
            UI_Flash.xmas_day = s_xmas_day;
            UI_Out.settings_changed = 1U;
            Toast("\xE5\xB7\xB2\xE4\xBF\x9D\xE5\xAD\x98", now);
            GoTo(SCR_XMAS);
        }
        break;
    default:
        break;
    }
}

/* ========================================================================== */
/* 闹钟                                                                         */
/* ========================================================================== */

static void DrawAlarmList(const Frame *f)
{
    u8g2_t *u = f->u;
    uint8_t i;

    UI_Gfx_Header(u, "\xE9\x97\xB9\xE9\x92\x9F", f->pw.percent, f->pw.charging);
    u8g2_SetFont(u, u8g2_font_5x7_tf);
    for (i = 0U; i < UI_ALARM_COUNT; i++)
    {
        char buf[28];
        UI_Str s;
        int16_t y = (int16_t)(24 + (int16_t)i * 12);

        UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
        UI_Str_Put(&s, "\xE9\x97\xB9\xE9\x92\x9F");
        UI_Str_PutUInt(&s, (uint32_t)i + 1U, 1U);
        UI_Str_Put(&s, "   ");
        UI_Str_PutUInt(&s, s_alarm[i].hour, 2U);
        UI_Str_PutChar(&s, ':');
        UI_Str_PutUInt(&s, s_alarm[i].minute, 2U);
        UI_Str_PutChar(&s, ' ');
        UI_Str_Put(&s, (s_alarm[i].enabled != 0U) ? "\xE5\xBC\x80" : "\xE5\x85\xB3");
        if (i == s_alarm_sel)
        {
            u8g2_DrawBox(u, 0, y - 9, UI_SCREEN_W, 10);
            u8g2_SetDrawColor(u, 0);
        }
        u8g2_DrawStr(u, 2, y, UI_Str_Get(&s));
        u8g2_SetDrawColor(u, 1);
    }
}

static void OnAlarmList(UI_Event e, uint32_t now)
{
    (void)now;
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_MENU);
        break;
    case UI_EVENT_ROTATE_CW:
        s_alarm_sel = (uint8_t)((s_alarm_sel + 1U) % UI_ALARM_COUNT);
        break;
    case UI_EVENT_ROTATE_CCW:
        s_alarm_sel = (uint8_t)((s_alarm_sel + UI_ALARM_COUNT - 1U) % UI_ALARM_COUNT);
        break;
    case UI_EVENT_PRESS_SHORT:
        s_alarm_edit = s_alarm[s_alarm_sel];
        s_edit_field = 0U;
        GoTo(SCR_ALARM_EDIT);
        break;
    default:
        break;
    }
}

static void DrawAlarmEdit(const Frame *f)
{
    u8g2_t *u = f->u;
    char buf[24];
    UI_Str s;

    UI_Gfx_Header(u, "\xE7\xBC\x96\xE8\xBE\x91\xE9\x97\xB9\xE9\x92\x9F", f->pw.percent, f->pw.charging);
    u8g2_SetFont(u, u8g2_font_6x10_tf);
    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE9\x97\xB9\xE9\x92\x9F");
    UI_Str_PutUInt(&s, (uint32_t)s_alarm_sel + 1U, 1U);
    UI_Str_Put(&s, " " "\xE7\xAC\xAC");
    UI_Str_PutUInt(&s, (uint32_t)s_edit_field + 1U, 1U);
    UI_Str_Put(&s, "/4" "\xE6\xAD\xA5");
    u8g2_DrawStr(u, 4, 25, UI_Str_Get(&s));

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    switch (s_edit_field)
    {
    case 0U:
        UI_Str_Put(&s, "\xE5\xB0\x8F\xE6\x97\xB6" " ");
        UI_Str_PutUInt(&s, s_alarm_edit.hour, 2U);
        break;
    case 1U:
        UI_Str_Put(&s, "\xE5\x88\x86\xE9\x92\x9F" " ");
        UI_Str_PutUInt(&s, s_alarm_edit.minute, 2U);
        break;
    case 2U:
        UI_Str_Put(&s, "\xE9\x87\x8D\xE5\xA4\x8D" " ");
        UI_Str_Put(&s, IsEnglish() ? k_repeat_en[s_alarm_edit.repeat % 3U]
                                   : k_repeat[s_alarm_edit.repeat % 3U]);
        break;
    default:
        UI_Str_Put(&s, "\xE5\x90\xAF\xE7\x94\xA8" " ");
        UI_Str_Put(&s, (s_alarm_edit.enabled != 0U) ? "\xE5\xBC\x80" : "\xE5\x85\xB3");
        break;
    }
    u8g2_DrawStr(u, 12, 42, UI_Str_Get(&s));
}

static void OnAlarmEdit(UI_Event e, uint32_t now)
{
    int8_t d = 0;

    if (e == UI_EVENT_ROTATE_CW)
    {
        d = 1;
    }
    if (e == UI_EVENT_ROTATE_CCW)
    {
        d = -1;
    }

    if (e == UI_EVENT_PRESS_LONG)
    {
        Toast("\xE5\xB7\xB2\xE5\x8F\x96\xE6\xB6\x88", now);
        GoTo(SCR_ALARM_LIST);
    }
    else if (d != 0)
    {
        switch (s_edit_field)
        {
        case 0U:
            s_alarm_edit.hour = (uint8_t)((s_alarm_edit.hour + 24 + d) % 24);
            break;
        case 1U:
            s_alarm_edit.minute = (uint8_t)((s_alarm_edit.minute + 60 + d) % 60);
            break;
        case 2U:
            s_alarm_edit.repeat = (uint8_t)((s_alarm_edit.repeat + 3 + d) % 3);
            break;
        default:
            s_alarm_edit.enabled = (uint8_t)(s_alarm_edit.enabled == 0U);
            break;
        }
    }
    else if (e == UI_EVENT_PRESS_SHORT)
    {
        if (s_edit_field < 3U)
        {
            s_edit_field++;
        }
        else
        { /* 最后一步：保存并通知宿主 */
            s_alarm_edit.second = 0U;
            s_alarm[s_alarm_sel] = s_alarm_edit;
            UI_Flash.alarms[s_alarm_sel] = s_alarm_edit;
            UI_Out.alarm_id = (uint8_t)(s_alarm_sel + 1U);
            UI_Out.alarms_changed = 1U;
            UI_Out.settings_changed = 1U;
            Toast("\xE9\x97\xB9\xE9\x92\x9F\xE5\xB7\xB2\xE4\xBF\x9D\xE5\xAD\x98", now);
            GoTo(SCR_ALARM_LIST);
        }
    }
    else
    {
        /* 其他事件忽略 */
    }
}

/* ========================================================================== */
/* 设备状态                                                                     */
/* ========================================================================== */

static void DrawStatus(const Frame *f)
{
    u8g2_t *u = f->u;
    char buf[28];
    UI_Str s;
    uint8_t pct = f->pw.percent;

    UI_Gfx_Header(u, "\xE8\xAE\xBE\xE5\xA4\x87\xE7\x8A\xB6\xE6\x80\x81", f->pw.percent, f->pw.charging);
    u8g2_SetFont(u, u8g2_font_5x7_tf);

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE7\x94\xB5\xE9\x87\x8F" " ");
    if (f->pw.mv_valid)
    {
        UI_Str_PutFixed(&s, f->pw.mv / 10, 2U);
    }
    else
    {
        UI_Str_Put(&s, "-.--");
    }
    UI_Str_Put(&s, "V ");
    UI_Str_PutUInt(&s, pct, 1U);
    UI_Str_PutChar(&s, '%');
    u8g2_DrawStr(u, 2, 23, UI_Str_Get(&s));

    u8g2_DrawFrame(u, 2, 29, 122, 10);
    if (pct > 0U)
    {
        u8g2_DrawBox(u, 4, 31, (u8g2_uint_t)(((uint32_t)pct * 118UL) / 100UL), 6);
    }

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE7\x8A\xB6\xE6\x80\x81" " ");
    UI_Str_Put(&s, f->pw.charging ? "\xE5\x85\x85\xE7\x94\xB5\xE4\xB8\xAD" : (f->pw.full ? "\xE5\xB7\xB2\xE5\x85\x85\xE6\xBB\xA1" : "\xE6\x9C\xAA\xE5\x85\x85\xE7\x94\xB5"));
    u8g2_DrawStr(u, 2, 47, UI_Str_Get(&s));

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE6\xB8\xA9\xE5\xBA\xA6" " ");
    if (f->pw.temp_valid)
    {
        UI_Str_PutFixed(&s, f->pw.temp_x10, 1U);
    }
    else
    {
        UI_Str_Put(&s, "--.-");
    }
    UI_Str_PutChar(&s, 'C');
    u8g2_DrawStr(u, 2, 58, UI_Str_Get(&s));
}

static void OnStatus(UI_Event e, uint32_t now)
{
    (void)now;
    if (e == UI_EVENT_PRESS_LONG)
    {
        GoTo(SCR_MENU);
    }
}

/* ========================================================================== */
/* 设置                                                                         */
/* ========================================================================== */

static uint8_t SettingValue(uint8_t item)
{
    uint8_t i;
    switch (item)
    {
    case ST_SCREEN_OFF:
        for (i = 0U; i < 4U; i++)
        {
            if (k_screen_off_s[i] == UI_Flash.screen_off_seconds)
            {
                return i;
            }
        }
        return 3U;
    case ST_KEY_BEEP:
        return (UI_Flash.key_beep_enabled != 0U);
    case ST_SHAKE_SNOW:
        return (UI_Flash.shake_snow_enabled != 0U);
    case ST_24H:
        return (UI_Flash.hour_24_mode != 0U);
    case ST_TEMP:
        return (UI_Flash.temperature_on_clock != 0U);
    case ST_CHIME:
        return (UI_Flash.chime_enabled != 0U);
    case ST_LIFE_LED:
        return (UI_Flash.life_led_enabled != 0U);
    case ST_LANGUAGE:
        return UI_Flash.language;
    default:
        return 0U;
    }
}

static uint8_t SettingChoiceCount(uint8_t item) { return (item == ST_SCREEN_OFF) ? 4U : 2U; }

static const char *SettingLabel(uint8_t item, uint8_t value)
{
    if (item == ST_SCREEN_OFF)
    {
        return IsEnglish() ? k_screen_off_en[value & 3U] : k_screen_off[value & 3U];
    }
    if (item == ST_24H)
    {
        return IsEnglish() ? k_hour_mode_en[value & 1U] : k_hour_mode[value & 1U];
    }
    if (item == ST_LANGUAGE)
    {
        return IsEnglish() ? k_language_options_en[value & 1U] : k_language_options[value & 1U];
    }
    if (IsEnglish())
    {
        return k_on_off_en[value & 1U];
    }
    return k_on_off[value & 1U];
}

static void SettingApply(uint8_t item, uint8_t v)
{
    switch (item)
    {
    case ST_SCREEN_OFF:
        UI_Flash.screen_off_seconds = k_screen_off_s[v & 3U];
        break;
    case ST_KEY_BEEP:
        UI_Flash.key_beep_enabled = v;
        break;
    case ST_SHAKE_SNOW:
        UI_Flash.shake_snow_enabled = v;
        break;
    case ST_24H:
        UI_Flash.hour_24_mode = v;
        break;
    case ST_TEMP:
        UI_Flash.temperature_on_clock = v;
        break;
    case ST_CHIME:
        UI_Flash.chime_enabled = v;
        break;
    case ST_LIFE_LED:
        UI_Flash.life_led_enabled = v;
        break;
    case ST_LANGUAGE:
        UI_Flash.language = v;
        break;
    default:
        break;
    }
    UI_Out.settings_changed = 1U;
}

static void DrawSettings(const Frame *f)
{
    UI_Gfx_Header(f->u, "\xE8\xAE\xBE\xE7\xBD\xAE", f->pw.percent, f->pw.charging);
    UI_Gfx_List(f->u, IsEnglish() ? k_settings_en : k_settings, SETTINGS_COUNT,
                ListTop(s_settings_sel), s_settings_sel);
}

static void OnSettings(UI_Event e, uint32_t now)
{
    Rtc r;
    (void)now;
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_MENU);
        break;
    case UI_EVENT_ROTATE_CW:
        s_settings_sel = (uint8_t)((s_settings_sel + 1U) % SETTINGS_COUNT);
        break;
    case UI_EVENT_ROTATE_CCW:
        s_settings_sel = (uint8_t)((s_settings_sel + SETTINGS_COUNT - 1U) % SETTINGS_COUNT);
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_settings_sel == ST_TIME)
        {
            ReadRtc(&r);
            s_time_edit.year = r.year;
            s_time_edit.mon = r.mon;
            s_time_edit.day = r.day;
            s_time_edit.hour = r.hour;
            s_time_edit.min = r.min;
            s_time_edit.sec = r.sec;
            s_time_edit.field = 0U;
            GoTo(SCR_SET_TIME);
        }
        else if (s_settings_sel == ST_RESET)
        {
            GoTo(SCR_RESET);
        }
        else if (s_settings_sel == ST_ABOUT)
        {
            GoTo(SCR_ABOUT);
        }
        else
        {
            s_value_sel = SettingValue(s_settings_sel);
            GoTo(SCR_SET_VALUE);
        }
        break;
    default:
        break;
    }
}

static void DrawSetValue(const Frame *f)
{
    UI_Gfx_Header(f->u, k_settings[s_settings_sel], f->pw.percent, f->pw.charging);
    u8g2_SetFont(f->u, u8g2_font_8x13B_tf);
    u8g2_DrawStr(f->u, 4, 38, SettingLabel(s_settings_sel, s_value_sel));
}

static void OnSetValue(UI_Event e, uint32_t now)
{
    uint8_t n = SettingChoiceCount(s_settings_sel);

    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_SETTINGS);
        break;
    case UI_EVENT_ROTATE_CW:
        s_value_sel = (uint8_t)((s_value_sel + 1U) % n);
        break;
    case UI_EVENT_ROTATE_CCW:
        s_value_sel = (uint8_t)((s_value_sel + n - 1U) % n);
        break;
    case UI_EVENT_PRESS_SHORT:
        SettingApply(s_settings_sel, s_value_sel);
        if (s_settings_sel == ST_LANGUAGE)
        {
            ResetAppState(now);
        }
        else
        {
            Toast("\xE5\xB7\xB2\xE4\xBF\x9D\xE5\xAD\x98", now);
            GoTo(SCR_SETTINGS);
        }
        break;
    default:
        break;
    }
}

static void TimeEditAdjust(int8_t d)
{
    TimeEdit *t = &s_time_edit;
    uint8_t dim;

    switch (t->field)
    {
    case 0U:
        t->year = (uint16_t)(t->year + d);
        if (t->year < 2000U)
        {
            t->year = 2099U;
        }
        if (t->year > 2099U)
        {
            t->year = 2000U;
        }
        break;
    case 1U:
        t->mon = (uint8_t)((t->mon + 11 + d) % 12 + 1);
        break;
    case 2U:
        dim = DaysInMonth(t->year, t->mon);
        t->day = (uint8_t)((t->day + dim - 1 + d) % dim + 1);
        break;
    case 3U:
        t->hour = (uint8_t)((t->hour + 24 + d) % 24);
        break;
    case 4U:
        t->min = (uint8_t)((t->min + 60 + d) % 60);
        break;
    default:
        t->sec = (uint8_t)((t->sec + 60 + d) % 60);
        break;
    }
    dim = DaysInMonth(t->year, t->mon);
    if (t->day > dim)
    {
        t->day = dim;
    }
}

static void DrawSetTime(const Frame *f)
{
    u8g2_t *u = f->u;
    char l1[12], l2[10];
    UI_Str s1, s2;
    static const uint8_t k_fx[6] = {0U, 5U, 8U, 0U, 3U, 6U}; /* 各字段在行内的起始字符位置 */
    static const uint8_t k_fl[6] = {4U, 2U, 2U, 2U, 2U, 2U};
    uint8_t fld = s_time_edit.field;
    int16_t x0 = (fld < 3U) ? 24 : 32;
    int16_t y = (fld < 3U) ? 36 : 56;

    UI_Gfx_Header(u, "\xE8\xAE\xBE\xE7\xBD\xAE\xE6\x97\xB6\xE9\x97\xB4", f->pw.percent, f->pw.charging);
    UI_Str_Init(&s1, l1, (uint8_t)sizeof(l1));
    UI_Str_PutUInt(&s1, s_time_edit.year, 4U);
    UI_Str_PutChar(&s1, '-');
    UI_Str_PutUInt(&s1, s_time_edit.mon, 2U);
    UI_Str_PutChar(&s1, '-');
    UI_Str_PutUInt(&s1, s_time_edit.day, 2U);
    UI_Str_Init(&s2, l2, (uint8_t)sizeof(l2));
    UI_Str_PutUInt(&s2, s_time_edit.hour, 2U);
    UI_Str_PutChar(&s2, ':');
    UI_Str_PutUInt(&s2, s_time_edit.min, 2U);
    UI_Str_PutChar(&s2, ':');
    UI_Str_PutUInt(&s2, s_time_edit.sec, 2U);

    u8g2_SetFont(u, u8g2_font_8x13B_tf);
    u8g2_DrawStr(u, 24, 36, UI_Str_Get(&s1));
    u8g2_DrawStr(u, 32, 56, UI_Str_Get(&s2));
    u8g2_DrawHLine(u, x0 + (int16_t)(k_fx[fld] * 8U), y + 2, (uint16_t)(k_fl[fld] * 8U)); /* 当前字段下划线 */
}

static void OnSetTime(UI_Event e, uint32_t now)
{
    switch (e)
    {
    case UI_EVENT_PRESS_LONG:
        GoTo(SCR_SETTINGS);
        break;
    case UI_EVENT_ROTATE_CW:
        TimeEditAdjust(1);
        break;
    case UI_EVENT_ROTATE_CCW:
        TimeEditAdjust(-1);
        break;
    case UI_EVENT_PRESS_SHORT:
        if (s_time_edit.field < 5U)
        {
            s_time_edit.field++;
        }
        else
        {
            UI_Out.rtc_year = (uint8_t)(s_time_edit.year - 2000U); /* 年份为 0~99（2000 年起） */
            UI_Out.rtc_month = s_time_edit.mon;
            UI_Out.rtc_day = s_time_edit.day;
            UI_Out.rtc_hour = s_time_edit.hour;
            UI_Out.rtc_minute = s_time_edit.min;
            UI_Out.rtc_second = s_time_edit.sec;
            UI_Out.rtc_changed = 1U;
            Toast("\xE6\x97\xB6\xE9\x97\xB4\xE5\xB7\xB2\xE8\xAE\xBE\xE7\xBD\xAE", now);
            GoTo(SCR_SETTINGS);
        }
        break;
    default:
        break;
    }
}

static void DrawAbout(const Frame *f)
{
    u8g2_t *u = f->u;
    char buf[28];
    UI_Str s;
    const char *v;
    uint8_t i;

    UI_Gfx_Header(u, "\xE5\x85\xB3\xE4\xBA\x8E", f->pw.percent, f->pw.charging);
    u8g2_SetFont(u, u8g2_font_5x7_tf);
    u8g2_DrawStr(u, 2, 25, "\xE9\x9B\xAA\xE6\x99\xAF\xE6\x97\xB6\xE9\x92\x9F");

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE8\xBD\xAF\xE4\xBB\xB6\xE7\x89\x88\xE6\x9C\xAC");
    UI_Str_PutChar(&s, ' ');
    v = UI_In.software_version;
    if (v != 0)
    {
        for (i = 0U; (i < 20U) && (v[i] != '\0'); i++)
        {
            UI_Str_PutChar(&s, v[i]);
        }
    }
    else
    {
        UI_Str_Put(&s, "-");
    }
    u8g2_DrawStr(u, 2, 38, UI_Str_Get(&s));

    UI_Str_Init(&s, buf, (uint8_t)sizeof(buf));
    UI_Str_Put(&s, "\xE7\xA1\xAC\xE4\xBB\xB6\xE7\x89\x88\xE6\x9C\xAC");
    UI_Str_PutChar(&s, ' ');
    v = UI_In.hardware_version;
    if (v != 0)
    {
        for (i = 0U; (i < 20U) && (v[i] != '\0'); i++)
        {
            UI_Str_PutChar(&s, v[i]);
        }
    }
    else
    {
        UI_Str_Put(&s, "-");
    }
    u8g2_DrawStr(u, 2, 51, UI_Str_Get(&s));
}

static void OnAbout(UI_Event e, uint32_t now)
{
    (void)now;
    if ((e == UI_EVENT_PRESS_LONG) || (e == UI_EVENT_PRESS_SHORT))
    {
        GoTo(SCR_SETTINGS);
    }
}

static void ResetToDefaults(void);

static void DrawReset(const Frame *f)
{
    UI_Gfx_Header(f->u, "\xE6\x81\xA2\xE5\xA4\x8D\xE9\xBB\x98\xE8\xAE\xA4" "?", f->pw.percent, f->pw.charging);
    u8g2_SetFont(f->u, u8g2_font_6x10_tf);
    u8g2_DrawStr(f->u, 6, 33, "\xE7\x9F\xAD\xE6\x8C\x89\xE7\xA1\xAE\xE8\xAE\xA4\xE6\x81\xA2\xE5\xA4\x8D");
    u8g2_DrawStr(f->u, 6, 47, "\xE9\x95\xBF\xE6\x8C\x89\xE8\xBF\x94\xE5\x9B\x9E");
}

static void OnReset(UI_Event e, uint32_t now)
{
    if (e == UI_EVENT_PRESS_LONG)
    {
        GoTo(SCR_SETTINGS);
    }
    else if (e == UI_EVENT_PRESS_SHORT)
    {
        ResetToDefaults();
        UI_Out.factory_reset = 1U;
        UI_Out.settings_changed = 1U;
        Toast("\xE6\x81\xA2\xE5\xA4\x8D\xE5\xAE\x8C\xE6\x88\x90", now);
        GoTo(SCR_SETTINGS);
    }
}

/* ========================================================================== */
/* 响铃                                                                         */
/* ========================================================================== */

static void DrawRing(const Frame *f)
{
    u8g2_t *u = f->u;
    bool timer = (s_ring == RING_TIMER);
    bool inv = (((f->now / 500UL) & 1UL) == 0UL); /* 整屏 1Hz 反白闪烁 */
    const char *message = IsEnglish() ? (timer ? "Time is up!" : "Alarm ringing!")
                                      : (timer ? "\xE6\x97\xB6\xE9\x97\xB4\xE5\x88\xB0" "!"
                                               : "\xE9\x97\xB9\xE9\x92\x9F\xE5\x93\x8D" "!");
    int16_t message_width;

    u8g2_SetDrawColor(u, inv ? 1U : 0U);
    u8g2_DrawBox(u, 0, 0, UI_SCREEN_W, UI_SCREEN_H);
    u8g2_SetDrawColor(u, inv ? 0U : 1U);
    UI_Gfx_AlarmClock(u, 48, 10);
    u8g2_SetFont(u, u8g2_font_8x13B_tf);
    message_width = u8g2_GetStrWidth(u, message);
    u8g2_DrawStr(u, ((int16_t)UI_SCREEN_W - message_width) / 2, 49, message);
    u8g2_SetFont(u, u8g2_font_5x7_tf);
    u8g2_DrawStr(u, 40, 61, "\xE6\x8C\x89\xE9\x94\xAE\xE5\x81\x9C\xE6\xAD\xA2");
    u8g2_SetDrawColor(u, 1);
}

static void OnRing(UI_Event e, uint32_t now)
{
    (void)now;
    if (e != UI_EVENT_NONE)
    {
        StopRing();
    }
}

/* ========================================================================== */
/* 页面表与初始化                                                                */
/* ========================================================================== */

static const ScreenOps k_screens[SCR_COUNT] = {
    [SCR_CLOCK] = {OnClock, DrawClock},
    [SCR_MENU] = {OnMenu, DrawMenu},
    [SCR_TIMER_LIST] = {OnTimerList, DrawTimerList},
    [SCR_TIMER_EDIT] = {OnTimerEdit, DrawTimerEdit},
    [SCR_TIMER_RUN] = {OnTimerRun, DrawTimerRun},
    [SCR_STOPWATCH] = {OnStopwatch, DrawStopwatch},
    [SCR_XMAS] = {OnXmas, DrawXmas},
    [SCR_XMAS_EDIT] = {OnXmasEdit, DrawXmasEdit},
    [SCR_ALARM_LIST] = {OnAlarmList, DrawAlarmList},
    [SCR_ALARM_EDIT] = {OnAlarmEdit, DrawAlarmEdit},
    [SCR_STATUS] = {OnStatus, DrawStatus},
    [SCR_SETTINGS] = {OnSettings, DrawSettings},
    [SCR_SET_VALUE] = {OnSetValue, DrawSetValue},
    [SCR_SET_TIME] = {OnSetTime, DrawSetTime},
    [SCR_ABOUT] = {OnAbout, DrawAbout},
    [SCR_RESET] = {OnReset, DrawReset},
    [SCR_RING] = {OnRing, DrawRing},
    [SCR_POWER] = {OnPower, DrawPower},
    [SCR_FLASHLIGHT] = {OnFlashlight, DrawFlashlight},
};

static void SetDefaultAlarms(void)
{
    static const uint8_t k_h[UI_ALARM_COUNT] = {7U, 8U, 9U};
    static const uint8_t k_m[UI_ALARM_COUNT] = {30U, 0U, 30U};
    uint8_t i;

    for (i = 0U; i < UI_ALARM_COUNT; i++)
    {
        s_alarm[i].hour = k_h[i];
        s_alarm[i].minute = k_m[i];
        s_alarm[i].second = 0U;
        s_alarm[i].repeat = (uint8_t)UI_REPEAT_DAILY;
        s_alarm[i].enabled = 0U;
    }
}

static void ResetToDefaults(void)
{
    UI_Flash.screen_off_seconds = 30U;
    UI_Flash.key_beep_enabled = 1U;
    UI_Flash.shake_snow_enabled = 1U;
    UI_Flash.hour_24_mode = 1U;
    UI_Flash.temperature_on_clock = 1U;
    UI_Flash.chime_enabled = 1U;
    UI_Flash.life_led_enabled = 0U;
    UI_Flash.language = 0U;
    UI_Flash.xmas_month = UI_XMAS_DEFAULT_MON;
    UI_Flash.xmas_day = UI_XMAS_DEFAULT_DAY;
    SetDefaultAlarms();
    {
        uint8_t i;
        for (i = 0U; i < UI_ALARM_COUNT; i++)
        {
            UI_Flash.alarms[i] = s_alarm[i];
        }
    }
    UI_Out.alarms_changed = 1U;
    UI_Out.alarm_id = 0U;
}

static bool AlarmIsBlank(const UI_Alarm *a)
{
    uint8_t i;
    for (i = 0U; i < UI_ALARM_COUNT; i++)
    {
        if ((a[i].hour != 0U) || (a[i].minute != 0U) || (a[i].enabled != 0U) || (a[i].repeat != 0U))
        {
            return false;
        }
    }
    return true;
}

static void ClearOutputs(void)
{
    UI_Out.settings_changed = 0U;
    UI_Out.alarms_changed = 0U;
    UI_Out.alarm_id = 0U;
    UI_Out.rtc_changed = 0U;
    UI_Out.factory_reset = 0U;
    UI_Out.buzzer = UI_BEEP_SILENT;
    UI_Out.power_command = UI_POWER_COMMAND_NONE;
    UI_Out.led_state = 0U;
    UI_Out.rtc_hour = 0U;
    UI_Out.rtc_minute = 0U;
    UI_Out.rtc_second = 0U;
    UI_Out.rtc_day = 0U;
    UI_Out.rtc_month = 0U;
    UI_Out.rtc_year = 0U;
}

void UI_App_Init(u8g2_t *display)
{
    uint8_t i;

    /* 底层可在 Init 前从 Flash 加载 UI_Flash；此处校验并同步闹钟配置。 */
    if (AlarmIsBlank(UI_Flash.alarms))
    {
        SetDefaultAlarms();
    }
    else
    {
        for (i = 0U; i < UI_ALARM_COUNT; i++)
        {
            s_alarm[i] = UI_Flash.alarms[i];
            s_alarm[i].hour = ClampU8(s_alarm[i].hour, 0U, 23U);
            s_alarm[i].minute = ClampU8(s_alarm[i].minute, 0U, 59U);
            s_alarm[i].repeat = (s_alarm[i].repeat < 3U) ? s_alarm[i].repeat : (uint8_t)UI_REPEAT_DAILY;
            s_alarm[i].enabled = (s_alarm[i].enabled != 0U);
        }
    }
    for (i = 0U; i < UI_ALARM_COUNT; i++)
    {
        UI_Flash.alarms[i] = s_alarm[i];
    }
    UI_Flash.screen_off_seconds = (UI_Flash.screen_off_seconds == 0U ||
                                   UI_Flash.screen_off_seconds == 10U ||
                                   UI_Flash.screen_off_seconds == 30U ||
                                   UI_Flash.screen_off_seconds == 60U)
                                      ? UI_Flash.screen_off_seconds
                                      : 30U;
    UI_Flash.key_beep_enabled = (UI_Flash.key_beep_enabled != 0U);
    UI_Flash.shake_snow_enabled = (UI_Flash.shake_snow_enabled != 0U);
    UI_Flash.hour_24_mode = (UI_Flash.hour_24_mode != 0U);
    UI_Flash.temperature_on_clock = (UI_Flash.temperature_on_clock != 0U);
    UI_Flash.chime_enabled = (UI_Flash.chime_enabled != 0U);
    UI_Flash.life_led_enabled = (UI_Flash.life_led_enabled == 1U) ? 1U : 0U;
    UI_Flash.language = (UI_Flash.language <= 1U) ? UI_Flash.language : 0U;
    if ((UI_Flash.xmas_month < 1U) || (UI_Flash.xmas_month > 12U))
    {
        UI_Flash.xmas_month = UI_XMAS_DEFAULT_MON;
    }
    if ((UI_Flash.xmas_day < 1U) || (UI_Flash.xmas_day > DaysInMonth(2000U, UI_Flash.xmas_month)))
    {
        UI_Flash.xmas_day = UI_XMAS_DEFAULT_DAY;
    }
    s_xmas_mon = UI_Flash.xmas_month;
    s_xmas_day = UI_Flash.xmas_day;
    ClearOutputs();

    s_display = display;
    s_screen = SCR_CLOCK;
    s_awake = false;
    s_shutdown = true;
    s_dirty = true;
    s_last_frame = 0U;
    s_boot_start = 0U;
    UI_TickMs = 0U;
    s_last_activity = 0U;
    s_menu_sel = s_timer_sel = s_alarm_sel = s_settings_sel = 0U;
    s_timer.state = RUN_IDLE;
    s_timer.total_ms = 0U;
    s_timer.remain_ms = 0U;
    s_timer.last_ms = 0U;
    s_sw.state = RUN_IDLE;
    s_sw.elapsed_ms = 0U;
    s_sw.last_ms = 0U;
    s_sw.lap_count = 0U;
    s_sw.lap_stored = 0U;
    s_sw.lap_view = 0U;
    s_power_sel = 0U;
    s_flashlight_on = false;
    s_notification_active = false;
    s_notification_flash = false;
    s_notification_flash_start = 0U;
    s_ring = RING_NONE;
    s_snow_until = 0U;
    s_toast[0] = '\0';
    s_toast_until = 0U;
    if (s_display != 0)
    {
        u8g2_SetPowerSave(s_display, 1U);
    }
    UI_Out.led_state = 0U;
}

void UI_App_Exit(void)
{
    s_flashlight_on = false;
    UI_Out.led_state = 0U;
    if (s_display != 0)
    {
        u8g2_SetPowerSave(s_display, 1U);
        s_display = 0;
    }
}

void UI_Tick_1ms_ISR(void)
{
    UI_TickMs++;
}

static void WakeDisplay(uint32_t now)
{
    if (s_shutdown)
    {
        ResetAppState(now);
    }
    s_awake = true;
    s_shutdown = false;
    s_screen = SCR_CLOCK;
    s_boot_start = now;
    s_last_activity = now;
    s_dirty = true;
    UI_Out.power_command = UI_POWER_COMMAND_ON;
    u8g2_SetPowerSave(s_display, 0U);
}

static void UpdateLed(uint32_t now)
{
    bool notification = (UI_In.has_notification != 0U);
    uint32_t elapsed;

    if (notification && !s_notification_active)
    {
        s_notification_flash_start = now;
        s_notification_flash = true;
    }
    s_notification_active = notification;

    if (!s_awake)
    {
        UI_Out.led_state = 0U;
    }
    else if ((UI_Flash.life_led_enabled != 0U) && (s_ring != RING_NONE))
    {
        elapsed = now - s_ring_start;
        UI_Out.led_state = (s_ring == RING_ALARM)
                               ? (((elapsed % 400UL) < 200UL) ? 1U : 0U)
                               : (((elapsed % 200UL) < 100UL) ? 1U : 0U);
    }
    else if ((UI_Flash.life_led_enabled != 0U) && s_notification_flash)
    {
        elapsed = now - s_notification_flash_start;
        if (elapsed < 400UL)
        {
            uint32_t phase = elapsed % 200UL;
            UI_Out.led_state = (phase < 100UL) ? 1U : 0U;
        }
        else
        {
            s_notification_flash = false;
            UI_Out.led_state = s_flashlight_on ? 1U : 0U;
        }
    }
    else
    {
        UI_Out.led_state = s_flashlight_on ? 1U : 0U;
    }
}

/* ========================================================================== */
/* 主任务                                                                       */
/* ========================================================================== */

/** 读取并消耗一次输入事件。秒表页只把编码器向上（右转）作为计次。 */
static UI_Event PollInput(void)
{
    UI_Event e = UI_EVENT_NONE;

    if (s_screen == SCR_STOPWATCH)
    {
        if (s_sw.state == RUN_PAUSED)
        {
            if (UI_In.encoder_right != 0U)
            {
                UI_In.encoder_right = 0U;
                return UI_EVENT_ROTATE_CW;
            }
            if (UI_In.encoder_left != 0U)
            {
                UI_In.encoder_left = 0U;
                return UI_EVENT_ROTATE_CCW;
            }
        }
        else
        {
            if (UI_In.encoder_right != 0U)
            {
                UI_In.encoder_right = 0U;
                return UI_EVENT_LAP;
            }
            if (UI_In.encoder_left != 0U)
            {
                UI_In.encoder_left = 0U;
                e = UI_EVENT_ROTATE_CCW; /* 作为操作重置超时，但秒表不计次 */
            }
        }
    }
    else if (UI_In.encoder_left != 0U)
    {
        e = UI_EVENT_ROTATE_CCW;
        UI_In.encoder_left = 0U;
    }
    else if (UI_In.encoder_right != 0U)
    {
        e = UI_EVENT_ROTATE_CW;
        UI_In.encoder_right = 0U;
    }

    if (e == UI_EVENT_NONE)
    {
        if (UI_In.middle_key == 1U)
        {
            e = UI_EVENT_PRESS_SHORT;
            UI_In.middle_key = 0U;
        }
        else if (UI_In.middle_key == 2U)
        {
            e = UI_EVENT_PRESS_LONG;
            UI_In.middle_key = 0U;
        }
        else if (UI_In.vibration != 0U)
        {
            e = UI_EVENT_SHAKE;
            UI_In.vibration = 0U;
        }
    }
    return e;
}

static void HandleEvent(UI_Event e, uint32_t now)
{
    if (e != UI_EVENT_NONE)
    {
        s_last_activity = now;
    }
    if (e == UI_EVENT_SHAKE)
    {
        if (UI_Flash.shake_snow_enabled != 0U)
        {
            s_snow_until = now + UI_SNOW_MS;
        }
        s_dirty = true;
        return;
    }
    if (s_screen >= SCR_COUNT)
    {
        s_screen = SCR_CLOCK;
    }
    k_screens[s_screen].on_event(e, now);
    s_dirty = true;
}

static void UpdateIdleTimeout(uint32_t now)
{
    uint32_t timeout_ms = (uint32_t)UI_Flash.screen_off_seconds * 1000UL;

    if (!s_awake || (s_ring != RING_NONE) || (timeout_ms == 0U) ||
        ((uint32_t)(now - s_last_activity) < timeout_ms))
    {
        return;
    }

    if (s_screen != SCR_CLOCK)
    {
        GoTo(SCR_CLOCK);
        s_last_activity = now;
        return;
    }

    RequestShutdown();
}

static void DrawSnow(u8g2_t *u, uint32_t now)
{
    uint32_t i;

    if ((s_snow_until == 0U) || ((int32_t)(s_snow_until - now) <= 0))
    {
        return;
    }
    for (i = 0U; i < UI_SNOW_FLAKES; i++)
    {
        uint32_t z = now / 60UL + i * 977UL;
        u8g2_DrawPixel(u, (u8g2_uint_t)((z * 37UL + i * 29UL) % UI_SCREEN_W),
                       (u8g2_uint_t)((z / 7UL + i * 13UL) % UI_SCREEN_H));
    }
}

static void Render(uint32_t now)
{
    Frame f;

    f.u = s_display;
    f.now = now;
    ReadRtc(&f.rtc);
    ReadPower(&f.pw);

    u8g2_ClearBuffer(s_display);
    UI_DBG(5U);
    if ((uint32_t)(now - s_boot_start) < UI_BOOT_MS)
    {
        char subtitle[32];
        UI_Str subtitle_str;
        const char *version = UI_In.software_version;
        uint8_t i;
        const char *title = IsEnglish() ? "Snow Clock" : "\xE9\x9B\xAA\xE6\x99\xAF\xE6\x97\xB6\xE9\x92\x9F";

        UI_Str_Init(&subtitle_str, subtitle, (uint8_t)sizeof(subtitle));
        if (version != 0)
        {
            for (i = 0U; (i < 8U) && (version[i] != '\0'); i++)
            {
                UI_Str_PutChar(&subtitle_str, version[i]);
            }
        }
        else
        {
            UI_Str_PutChar(&subtitle_str, '-');
        }
        UI_Str_PutChar(&subtitle_str, ' ');
        UI_Str_Put(&subtitle_str, "\xE5\x9C\xA3\xE8\xAF\x9E\xE5\xBF\xAB\xE4\xB9\x90" "!");

        u8g2_SetFont(s_display, u8g2_font_6x10_tf);
        u8g2_DrawStr(s_display, ((int16_t)UI_SCREEN_W - (int16_t)u8g2_GetStrWidth(s_display, title)) / 2, 29, title);
        u8g2_SetFont(s_display, u8g2_font_5x7_tf);
        u8g2_DrawStr(s_display, ((int16_t)UI_SCREEN_W - (int16_t)u8g2_GetStrWidth(s_display, UI_Str_Get(&subtitle_str))) / 2, 47, UI_Str_Get(&subtitle_str));
    }
    else
    {
        if (s_screen >= SCR_COUNT)
        {
            s_screen = SCR_CLOCK;
        }
        DrawSnow(s_display, now);
        k_screens[s_screen].draw(&f);
        if ((s_screen != SCR_RING) && ((int32_t)(s_toast_until - now) > 0))
        {
            UI_Gfx_Banner(s_display, s_toast, false);
        }
    }
    UI_DBG(6U);
    u8g2_SendBuffer(s_display);
}

void UI_App_Task(void)
{
    uint32_t now;
    UI_Event e;

    UI_DBG(1U);
    UI_Out.power_command = UI_POWER_COMMAND_NONE;
    if (s_display == 0)
    {
        return;
    }
    now = UI_TickMs;

    e = PollInput();
    UI_App_DebugEvent = (uint8_t)e;
    UI_App_DebugAlarm = UI_In.alarm_triggered;
    UI_DBG(2U);

    if (!s_awake)
    {
        if (UI_In.alarm_triggered != 0U)
        {
            WakeDisplay(now);
            e = UI_EVENT_NONE;
        }
        else if (e != UI_EVENT_PRESS_LONG)
        {
            return;
        }
        else
        {
            WakeDisplay(now);
            e = UI_EVENT_NONE;
        }
    }

    if (UI_In.alarm_triggered != 0U)
    { /* 闹钟触发：优先级最高 */
        uint8_t id = UI_In.alarm_id;
        s_ring_alarm_idx = (id >= 1U) ? (uint8_t)(id - 1U) : 0U;
        UI_In.alarm_triggered = 0U;
        UI_Out.alarm_id = id;
        if ((id >= 1U) && (id <= UI_ALARM_COUNT) &&
            (s_alarm[id - 1U].repeat == UI_REPEAT_ONCE))
        {
            s_alarm[id - 1U].enabled = 0U;
            UI_Flash.alarms[id - 1U].enabled = 0U;
            UI_Out.alarms_changed = 1U;
            UI_Out.settings_changed = 1U;
        }
        StartRing(RING_ALARM, now);
    }
    else if ((e != UI_EVENT_NONE) && ((uint32_t)(now - s_boot_start) >= UI_BOOT_MS))
    {
        HandleEvent(e, now);
    }
    else
    {
        /* 无事件 */
    }
    UI_DBG(3U);

    UpdateBackground(now);
    if ((uint32_t)(now - s_boot_start) >= UI_BOOT_MS)
    {
        UpdateIdleTimeout(now);
    }
    UpdateLed(now);
    UI_DBG(4U);

    if (!s_awake)
    {
        return;
    }

    if ((!s_dirty) && ((uint32_t)(now - s_last_frame) < UI_FRAME_MS))
    {
        return;
    }
    s_last_frame = now;
    s_dirty = false;
    Render(now);
    UI_DBG(7U);
}
