#ifndef MICROENCODER_H
#define MICROENCODER_H

#include "MicroEncoder_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#if MICROENCODER_USE_MEM
extern MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Handle_t *Handle, const MicroEncoder_Conf_t *conf);
#else
extern MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Obj_t *Obj, const MicroEncoder_Conf_t *conf);
#endif


extern  MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle);

extern void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle);

extern void MicroEncoder_TimerHandler(MicroEncoder_Handle_t Handle);

#ifdef __cplusplus
}
#endif
#endif