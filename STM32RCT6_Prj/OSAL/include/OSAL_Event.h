#ifndef OSAL_EVENT_H
#define OSAL_EVENT_H

#ifdef __cplusplus
extern "C"
{
#endif

enum {
	OSAL_EVENT_ADC,
	OSAL_EVENT_SLEEP,
};

extern void OSAL_Event_Adc(void *param);

extern void OSAL_Event_Sleep(void *param);

#ifdef __cplusplus 
}
#endif

#endif
