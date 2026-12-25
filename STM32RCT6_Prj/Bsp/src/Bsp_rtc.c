#include "Bsp_rtc.h"

#if BSP_RTC_ENABLE

/* ============================================================================
 *  数据
 * ==========================================================================*/
typedef struct
{
    uint8_t  enable;
    uint32_t sec;                       /* 当天第几秒 0~86399 */
    uint8_t repeat;
} Alarm_t;

typedef struct
{
    uint8_t  valid;                     /* 该硬件闹钟当前是否已装载 */
    uint32_t sec;                       /* 装载的秒值 */
} HwSlot_t;

static Alarm_t  s_alarm[BSP_RTC_ALARM_NUM];
static HwSlot_t s_hw[BSP_RTC_HW_ALARM_NUM];
static Bsp_Rtc_AlarmCb_t s_cb;

/* ============================================================================
 *  端口层 (换芯片只改这一段)
 * ==========================================================================*/
static uint32_t port_AlarmId(uint8_t k)
{
#if BSP_RTC_CALENDAR
    return (k == 0u) ? RTC_ALARM_A : RTC_ALARM_B;
#else
    (void)k;
    return 0u;                          /* F1 只有一个, 无 ID */
#endif
}

static int port_SetHwAlarm(uint8_t k, uint32_t sec)
{
    RTC_AlarmTypeDef a = {0};

    a.AlarmTime.Hours   = (uint8_t)(sec / 3600u);
    a.AlarmTime.Minutes = (uint8_t)((sec % 3600u) / 60u);
    a.AlarmTime.Seconds = (uint8_t)(sec % 60u);

#if BSP_RTC_CALENDAR
    a.AlarmTime.TimeFormat    = RTC_HOURFORMAT12_AM;       /* 24h 模式下无意义 */
    a.AlarmTime.SubSeconds    = 0u;
    a.AlarmMask               = RTC_ALARMMASK_DATEWEEKDAY; /* 忽略日期, 每天触发 */
    a.AlarmSubSecondMask      = RTC_ALARMSUBSECONDMASK_ALL;
    a.AlarmDateWeekDaySel     = RTC_ALARMDATEWEEKDAYSEL_DATE;
    a.AlarmDateWeekDay        = 1u;
    a.Alarm                   = port_AlarmId(k);
#else
    (void)k;
    a.Alarm = RTC_ALARM_A;
#endif

    return (HAL_RTC_SetAlarm_IT(&hrtc, &a, RTC_FORMAT_BIN) == HAL_OK) ? 0 : -1;
}

static void port_ClearHwAlarm(uint8_t k)
{
#if BSP_RTC_CALENDAR
    HAL_RTC_DeactivateAlarm(&hrtc, port_AlarmId(k));
#else
    (void)k;
    HAL_RTC_DeactivateAlarm(&hrtc, RTC_ALARM_A);
#endif
}

static int port_SetDate(uint8_t y, uint8_t m, uint8_t d, uint8_t week)
{
    RTC_DateTypeDef dt = {0};
    dt.Year  = y;
    dt.Month = m;
    dt.Date  = d;
#if BSP_RTC_CALENDAR
    dt.WeekDay = (week == 0u) ? 7u : week;     /* 硬件: 周一=1 ... 周日=7 */
#else
    dt.WeekDay = week;
#endif
    return (HAL_RTC_SetDate(&hrtc, &dt, RTC_FORMAT_BIN) == HAL_OK) ? 0 : -1;
}

static int port_SetTime(uint8_t h, uint8_t m, uint8_t s)
{
    RTC_TimeTypeDef t = {0};
    t.Hours = h; t.Minutes = m; t.Seconds = s;
#if BSP_RTC_CALENDAR
    t.TimeFormat     = RTC_HOURFORMAT12_AM;
    t.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    t.StoreOperation = RTC_STOREOPERATION_RESET;
#endif
    return (HAL_RTC_SetTime(&hrtc, &t, RTC_FORMAT_BIN) == HAL_OK) ? 0 : -1;
}

