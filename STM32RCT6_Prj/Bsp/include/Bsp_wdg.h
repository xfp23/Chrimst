#ifndef BSP_WDG_H
#define BSP_WDG_H

#include "Bsp_conf.h"

#if BSP_WDG_ENABLE
#include "stdint.h"
#include "iwdg.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern void Bsp_Wdg_Init(void);

extern void Bsp_Wdg_Feed(void);

#ifdef __cplusplus
}
#endif

#endif

#endif
