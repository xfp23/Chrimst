#include "Middleware.h"

void Middleware_Init(void)
{
   MicroMem_Init();

   MgrModbusSlave_Init();
   MgrGui_Init();
   MgrBuzzer_Init();
   MgrEncoder_Init();
   MgrFilter_Init();
   MgrNtc_Init();
   MgrKey_Init();
}

void Middleware_TickHandler(void)
{
   MgrModbusSlave_TickHandler();
   MgrBuzzer_TickHandler();
   MgrEncoder_TickHandler();
   MgrKey_TickHandler();
}

void Middleware_TimerHandler(void)
{
   MgrModbusSlave_TimerHandler();
   MgrBuzzer_TimerHandler();
   MgrEncoder_TimerHandler();
   MgrFilter_TimerHandler();
   MgrKey_TimerHandler();
}
