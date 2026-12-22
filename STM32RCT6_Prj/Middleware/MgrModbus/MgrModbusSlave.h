#ifndef MGRMODBUSSLAVE_H
#define MGRMODBUSSLAVE_H

#include "RtuSlave.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern void MgrModbusSlave_Init(void);

extern void MgrModbusSlave_TimerHandler(void);

extern void MgrModbusSlave_TickHandler(void);

#ifdef __cplusplus
}
#endif

#endif
