#ifndef OSAL_OSTIMER_H
#define OSAL_OSTIMER_H

#ifdef __cplusplus
extern "C"
{
#endif

enum {
    OSAL_OSTIMER_SYSTICK,
};

extern void OSAL_OSTimer_SysTick(void *args);

#ifdef __cplusplus
}
#endif

#endif
