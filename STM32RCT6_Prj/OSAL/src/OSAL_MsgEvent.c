#include "OSAL_MsgEvent.h"
#include "UserApp.h"

void OSAL_MsgEvent_UartRx(const MicroOSQueue_Message_t *param)
{
	RtuSlave_RxIndication(param->data,param->len);
}

void OSAL_MsgEvent_UartTxDone(const MicroOSQueue_Message_t *param)
{
	(void)param;

    if(*param->data == 1)
    {
        RtuSlave_HwRespTxDone();
    }
	
}
