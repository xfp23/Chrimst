#include "UserApp.h"

UserApp_Obj_t UserApp = {0};

void UserApp_Init(void)
{
    
}


void UserApp_TimerHandler(void)
{
    UI_App_Task();
}

void UserApp_Termination(void)
{
    MicroOS_TriggerEvent(OSAL_EVENT_SLEEP);
}
