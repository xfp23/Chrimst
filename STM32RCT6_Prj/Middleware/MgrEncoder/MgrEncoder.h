#ifndef MGRENCODER_H
#define MGRENCODER_H

#include "MicroEncoder.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern MicroEncoder_Handle_t MgrEncoder_Enc0;

extern void MgrEncoder_Init(void);

extern void MgrEncoder_TickHandler(void);

extern void MgrEncoder_TimerHandler(void);

#ifdef __cplusplus
}
#endif

#endif
