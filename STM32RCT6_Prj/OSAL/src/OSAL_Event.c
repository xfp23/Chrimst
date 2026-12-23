#include "OSAL_Event.h"
#include "main.h"
#include "UserApp.h"

void OSAL_Event_Adc(void *param)
{
    (void)(param);
}

void OSAL_Event_Sleep(void *param)
{
    (void)(param);

    UserApp_Termination();

    // 关闭底层的东西，然后进入休眠啥的
}
