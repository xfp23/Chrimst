#include "UserApp.h"

UserApp_Obj_t UserApp = {0};

void UserApp_Init(void)
{
    Bsp_Pwm_SetFreq(0,4000);
    Bsp_Pwm_SetDuty(0,1,50);
	Bsp_Adc_Start(0);
	Bsp_Rtc_GetTime(&UserApp.Rtc.hour,&UserApp.Rtc.min,&UserApp.Rtc.sec);
	Bsp_Rtc_GetDate(&UserApp.Rtc.year,&UserApp.Rtc.mon,&UserApp.Rtc.day,&UserApp.Rtc.week);

    Bsp_Flash_ReadDflash(0,(uint8_t*)&UI_Flash,sizeof(UI_FlashParams));

    if(UI_Flash.vaild == 0xFF)
    {
        memset(&UI_Flash,0,sizeof(UI_FlashParams));
        Bsp_Flash_WriteDflash(0,(const uint8_t*)&UI_Flash,sizeof(UI_FlashParams));
    }
}


void UserApp_TimerHandler(void)
{
    UI_In.has_notification = UserApp.notice.is_notice;
    UI_In.notification_text = UserApp.notice.notice_text;
    UI_In.weekday = UserApp.Rtc.week;
    UI_In.software_version = SOFTERWARE_VERSION;
    UI_In.hardware_version = HARDWARE_VERSION;
    UI_In.encoder_left = UserApp.event.enc_left;
    UI_In.encoder_right = UserApp.event.enc_right;
    UI_In.middle_key = (uint8_t)Microkey_GetKeyTouchSta(MgrKey_Encmid);
    UI_In.vibration = UserApp.shock.en;
    UI_In.rtc_hour = UserApp.Rtc.hour;
    UI_In.rtc_minute = UserApp.Rtc.min;
    UI_In.rtc_second = UserApp.Rtc.sec;
    UI_In.rtc_day = UserApp.Rtc.day;
    UI_In.rtc_month = UserApp.Rtc.mon;
    UI_In.rtc_year = 2000U + UserApp.Rtc.year;
    UI_In.battery_charging = UserApp.sensor.charge_sta;
    UI_In.battery_full = UserApp.sensor.charge_full;
    UI_In.battery_voltage = UserApp.sensor.bat_vol.value;
    UI_In.battery_percent = UserApp.sensor.bat_percen;
    UI_In.ntc_temperature = UserApp.sensor.pcb_temp.value;
    UI_In.alarm_triggered = UserApp.alarm.is_trigger;
    UI_In.alarm_id = UserApp.alarm.id;

    UI_App_Task();

	if(UserApp.event.enc_left != 0)
	{
		   UserApp.event.enc_left = 0;
	}
	if(UserApp.event.enc_right != 0)
	{
	    UserApp.event.enc_right = 0;
	}

	if(UserApp.shock.en == true)
	{
	    UserApp.shock.en = false;
	}


    if(UI_Out.settings_changed)
    {
        MicroOS_TriggerEvent(OSAL_EVENT_FLASH);
    }

    if(UI_Out.alarms_changed && UI_Flash.alarms[UI_Out.alarm_id].enabled)
    {
        Bsp_Rtc_SetAlarm(UI_Out.alarm_id,UI_Flash.alarms[UI_Out.alarm_id].hour,UI_Flash.alarms[UI_Out.alarm_id].minute,UI_Flash.alarms[UI_Out.alarm_id].second,UI_Flash.alarms[UI_Out.alarm_id].repeat);
    }
		
		LIFE_LED_CTR(UI_Out.led_state);

    if(UI_Out.rtc_changed)
    {
	    Bsp_Rtc_SetTime(UI_Out.rtc_hour,UI_Out.rtc_minute,UI_Out.rtc_second);
	    Bsp_Rtc_SetDate(UI_Out.rtc_year,UI_Out.rtc_month,UI_Out.rtc_day);
        UI_Out.rtc_changed = 0;
    }

    if(UI_Out.factory_reset)
    {
        UI_Out.factory_reset = 0;
        memset(&UI_Flash,0,sizeof(UI_FlashParams));
        MicroOS_TriggerEvent(OSAL_EVENT_FLASH);
    }

    if(UI_Out.buzzer == 0 && !MicroBuzzer_IsBusy(MgrBuzzer_buz0))
    {
        MicroBuzzer_Stop(MgrBuzzer_buz0);
    } else if(UI_Out.buzzer == 1)
    {
        MicroBuzzer_SetAction(MgrBuzzer_buz0,200,200,2);
    } else if(UI_Out.buzzer == 2)
    {
        MicroBuzzer_SetAction(MgrBuzzer_buz0,100,100,2);
    }

    if(UI_Out.power_command == UI_POWER_COMMAND_SHUTDOWN) // 关机
    {
        UserApp_Termination();

    } else if(UI_Out.power_command == UI_POWER_COMMAND_STANDBY) // 待机
    {
//       MicroOS_SuspendTask(OSAL_TASK_MIDDLEWARE);
//        MicroOS_SuspendTask(OSAL_TASK_RTC);

//			MicroOS_OSTimer_Stop(OSAL_OSTIMER_MIDDLE);
//        MicroOS_SuspendTask(OSAL_TASK_BATSTA);
    } else if(UI_Out.power_command == UI_POWER_COMMAND_ON) // 开机
    {
        MicroOS_TriggerEvent(OSAL_EVENT_POWERON);
    }
}

void UserApp_Termination(void)
{
		MicroOS_SuspendTask(OSAL_TASK_MIDDLEWARE);
    MicroOS_SuspendTask(OSAL_TASK_RTC);
    MicroOS_SuspendTask(OSAL_TASK_BATSTA);
    MicroOS_OSTimer_Stop(OSAL_OSTIMER_MIDDLE);
    MicroOS_TriggerEvent(OSAL_EVENT_SLEEP);
}
