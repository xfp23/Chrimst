#ifndef RTU_MASTER_H
#define RTU_MASTER_H

#include "RtuMaster_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#if RTU_MASTER_ENABLE

extern RTU_Sta_t RtuMaster_Init(void);

#endif

#ifdef __cplusplus
}
#endif

#endif
