#include "main.h"
#include "OSAL_Task.h"
#include "UserApp.h"
#include "adc.h"
#include "MgrGui.h"

void OSAL_TASK_SysRelay(void *param)
{
	(void)param;
	Bsp_TimerHandler();
	MgrKey_TimerHandler();
}

void OSAL_Task_Life(void *param)
{
	(void)param;
	HAL_GPIO_TogglePin(LIFE_LED_GPIO_Port, LIFE_LED_Pin);
}

void OSAL_Task_UserApp(void *param)
{
	(void)param;

	UserApp_TimerHandler();
}

void OSAL_Task_Rtc(void *param)
{
	UserApp_Rtc_t *p = (UserApp_Rtc_t *)param;

	Bsp_Rtc_GetTime(&p->hour, &p->min, &p->sec);
	Bsp_Rtc_GetDate(&p->year, &p->mon, &p->day, &p->week);
}

void OSAL_Task_Middleware(void *param)
{
	(void)param;
	Middleware_TimerHandler();
}

void OSAL_Task_BatSta(void *param)
{
	UserApp_Sensor_t *p = (UserApp_Sensor_t *)param;

	p->charge_full = !(CHARGESTANDBY_READ());
	p->charge_sta = !(CHARGING_READ());

	if ((p->bat_percen >= 100.0f || p->charge_full == ON) && p->charge_sta == ON)
	{
		UserApp.notice.is_notice = true;
		if (UI_Flash.language == OFF)
		{
			UserApp.notice.notice_text = (unsigned char *)"\xE5\xB7\xB2\xE5\x85\x85\xE6\xBB\xA1";
		}
		else
		{
			UserApp.notice.notice_text = (unsigned char *)"Battery fully charged";
		}
	}
	else if (p->bat_percen >= 100.0f && p->charge_full == OFF && p->charge_sta == ON)
	{
		UserApp.notice.is_notice = true;

		if (UI_Flash.language == OFF)
		{
			UserApp.notice.notice_text = (unsigned char *)"\xE6\x9C\xAA\xE6\xA3\x80\xE6\xB5\x8B\xE5\x88\xB0\xE7\x94\xB5\xE6\xB1\xA0";
		}
		else
		{
			UserApp.notice.notice_text = (unsigned char *)"Battery missing";
		}
	}
	else if (p->bat_percen <= 20.0f && p->charge_full == OFF && p->charge_sta == OFF)
	{
		UserApp.notice.is_notice = true;

		if (UI_Flash.language == OFF)
		{
			UserApp.notice.notice_text = (unsigned char *)"\xE7\x94\xB5\xE9\x87\x8F\xE4\xBD\x8E";
		}
		else
		{
			UserApp.notice.notice_text = (unsigned char *)"Low battery";
		}
	}
	else
	{
		UserApp.notice.is_notice = false;
		UserApp.notice.notice_text = NULL;
	}
}

void OSAL_Task_KeyDrv(void *param)
{
	(void)param;
}
