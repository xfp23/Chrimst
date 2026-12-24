#include "MgrEncoder.h"
#include "UserApp.h"

MicroEncoder_Handle_t MgrEncoder_Enc0 = NULL;

static void enc_up_cb(void *param)
{
    (void)param;

    static uint8_t trigger_cnt = 0;

    if (trigger_cnt++ < 1)
    {
        return;
    }

    trigger_cnt = 0;

    if (UI_Flash.key_beep_enabled)
    {
        MicroBuzzer_SetAction(MgrBuzzer_buz0, 100, 0, 1);
    }
    UserApp.event.enc_left = 1;
}

static void enc_down_cb(void *param)
{
    (void)param;
    static uint8_t trigger_cnt = 0;

    if (trigger_cnt++ < 1)
    {
        return;
    }

    trigger_cnt = 0;
    if (UI_Flash.key_beep_enabled)
    {
        MicroBuzzer_SetAction(MgrBuzzer_buz0, 100, 0, 1);
    }

    UserApp.event.enc_right = 1;
}

void MgrEncoder_Init(void)
{
    MicroEncoder_Conf_t enc_conf = {
        .debounce = 1,
        .timeout = 10,
        .switch_time = 100,
        .down_cb = enc_down_cb,
        .down_param = NULL,
        .up_cb = enc_up_cb,
        .up_param = NULL};

    MicroEncoder_Init(&MgrEncoder_Enc0, &enc_conf);
}

void MgrEncoder_TickHandler(void)
{
    MicroEncoder_TickHandler(MgrEncoder_Enc0);
}

void MgrEncoder_TimerHandler(void)
{
    MicroEncoder_TimerHandler(MgrEncoder_Enc0);
}
