#ifndef BSP_H
#define BSP_H

#include "Bsp_conf.h"
#include "Bsp_uart.h"
#include "Bsp_wdg.h"
#include "Bsp_flash.h"
#include "Bsp_pwm.h"
#include "Bsp_rtc.h"
#include "Bsp_adc.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern void Bsp_Init(void);

extern void Bsp_TimerHandler(void);

#ifdef __cplusplus
}
#endif

#endif
