#include "OSAL_Event.h"
#include "main.h"
#include "UserApp.h"

void OSAL_Event_Adc(void *param)
{
    UserApp_Sensor_t *p = (UserApp_Sensor_t *)(param);

    p->bat_vol.value = ((float)p->bat_vol.adc / 4095.0f * 3.3) * 2;

    Ntc_CalTempture(&MgrNtc_PcbTemp, p->pcb_temp.adc, &UserApp.sensor.pcb_temp.value);

    p->bat_percen = Battery_GetPercent(p->bat_vol.value * 1000);
}

void OSAL_Event_Sleep(void *param)
{
    (void)(param);

    UserApp_Termination();

    // 关闭底层的东西，然后进入休眠啥的
    Bsp_Adc_Stop(0);
    Bsp_Pwm_Stop(0, 1);
    OLED_Clear();
    OLED_DisPlay_Off();

    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    HAL_NVIC_DisableIRQ(EXTI0_IRQn);

    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_SuspendTick();                    // 否则 SysTick 1ms 就把它唤醒
    __HAL_GPIO_EXTI_CLEAR_IT(ENCODER_S_Pin); // 清掉旧的挂起标志
    __HAL_GPIO_EXTI_CLEAR_IT(SHOCK_Pin); // 清掉旧的挂起标志

    HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
    // 唤醒后从这里继续
    SystemClock_Config(); // 恢复 HSE + PLL
//		__HAL_RCC_PWR_CLK_DISABLE();
    HAL_ResumeTick();
}

void OSAL_Event_ChangeFlash(void *param)
{
    (void)param;

    Bsp_Flash_WriteDflash(0, (const uint8_t *)&UI_Flash, sizeof(UI_FlashParams));
}

void OSAL_Event_PowerOn(void *param)
{
    (void)param;
    Bsp_Adc_Start(0);
    //    OLED_Init();
    //    OLED_ColorTurn(0);   // 0正常显示，1 反色显示
    //    OLED_DisplayTurn(0); // 0正常显示 1 屏幕翻转显示
    HAL_NVIC_DisableIRQ(EXTI3_IRQn);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    OLED_DisPlay_On();
    MicroOS_ResumeTask(OSAL_TASK_MIDDLEWARE);
    MicroOS_ResumeTask(OSAL_TASK_RTC);
    MicroOS_ResumeTask(OSAL_TASK_BATSTA);
    MicroOS_OSTimer_Start(OSAL_OSTIMER_MIDDLE);
}
