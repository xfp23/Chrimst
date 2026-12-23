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
	HAL_GPIO_TogglePin(LIFE_LED_GPIO_Port, LIFE_LED_Pin);
	
}

void OSAL_Task_BatSta(void *param)
{
	
}


void OSAL_Task_UserApp(void *param)
{
	(void)param;

	UserApp_TimerHandler();
}
