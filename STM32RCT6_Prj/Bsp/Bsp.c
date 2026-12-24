#include "Bsp.h"

void Bsp_Init(void)
{
   Bsp_Flash_Init();

#if BSP_RTC_ENABLE
    Bsp_Rtc_Init();
#endif

#if BSP_ADC_ENABLE
    Bsp_Adc_Init();
#endif

#if BSP_UART_ENABLE
    Bsp_Uart_Init();
#endif
	
#if BSP_PWM_ENABLE
	Bsp_Pwm_Init();
#endif
}

void Bsp_TimerHandler(void)
{
#if BSP_WDG_ENABLE
    Bsp_Wdg_Feed();
#endif
}
