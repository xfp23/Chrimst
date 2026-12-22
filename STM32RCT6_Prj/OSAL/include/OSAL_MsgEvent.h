/**
 * @file OSAL_MsgEvent.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-09-10
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef OSAL_MSGEVENT_H
#define OSAL_MSGEVENT_H

#include "MicroOS.h"

#ifdef __cplusplus
extern "C"
{
#endif

enum {
    OSAL_MSGEVENT_UARTRX,
    OSAL_MSGEVENT_UARTTXDONE,
};

extern void OSAL_MsgEvent_UartRx(const MicroOSQueue_Message_t *param);

extern void OSAL_MsgEvent_UartTxDone(const MicroOSQueue_Message_t *param);

#ifdef __cplusplus
}
#endif

#endif
