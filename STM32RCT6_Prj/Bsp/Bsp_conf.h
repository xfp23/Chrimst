/*
 * Bsp_conf.h
 *
 *  Created on: 2026年10月12日
 *      Author: xfp23
 */

#ifndef BSP_CONF_H
#define BSP_CONF_H

#include "stdint.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define STM32F103RCT6_BSP_VERSION "0.0.1"

#define BSP_ADC_ENABLE 1u

#define BSP_CAN_ENABLE 0u

#define BSP_ICU_ENABLE 0u

#define BSP_LIN_ENABLE 0u

#define BSP_PWM_ENABLE 1u

#define BSP_UART_ENABLE 1u

#define BSP_WAKE_ENABLE 0u

#define BSP_WDG_ENABLE 1u

#define BSP_I2C_ENABLE 0u

#define BSP_RTC_ENABLE 1u

#ifdef __cplusplus
}
#endif

#endif /* BSP_CONF_H_ */
