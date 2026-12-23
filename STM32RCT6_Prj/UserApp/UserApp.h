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
}UserApp_Sensor_t;

typedef struct 
{
	uint8_t year;
	uint8_t mon;
	uint8_t day;
	uint8_t hour;
	uint8_t min;
	uint8_t sec;
}UserApp_Rtc_t;

// typedef struct 
// {
// 	uint8_t resv;
// } UserApp_Flash_t;

typedef struct 
{
	UserApp_Sensor_t sensor;
	// UserApp_Bat_t bat;
	UserApp_Rtc_t Rtc;
	uint32_t shock_count;
} UserApp_Obj_t;

extern UserApp_Obj_t UserApp;

extern void UserApp_Init(void);

extern void UserApp_TimerHandler(void); 

extern void UserApp_Termination(void);

#ifdef __cplusplus
}
#endif

#endif
