#ifndef OSAL_EVENT_H
#define OSAL_EVENT_H

#ifdef __cplusplus
extern "C"
{
#endif

enum
{
	OSAL_EVENT_ADC,
	OSAL_EVENT_SLEEP,
	OSAL_EVENT_FLASH,
	OSAL_EVENT_POWERON,
};

extern void OSAL_Event_Adc(void *param);

extern void OSAL_Event_Sleep(void *param);

extern void OSAL_Event_ChangeFlash(void *param);

extern void OSAL_Event_PowerOn(void *param);

#ifdef __cplusplus
}
#endif

#endif
