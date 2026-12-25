#include "MgrFilter.h"
#include "Bsp.h"
#include "UserApp.h"
#include "Middleware_utils.h"

MicroAVG_Handle_t Mgr_BatVol = NULL;
MicroAVG_Handle_t Mgr_PcbTemp = NULL;

void MgrFilter_Init(void)
{
    MicroAVG_Conf_t avg_conf = {
        .depth = 40,
    };

    MicroAVG_Init(&Mgr_BatVol, &avg_conf);
		
		avg_conf.depth = 20;
		
		MicroAVG_Init(&Mgr_PcbTemp, &avg_conf);
}

void MgrFilter_TimerHandler(void)
{
    MIDDLEWARE_TIMER_MS_CHECK(10);

   MicroAVG_Update(Mgr_PcbTemp, Bsp_Adc_GetConvData(0, 0));
   MicroAVG_Update(Mgr_BatVol, Bsp_Adc_GetConvData(0, 1));

   UserApp.sensor.pcb_temp.adc = MicroAVG_GetResult(Mgr_PcbTemp);
   UserApp.sensor.bat_vol.adc = MicroAVG_GetResult(Mgr_BatVol);
	
    // UserApp.sensor.pcb_temp.adc = Bsp_Adc_GetConvData(0, 0);
    // UserApp.sensor.bat_vol.adc = Bsp_Adc_GetConvData(0, 1);

    MicroOS_TriggerEvent(OSAL_EVENT_ADC);
}
