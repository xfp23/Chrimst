#ifndef USERAPP_H
#define USERAPP_H

#include "main.h"
#include "Middleware.h"


#ifdef __cplusplus
extern "C"
{
#endif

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
	UserApp_Bat_t bat;
} UserApp_Obj_t;

extern UserApp_Obj_t UserApp;

extern void UserApp_Init(void);

#ifdef __cplusplus
}
#endif

#endif
