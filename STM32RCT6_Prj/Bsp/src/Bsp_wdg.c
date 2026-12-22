#include "Bsp_wdg.h"

#if BSP_WDG_ENABLE

void Bsp_Wdg_Init(void)
{

}


void Bsp_Wdg_Feed(void)
{
	HAL_IWDG_Refresh(&hiwdg);
}
#endif

