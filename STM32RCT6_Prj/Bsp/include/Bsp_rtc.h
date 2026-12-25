#ifndef BSP_RTC_H
#define BSP_RTC_H

#include "Bsp_conf.h"

#if BSP_RTC_ENABLE
#include <stdint.h>
#include "rtc.h"

#ifdef __cplusplus
extern "C"{
#endif

#ifndef BSP_RTC_ALARM_NUM
#define BSP_RTC_ALARM_NUM      4u   /* 软件闹钟个数 */
#endif

/* 硬件闹钟个数: F1=1, G4/F4/L4=2 (A/B) */
#ifndef BSP_RTC_HW_ALARM_NUM
#define BSP_RTC_HW_ALARM_NUM   1u
#endif

/* 1: 日历型 RTC (G4/F4/L4...), 0: 秒计数型 (F1). 自动判断, 也可手动覆盖 */
#ifndef BSP_RTC_CALENDAR
  #if defined(RTC_ALARMMASK_NONE)
    #define BSP_RTC_CALENDAR   1
  #else
    #define BSP_RTC_CALENDAR   0
  #endif
#endif

#if (BSP_RTC_HW_ALARM_NUM < 1u) || (BSP_RTC_HW_ALARM_NUM > 2u)
#error "BSP_RTC_HW_ALARM_NUM must be 1 or 2"
#endif

/** 闹钟触发回调 (中断中调用, 只做置标志) */
typedef void (*Bsp_Rtc_AlarmCb_t)(uint8_t index);

extern void Bsp_Rtc_Init(void);

/* 0 成功, 负数失败. week: 0=周日, 1~6=周一~周六 */
extern int Bsp_Rtc_SetDate(uint8_t year, uint8_t month, uint8_t day);
extern int Bsp_Rtc_SetTime(uint8_t hour, uint8_t minute, uint8_t second);
extern int Bsp_Rtc_GetDate(uint8_t *year, uint8_t *month, uint8_t *day, uint8_t *week);
extern int Bsp_Rtc_GetTime(uint8_t *hour, uint8_t *minute, uint8_t *second);

/* 多闹钟 (index 从 0 开始, 只有时分秒; repeat=0 单次, 非零每天重复).
 * SetAlarm: -1 闹钟索引无效, -2 时间无效, -3 闹钟调度失败. */
extern int Bsp_Rtc_SetAlarm(uint8_t index, uint8_t hour, uint8_t minute, uint8_t second, uint8_t repeat);
extern int  Bsp_Rtc_ClearAlarm(uint8_t index);
extern void Bsp_Rtc_RegisterAlarmCb(Bsp_Rtc_AlarmCb_t cb);

#ifdef __cplusplus
}
#endif

#endif

#endif
