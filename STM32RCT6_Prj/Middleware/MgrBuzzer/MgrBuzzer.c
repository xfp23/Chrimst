#include "MgrBuzzer.h"
#include "Bsp.h"

MicroBuzzer_Handle_t MgrBuzzer_buz0 = NULL;

static void BuzOn(void *param)
{
    (void)param;
    Bsp_Pwm_Start(0,1);
}

static void BuzOff(void *param)
{
    (void)param;
    Bsp_Pwm_Stop(0,1);
}

void MgrBuzzer_Init(void)
{
    MicroBuzzer_Conf_t buz_conf = {
        .start = BuzOn,
        .start_param = NULL,
        .stop = BuzOff,
        .stop_param = NULL,
    };

    MicroBuzzer_Init(&MgrBuzzer_buz0, &buz_conf);
}

void MgrBuzzer_TickHandler(void)
{
    MicroBuzzer_TickHandler(MgrBuzzer_buz0);
}

void MgrBuzzer_TimerHandler(void)
{
    MicroBuzzer_TimerHandler(MgrBuzzer_buz0);
}
