#ifndef MGRBUZZER_H
#define MGRBUZZER_H

#include "MicroBuzzer.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern MicroBuzzer_Handle_t Buzzer;

extern void MgrBuzzer_Init(void);

extern void MgrBuzzer_TickHandler(void);

extern void MgrBuzzer_TimerHandler(void);

#ifdef __cplusplus
}
#endif

#endif