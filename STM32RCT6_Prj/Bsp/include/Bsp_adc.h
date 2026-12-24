#ifndef BSP_ADC_H
#define BSP_ADC_H

#include "Bsp_conf.h"

#if BSP_ADC_ENABLE
#include <stdint.h>
#include "adc.h"

#ifdef __cplusplus
extern "C"{
#endif

#define BSP_ADC_INSTANCE_NUM   1u
#define BSP_ADC_CHANNEL_NUM    2u     /* 必须等于 CubeMX 中 Number Of Conversion */

extern void Bsp_Adc_Init(void);

/** 启动 DMA 连续转换, 启动后自动刷新, 不阻塞 */
extern void Bsp_Adc_Start(uint8_t Instance);

/** 停止转换 */
extern void Bsp_Adc_Stop(uint8_t Instance);

/** 读取最近一次转换值 (Rank 顺序) */
extern uint16_t Bsp_Adc_GetConvData(uint8_t Instance, uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif

#endif