/* 读时间+日期. 两种芯片都要先 GetTime 再 GetDate (F1 更新日期, 日历型解锁影子寄存器) */
static int port_GetDateTime(RTC_TimeTypeDef *t, RTC_DateTypeDef *d)
{
    if (HAL_RTC_GetTime(&hrtc, t, RTC_FORMAT_BIN) != HAL_OK) return -1;
    if (HAL_RTC_GetDate(&hrtc, d, RTC_FORMAT_BIN) != HAL_OK) return -1;
    return 0;
}

/* ============================================================================
 *  工具
 * ==========================================================================*/
static uint8_t prv_Week(uint16_t y, uint8_t m, uint8_t d)   /* 0=周日 */
{
    static const uint8_t t[12] = {0,3,2,5,0,3,5,1,4,6,2,4};
    if (m < 3u) y--;
    return (uint8_t)((y + y/4u - y/100u + y/400u + t[m-1u] + d) % 7u);
}

static uint32_t prv_NowSec(void)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    (void)port_GetDateTime(&t, &d);
    return (uint32_t)t.Hours * 3600u + (uint32_t)t.Minutes * 60u + t.Seconds;
}

/* 把离现在最近的 M 个 (去重后) 软件闹钟装入硬件闹钟 */
static int prv_Reschedule(void)
{
    uint32_t now = prv_NowSec();
    uint32_t pickSec[BSP_RTC_HW_ALARM_NUM];
    uint32_t pickDelta[BSP_RTC_HW_ALARM_NUM];
    uint8_t  cnt = 0u;
    uint8_t  i, j, k;
    int      status = 0;

    for (i = 0u; i < BSP_RTC_ALARM_NUM; i++)
    {
        uint32_t sec, delta;
        uint8_t  dup = 0u, pos, last;

        if (!s_alarm[i].enable) continue;

        sec   = s_alarm[i].sec;
        delta = (sec + 86400u - now) % 86400u;
        if (delta == 0u) delta = 86400u;            /* 当前这一秒已过, 排到明天 */

        for (j = 0u; j < cnt; j++)                  /* 同一秒只占一个硬件闹钟 */
        {
            if (pickSec[j] == sec) { dup = 1u; break; }
        }
        if (dup) continue;

        pos = cnt;                                  /* 按 delta 升序插入 */
        while (pos > 0u && pickDelta[pos - 1u] > delta) pos--;
        if (pos >= BSP_RTC_HW_ALARM_NUM) continue;  /* 比已选的 M 个都远 */

        last = (cnt < BSP_RTC_HW_ALARM_NUM) ? cnt : (uint8_t)(BSP_RTC_HW_ALARM_NUM - 1u);
        for (j = last; j > pos; j--)
        {
            pickSec[j]   = pickSec[j - 1u];
            pickDelta[j] = pickDelta[j - 1u];
        }
        pickSec[pos]   = sec;
        pickDelta[pos] = delta;
        if (cnt < BSP_RTC_HW_ALARM_NUM) cnt++;
    }

    for (k = 0u; k < BSP_RTC_HW_ALARM_NUM; k++)
    {
        if (k < cnt)
        {
            /* 值没变就不动硬件, 避免打断另一个即将触发的闹钟 */
            if (!s_hw[k].valid || s_hw[k].sec != pickSec[k])
            {
                if (port_SetHwAlarm(k, pickSec[k]) == 0)
                {
                    s_hw[k].valid = 1u;
                    s_hw[k].sec   = pickSec[k];
                }
                else
                {
                    port_ClearHwAlarm(k);
                    s_hw[k].valid = 0u;
                    status = -1;
                }
            }
        }
        else if (s_hw[k].valid)
        {
            port_ClearHwAlarm(k);
            s_hw[k].valid = 0u;
        }
    }
    return status;
}

