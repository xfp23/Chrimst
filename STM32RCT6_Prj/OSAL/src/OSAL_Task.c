#include "main.h"
#include "OSAL_Task.h"
#include "UserApp.h"
#include "adc.h"
#include "MgrGui.h"

void OSAL_TASK_SysRelay(void *param)
{
	(void)param;
	Bsp_TimerHandler();
	Middleware_TimerHandler();
}

void OSAL_Task_Life(void *param)
{
	(void)param;
	HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_10);
//	HAL_UART_Transmit_DMA(&huart1,(const uint8_t*)"Merry Christmas",15);
	
}

void OSAL_Task_BatSta(void *param)
{
	UserApp.bat.charging = CHARGING_READ();
	UserApp.bat.standby = CHARGESTANDBY_READ();
	HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1, 10);
	UserApp.bat.vol.adc =  HAL_ADC_GetValue(&hadc1);
	HAL_ADC_Stop(&hadc1);
	
	UserApp.bat.vol.value = (((float)UserApp.bat.vol.adc / 4095.0f) * 3.3f) * 2.0f;
	
}


void OSAL_Task_Gui(void *param)
{
	(void)param;

	MgrGui_Task();
}
