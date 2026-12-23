#ifndef MIDDLEWARE_H
#define MIDDLEWARE_H

#include "MicroMem.h" // 特殊组件，直接用
#include "MicroOS.h"
#include "MgrModbusSlave.h"
#include "MgrGui.h"
#include "MgrBuzzer.h"
#include "MgrEncoder.h"
#include "MgrFilter.h"
#include "MgrNtc.h"
#include "MgrKey.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern void Middleware_Init(void);

extern void Middleware_TickHandler(void);

extern void Middleware_TimerHandler(void);

#ifdef __cplusplus
}
#endif

#endif
