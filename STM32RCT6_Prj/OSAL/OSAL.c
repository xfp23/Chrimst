#include "OSAL.h"
#include "UserApp.h"

/**
 * @brief 此处预留表组测驱动，注册全部的任务与事件
 *
 */
void OSAL_Init(void)
{
  MicroOS_Init();

  MicroOS_OSTimer_Create(OSAL_OSTIMER_SYSTICK, OSAL_OSTimer_SysTick, OS_MS_TICKS(1), true, NULL);
  MicroOS_OSTimer_Create(OSAL_OSTIMER_MIDDLE, OSAL_OSTimer_MiddleTick, OS_MS_TICKS(1), true, NULL);

  MicroOS_RegisterEvent(OSAL_EVENT_ADC, "Cal Adc", OSAL_Event_Adc, &UserApp.sensor);
  MicroOS_RegisterEvent(OSAL_EVENT_SLEEP, "Sleep", OSAL_Event_Sleep, NULL); // 
  MicroOS_RegisterEvent(OSAL_EVENT_FLASH, "Change", OSAL_Event_ChangeFlash, NULL); 
  MicroOS_RegisterEvent(OSAL_EVENT_POWERON, "PowerOn", OSAL_Event_PowerOn, NULL); 

  MicroOS_RegisterMessageEvent(OSAL_MSGEVENT_UARTRX, "MsgUartRx", OSAL_MsgEvent_UartRx, 5, 128);
  MicroOS_RegisterMessageEvent(OSAL_MSGEVENT_UARTTXDONE, "MsgUartTxDone", OSAL_MsgEvent_UartTxDone, 5, 1);

  MicroOS_AddTask(OSAL_TASK_SYSRELAY, "SysRelay", OSAL_TASK_SysRelay, NULL, OS_MS_TICKS(1));
  MicroOS_AddTask(OSAL_TASK_MIDDLEWARE, "MiddlewareDrv", OSAL_Task_Middleware, NULL, OS_MS_TICKS(1));
  MicroOS_AddTask(OSAL_TASK_APP, "Application", OSAL_Task_UserApp, NULL, OS_MS_TICKS(10));
  MicroOS_AddTask(OSAL_TASK_BATSTA,"BatSta",OSAL_Task_BatSta,&UserApp.sensor,OS_MS_TICKS(1000));
	MicroOS_AddTask(OSAL_TASK_RTC, "RTC", OSAL_Task_Rtc, &UserApp.Rtc, OS_MS_TICKS(700));


  MicroOS_OSTimer_Start(OSAL_OSTIMER_SYSTICK);
  MicroOS_OSTimer_Start(OSAL_OSTIMER_MIDDLE);
}
