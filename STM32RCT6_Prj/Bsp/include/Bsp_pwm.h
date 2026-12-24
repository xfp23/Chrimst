#ifndef BSP_PWM_H
#define BSP_PWM_H

#include "Bsp_conf.h"

#if BSP_PWM_ENABLE
#include <stdint.h>
#include "tim.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define BSP_PWM_INSTANCE_NUM   1u
#define BSP_PWM_TIMER_CHANNEL  4u

extern void Bsp_Pwm_Init(void);

/** 启动某通道输出, 0 成功 */
extern int Bsp_Pwm_Start(uint8_t Instance, uint8_t Channel);

/** 停止某通道输出, 0 成功 */
extern int Bsp_Pwm_Stop(uint8_t Instance, uint8_t Channel);

/**
 * 设置定时器频率 (整个定时器, 所有通道共用)
 * 内部会按比例缩放所有通道的比较值, 保持各自占空比不变
 * 0 成功, 负数失败
 */
extern int Bsp_Pwm_SetFreq(uint8_t Instance, uint32_t Freq);

/** 设置某通道占空比 (0.0~100.0), 0 成功 */
extern int Bsp_Pwm_SetDuty(uint8_t Instance, uint8_t Channel, float Duty);

/** 读取当前定时器频率 (Hz), 失败返回 0 */
extern uint32_t Bsp_Pwm_GetFreq(uint8_t Instance);

#ifdef __cplusplus
}
#endif

#endif

#endif

