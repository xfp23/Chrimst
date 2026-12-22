#include "Bsp_adc.h"
#include <string.h>

#if BSP_ADC_ENABLE

static volatile uint16_t s_adc[BSP_ADC_INSTANCE_NUM][BSP_ADC_CHANNEL_NUM];
const uint8_t ch_num[BSP_ADC_INSTANCE_NUM] = {2};

/* 指针本身是 const, 指向的 handle 可改 */
static ADC_HandleTypeDef * const s_hadc[BSP_ADC_INSTANCE_NUM] = { &hadc1 };

void Bsp_Adc_Init(void)
{
    memset((void *)s_adc, 0, sizeof(s_adc));

    for (uint8_t i = 0; i < BSP_ADC_INSTANCE_NUM; i++)
    {
        HAL_ADCEx_Calibration_Start(s_hadc[i]);
    }
}

void Bsp_Adc_Start(uint8_t Instance)
{
    if (Instance >= BSP_ADC_INSTANCE_NUM) return;

    HAL_ADC_Start_DMA(s_hadc[Instance],(uint32_t *)s_adc[Instance],ch_num[Instance]);
}

void Bsp_Adc_Stop(uint8_t Instance)
{
    if (Instance >= BSP_ADC_INSTANCE_NUM) return;

    HAL_ADC_Stop_DMA(s_hadc[Instance]);
}

uint16_t Bsp_Adc_GetConvData(uint8_t Instance, uint8_t channel)
{
    if (Instance >= BSP_ADC_INSTANCE_NUM || channel >= ch_num[Instance])
    {
        return 0;
    }

    return s_adc[Instance][channel];
}

#endif