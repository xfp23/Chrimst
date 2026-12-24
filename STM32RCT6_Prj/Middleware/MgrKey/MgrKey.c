#include "MgrKey.h"
#include "UserApp.h"
#include "MgrBuzzer.h"

Microkey_Handle_t MgrKey_Encmid = NULL;

static void encs_short_cb(void)
{
    if(UI_Flash.key_beep_enabled)
    {
        MicroBuzzer_SetAction(MgrBuzzer_buz0,150,0,1);
    }

}

static void encs_long_cb(void)
{
    if(UI_Flash.key_beep_enabled)
    {
        MicroBuzzer_SetAction(MgrBuzzer_buz0,300,0,1);
    }

}

void MgrKey_Init(void)
{

    Microkey_Conf_t encm_conf = {
        .deboun_tick = 50,
        .freq_hz = 1000,
        .hold_long_tick = 500,
        .hold_short_tick = 100,
        .short_callback = encs_short_cb,
        .long_callback = encs_long_cb,
    };
    Microkey_Init(&MgrKey_Encmid, &encm_conf);
}

void MgrKey_TimerHandler(void)
{
    if(ENCODER_S_READ() == ON)
    {
        Microkey_Clear(MgrKey_Encmid);
    } else {
        Microkey_Set(MgrKey_Encmid);
    }

    Microkey_Timerhandler(MgrKey_Encmid);
}

void MgrKey_TickHandler(void)
{
    Microkey_Tickhandler(MgrKey_Encmid);
}
