#include "OSAL_OSTimer.h"
#include "main.h"

void OSAL_OSTimer_SysTick(void *args)
{
    (void)args;
    MgrKey_TickHandler();
}

void OSAL_OSTimer_MiddleTick(void *args)
{
  (void)args;
  UI_Tick_1ms_ISR();
  Middleware_TickHandler();
}
