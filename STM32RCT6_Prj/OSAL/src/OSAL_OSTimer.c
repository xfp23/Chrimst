#include "OSAL_OSTimer.h"
#include "main.h"

void OSAL_OSTimer_SysTick(void *args)
{
    (void)args;
    Middleware_TickHandler();
}

void OSAL_OSTimer_UiTick(void *args)
{
  (void)args;
  UI_Tick_1ms_ISR();
}
