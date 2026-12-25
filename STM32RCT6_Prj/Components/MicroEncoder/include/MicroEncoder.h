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

/* 丢弃尚未分发的事件 */
extern  MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle);
/* 固定周期调用（建议 1ms） */
extern void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle);
/* 主循环或任务中调用，每次最多分发一个事件 */
extern void MicroEncoder_TimerHandler(MicroEncoder_Handle_t Handle);

#ifdef __cplusplus
}
#endif
#endif