/* 某个硬件闹钟触发 (中断上下文) */
static void prv_OnHwAlarm(uint8_t k)
{
    uint32_t sec = s_hw[k].sec;
    uint8_t  fire[BSP_RTC_ALARM_NUM];
    uint8_t  i;

    /* 必须关掉硬件闹钟, 否则单次闹钟之后硬件可能仍在每天触发 */
    port_ClearHwAlarm(k);
    s_hw[k].valid = 0u;

    /* 先记录本次要触发的闹钟, 并关闭单次闹钟 */
    for (i = 0u; i < BSP_RTC_ALARM_NUM; i++)
    {
        fire[i] = (uint8_t)(s_alarm[i].enable && s_alarm[i].sec == sec);
        if (fire[i] && !s_alarm[i].repeat) s_alarm[i].enable = 0u;
    }

    /* 再执行回调, 回调里可以安全地重新设置闹钟 */
    for (i = 0u; i < BSP_RTC_ALARM_NUM; i++)
    {
        if (fire[i] && s_cb) s_cb(i);
    }

    (void)prv_Reschedule();
}

/* ============================================================================
 *  API
 * ==========================================================================*/
void Bsp_Rtc_Init(void)
{
    uint8_t i;

    for (i = 0u; i < BSP_RTC_ALARM_NUM; i++)    s_alarm[i].enable = 0u;
    for (i = 0u; i < BSP_RTC_HW_ALARM_NUM; i++)
    {
        s_hw[i].valid = 0u;
        port_ClearHwAlarm(i);
    }
}

int Bsp_Rtc_SetDate(uint8_t year, uint8_t month, uint8_t day)
{
    if (year > 99u || month < 1u || month > 12u || day < 1u || day > 31u) return -1;
    if (port_SetDate(year, month, day, prv_Week(2000u + year, month, day)) != 0) return -2;
    return (prv_Reschedule() == 0) ? 0 : -3;
}

int Bsp_Rtc_SetTime(uint8_t hour, uint8_t minute, uint8_t second)
{
    if (hour > 23u || minute > 59u || second > 59u) return -1;
    if (port_SetTime(hour, minute, second) != 0) return -2;

    return (prv_Reschedule() == 0) ? 0 : -3; /* 时间变了, 闹钟要重排 */
}

int Bsp_Rtc_GetTime(uint8_t *hour, uint8_t *minute, uint8_t *second)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    if (!hour || !minute || !second) return -1;
    if (port_GetDateTime(&t, &d) != 0) return -2;

    *hour = t.Hours; *minute = t.Minutes; *second = t.Seconds;
    return 0;
}

int Bsp_Rtc_GetDate(uint8_t *year, uint8_t *month, uint8_t *day, uint8_t *week)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    if (!year || !month || !day || !week) return -1;
    if (port_GetDateTime(&t, &d) != 0) return -2;

    *year = d.Year; *month = d.Month; *day = d.Date;
    *week = prv_Week(2000u + d.Year, d.Month, d.Date);   /* 统一用公式, 两种芯片一致 */
    return 0;
}

int Bsp_Rtc_SetAlarm(uint8_t index, uint8_t hour, uint8_t minute, uint8_t second, uint8_t repeat)
{
    if (index >= BSP_RTC_ALARM_NUM) return -1;
    if (hour > 23u || minute > 59u || second > 59u) return -2;

    s_alarm[index].sec    = (uint32_t)hour * 3600u + (uint32_t)minute * 60u + second;
    s_alarm[index].repeat = (repeat != 0u) ? 1u : 0u;
    s_alarm[index].enable = 1u;
    return (prv_Reschedule() == 0) ? 0 : -3;
}

int Bsp_Rtc_ClearAlarm(uint8_t index)
{
    if (index >= BSP_RTC_ALARM_NUM) return -1;

    s_alarm[index].enable = 0u;
    return (prv_Reschedule() == 0) ? 0 : -3;
}

void Bsp_Rtc_RegisterAlarmCb(Bsp_Rtc_AlarmCb_t cb)
{
    s_cb = cb;
}

/* ============================================================================
 *  HAL 中断回调
 * ==========================================================================*/
void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef *h)
{
    (void)h;
    prv_OnHwAlarm(0u);
}

#if (BSP_RTC_HW_ALARM_NUM >= 2u)
void HAL_RTCEx_AlarmBEventCallback(RTC_HandleTypeDef *h)
{
    (void)h;
    prv_OnHwAlarm(1u);
}
#endif

#endif
