#ifndef MGRKEY_H
#define MGRKEY_H

#include "Microkey.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern Microkey_Handle_t MgrKey_Encmid;

extern void MgrKey_Init(void);

extern void MgrKey_TimerHandler(void);

extern void MgrKey_TickHandler(void);

#ifdef __cplusplus
}
#endif

#endif
