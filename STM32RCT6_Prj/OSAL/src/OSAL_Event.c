#include "OSAL_Event.h"
#include "main.h"
#include "UserApp.h"

void OSAL_Event_Adc(void *param)
{
    UserApp_Sensor_t *p = (UserApp_Sensor_t *)(param);

    p->bat_vol.value = ((float)p->bat_vol.adc / 4095.0f * 3.3) * 2;

    Ntc_CalTempture(&MgrNtc_PcbTemp, p->pcb_temp.adc, &p->pcb_temp.value);

    p->charge_full = !(CHARGESTANDBY_READ());
    p->charge_sta = !(CHARGING_READ());

    p->bat_percen = (p->bat_vol.value / 4.2) * 100;
}

void OSAL_Event_Sleep(void *param)
{
    (void)(param);

    UserApp_Termination();

    // 关闭底层的东西，然后进入休眠啥的
}

void OSAL_Event_ChangeFlash(void *param)
{
    (void)param;

    Bsp_Flash_WriteDflash(0, (const uint8_t *)&UI_Flash, sizeof(UI_FlashParams));
}
