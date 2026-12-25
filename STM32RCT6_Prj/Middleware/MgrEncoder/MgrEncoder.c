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
        MicroBuzzer_SetAction(MgrBuzzer_buz0, 50, 0, 1);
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
        MicroBuzzer_SetAction(MgrBuzzer_buz0, 50, 0, 1);
    }
    UserApp.event.enc_right = 1;
}

static uint8_t enc_read_ab(void *param)
{
    (void)param;

    return HAL_GPIO_ReadPin(ENCODER_A_GPIO_Port, ENCODER_A_Pin) << 1 | HAL_GPIO_ReadPin(ENCODER_B_GPIO_Port, ENCODER_B_Pin);
}

void MgrEncoder_Init(void)
{
    MicroEncoder_Conf_t enc_conf = {
        .read_cb = enc_read_ab,
        .read_param = NULL,
        .steps = 4,
        .reverse = true,
        .up_cb = enc_up_cb,
        .down_cb = enc_down_cb,
        .up_param = NULL,
        .down_param = NULL,
    };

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
