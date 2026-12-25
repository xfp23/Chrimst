#ifndef USERAPP_H
#define USERAPP_H

#include "main.h"
#include "Middleware.h"
#include "UI_Interface.h"


#ifdef __cplusplus
extern "C"
{
#endif

#define ON (0x01)
#define OFF (0x00)

#define CHARGING_READ() HAL_GPIO_ReadPin(CHARGE_STA_GPIO_Port,CHARGE_STA_Pin)
#define CHARGESTANDBY_READ() HAL_GPIO_ReadPin(CHARGE_STANDBY_GPIO_Port,CHARGE_STANDBY_Pin)
#define ENCODER_S_READ() HAL_GPIO_ReadPin(ENCODER_S_GPIO_Port,ENCODER_S_Pin)
#define LIFE_LED_CTR(x) HAL_GPIO_WritePin(LIFE_LED_GPIO_Port,LIFE_LED_Pin,x)


typedef struct 
{
	uint16_t adc;
	float value;
} UserApp_AnalogFloat_t;

typedef struct 
{
	uint8_t charging;
	uint8_t standby;
	UserApp_AnalogFloat_t vol;
} UserApp_Bat_t;

typedef struct 
{
	UserApp_AnalogFloat_t bat_vol;
	UserApp_AnalogFloat_t pcb_temp;
	uint8_t charge_sta;
	uint8_t charge_full;
	float bat_percen; // 电池百分比
}UserApp_Sensor_t;

typedef struct 
{
	uint8_t year;
	uint8_t mon;
	uint8_t day;
	uint8_t hour;
	uint8_t min;
	uint8_t sec;
	uint8_t week;
}UserApp_Rtc_t;

typedef struct 
{
	bool is_notice;
	unsigned char *notice_text;
} UserApp_Notice_t;
// typedef struct 
// {
// 	uint8_t resv;
// } UserApp_Flash_t;
typedef struct
{
	uint8_t enc_left;
	uint8_t enc_right;
}UserApp_Event_t;

typedef struct 
{
	volatile uint32_t cnt;
	volatile bool en;
}UserApp_Shock_t;

typedef struct 
{
	volatile bool is_trigger;
	volatile uint8_t id;
} UserApp_Alarm_t;

typedef struct 
{
	UserApp_Sensor_t sensor;
	UserApp_Rtc_t Rtc;
	UserApp_Notice_t notice; // 通知
	UserApp_Event_t event;
	UserApp_Shock_t shock; 
	UserApp_Alarm_t alarm; // 闹钟
} UserApp_Obj_t;

extern UserApp_Obj_t UserApp;
extern volatile int UserApp_RtcAlarmStatus;

extern void UserApp_Init(void);

extern void UserApp_TimerHandler(void); 

extern void UserApp_Termination(void);

extern uint8_t Battery_GetPercent(uint16_t voltage_mv);

#ifdef __cplusplus
}
#endif

#endif
