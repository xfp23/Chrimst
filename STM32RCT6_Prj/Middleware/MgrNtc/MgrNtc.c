#include "MgrNtc.h"

Ntc_Obj_t MgrNtc_PcbTemp = {0};

void MgrNtc_Init(void)
{
    Ntc_Conf_t Pcb_conf = {
        .adcMax = 4095,
        .Vref = 3.3f,
        .R25 = 100000,
        .R_fixed = 100000,
				.Bvalue = 4150,
    };
    Ntc_Init(&MgrNtc_PcbTemp,&Pcb_conf);
    
}
