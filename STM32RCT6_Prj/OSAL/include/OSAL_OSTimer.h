#ifndef OSAL_OSTIMER_H
#define OSAL_OSTIMER_H

#ifdef __cplusplus
extern "C"
{
#endif

enum {
    OSAL_OSTIMER_SYSTICK,
    OSAL_OSTIMER_MIDDLE,
};

extern void OSAL_OSTimer_SysTick(void *args);

extern void OSAL_OSTimer_MiddleTick(void *args);

#ifdef __cplusplus
}
#endif

#endif
