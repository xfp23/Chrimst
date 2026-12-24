#include "Bsp_pwm.h"

#if BSP_PWM_ENABLE

static TIM_HandleTypeDef * const s_htim[BSP_PWM_INSTANCE_NUM] = { &htim3 };

/* 下标 0~3 对应 CH1~CH4 */
static const uint32_t s_ch[BSP_PWM_TIMER_CHANNEL] =
{
    TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
};

/* 定时器计数时钟 = TIMxCLK / (PSC+1), 运行时计算, 不写死 */
static uint32_t prv_TimerClk(TIM_HandleTypeDef *h)
{
    uint32_t pclk, tclk;

    if (h->Instance == TIM1 || h->Instance == TIM8)
    {
        pclk = HAL_RCC_GetPCLK2Freq();
        tclk = (RCC->CFGR & RCC_CFGR_PPRE2) ? pclk * 2u : pclk;
    }
    else
    {
        pclk = HAL_RCC_GetPCLK1Freq();
        tclk = (RCC->CFGR & RCC_CFGR_PPRE1) ? pclk * 2u : pclk;
    }
    return tclk / (h->Instance->PSC + 1u);
}

static int prv_Check(uint8_t Instance, uint8_t Channel)
{
    if (Instance >= BSP_PWM_INSTANCE_NUM) return -1;
    if (Channel < 1u || Channel > BSP_PWM_TIMER_CHANNEL) return -2;
    return 0;
}

void Bsp_Pwm_Init(void)
{
}

int Bsp_Pwm_Start(uint8_t Instance, uint8_t Channel)
{
    int r = prv_Check(Instance, Channel);
    if (r) return r;

    return (HAL_TIM_PWM_Start(s_htim[Instance], s_ch[Channel - 1u]) == HAL_OK) ? 0 : -3;
}

int Bsp_Pwm_Stop(uint8_t Instance, uint8_t Channel)
{
    int r = prv_Check(Instance, Channel);
    if (r) return r;

    return (HAL_TIM_PWM_Stop(s_htim[Instance], s_ch[Channel - 1u]) == HAL_OK) ? 0 : -3;
}

uint32_t Bsp_Pwm_GetFreq(uint8_t Instance)
{
    TIM_HandleTypeDef *h;

    if (Instance >= BSP_PWM_INSTANCE_NUM) return 0;
    h = s_htim[Instance];

    return prv_TimerClk(h) / (__HAL_TIM_GET_AUTORELOAD(h) + 1u);
}

int Bsp_Pwm_SetFreq(uint8_t Instance, uint32_t Freq)
{
    TIM_HandleTypeDef *h;
    uint32_t newPeriod, oldPeriod, i;

    if (Instance >= BSP_PWM_INSTANCE_NUM) return -1;
    if (Freq == 0u) return -2;

    h = s_htim[Instance];

    newPeriod = prv_TimerClk(h) / Freq;
    if (newPeriod < 2u || newPeriod > 65536u) return -3;   /* 超出范围 */

    oldPeriod = __HAL_TIM_GET_AUTORELOAD(h) + 1u;

    /* 先缩放所有通道的比较值, 保持各自占空比 */
    for (i = 0; i < BSP_PWM_TIMER_CHANNEL; i++)
    {
        uint32_t cmp = __HAL_TIM_GET_COMPARE(h, s_ch[i]);
        cmp = (uint32_t)(((uint64_t)cmp * newPeriod) / oldPeriod);
        __HAL_TIM_SET_COMPARE(h, s_ch[i], cmp);
    }

    __HAL_TIM_SET_AUTORELOAD(h, newPeriod - 1u);
    h->Init.Period = newPeriod - 1u;

    return 0;
}

int Bsp_Pwm_SetDuty(uint8_t Instance, uint8_t Channel, float Duty)
{
    TIM_HandleTypeDef *h;
    uint32_t period, cmp;
    int r = prv_Check(Instance, Channel);
    if (r) return r;

    if (Duty < 0.0f)   Duty = 0.0f;
    if (Duty > 100.0f) Duty = 100.0f;

    h = s_htim[Instance];
    period = __HAL_TIM_GET_AUTORELOAD(h) + 1u;
    cmp = (uint32_t)((float)period * Duty / 100.0f + 0.5f);   /* 四舍五入 */
    if (cmp > period) cmp = period;                            /* 100% 时 CCR = ARR+1 */

    __HAL_TIM_SET_COMPARE(h, s_ch[Channel - 1u], cmp);
    return 0;
}

#endif
