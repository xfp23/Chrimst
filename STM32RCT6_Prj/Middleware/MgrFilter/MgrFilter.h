#ifndef MGRFILTER_H
#define MGRFILTER_H

#include "MicroAVG.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern void MgrFilter_Init(void);

extern void MgrFilter_TimerHandler(void);

#ifdef __cplusplus
}
#endif

#endif
