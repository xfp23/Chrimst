/**
 * @file MicroBuzzer.c
 * @author xfp23
 * @brief 
 * @version 0.1
 * @date 2026-12-23
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#include "MicroBuzzer.h"

static void prv_Hw(MicroBuzzer_Handle_t h, bool on)
{
    if (on)
    {
        if (h->conf.start != NULL)
            h->conf.start(h->conf.start_param);
    }
    else
    {
        if (h->conf.stop != NULL)
            h->conf.stop(h->conf.stop_param);
    }
}

static void prv_Reset(MicroBuzzer_Handle_t h)
{
    h->run_tick = 0;
    h->run.start_tick = 0;
    h->run.stop_tick = 0;
    h->run.count = 0;
    h->run.done = 0;
    h->run.active = false;
    h->step = MICROBUZZER_STEP_IDLE;
}

#if MICROBUZZER_USE_MEM
MicroBuzzer_Status_t MicroBuzzer_Init(MicroBuzzer_Handle_t *Handle, MicroBuzzer_Conf_t *conf)
{
    if (Handle == NULL || conf == NULL)
    {
        return MICROBUZZER_INVALID_PARAM;
    }

    if (*Handle != NULL)
    {
        return MICROBUZZER_ERR; /* 已经初始化过 */
    }

    *Handle = (MicroBuzzer_Handle_t)MicroMem_Alloc(1, sizeof(MicroBuzzer_Obj_t));
    if (*Handle == NULL)
    {
        return MICROBUZZER_MEMFULL;
    }

    memset(*Handle, 0, sizeof(MicroBuzzer_Obj_t));
    (*Handle)->conf = *conf;
    prv_Reset(*Handle);
    prv_Hw(*Handle, false); /* 确保上电是关的 */

    return MICROBUZZER_OK;
}
#else
MicroBuzzer_Status_t MicroBuzzer_Init(MicroBuzzer_Obj_t *Obj, MicroBuzzer_Conf_t *conf)
{
    if (Obj == NULL || conf == NULL)
    {
        return MICROBUZZER_INVALID_PARAM;
    }

    memset(Obj, 0, sizeof(MicroBuzzer_Obj_t));
    Obj->conf = *conf;
    prv_Reset(Obj);
    prv_Hw(Obj, false);

    return MICROBUZZER_OK;
}
#endif

MicroBuzzer_Status_t MicroBuzzer_SetAction(MicroBuzzer_Handle_t Handle, uint32_t start_tick, uint32_t stop_tick, uint32_t count)
{
    if (Handle == NULL || start_tick == 0)
    {
        return MICROBUZZER_INVALID_PARAM;
    }

    if (Handle->run.active)
    {
        return MICROBUZZER_BUSY;
    }

    Handle->run.start_tick = start_tick;
    Handle->run.stop_tick = stop_tick;
    Handle->run.count = count;
    Handle->run.done = 0;
    Handle->step = MICROBUZZER_STEP_START;
    Handle->run.active = true; /* 最后置位, 状态机才会开始 */

    return MICROBUZZER_OK;
}

MicroBuzzer_Status_t MicroBuzzer_Stop(MicroBuzzer_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROBUZZER_INVALID_PARAM;
    }

    Handle->run.active = false;
    prv_Reset(Handle);
    prv_Hw(Handle, false); /* 不管当前在不在响, 都确保关闭 */

    return MICROBUZZER_OK;
}

bool MicroBuzzer_IsBusy(MicroBuzzer_Handle_t Handle)
{
    return (Handle != NULL) && Handle->run.active;
}

/* 硬件定时器中断里调用: 只递减 */
void MicroBuzzer_TickHandler(MicroBuzzer_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return;
    }

    if (Handle->run_tick > 0)
    {
        Handle->run_tick--;
    }
}

/* 主循环里调用: 状态机 */
void MicroBuzzer_TimerHandler(MicroBuzzer_Handle_t Handle)
{
    if (Handle == NULL || !Handle->run.active)
    {
        return;
    }

    switch (Handle->step)
    {
    case MICROBUZZER_STEP_START: /* 开始响 */
        prv_Hw(Handle, true);
        Handle->run_tick = Handle->run.start_tick;
        Handle->step = MICROBUZZER_STEP_ON;
        break;

    case MICROBUZZER_STEP_ON: /* 响的时间到了? */
        if (Handle->run_tick != 0)
        {
            break;
        }

        prv_Hw(Handle, false);
        Handle->run.done++;

        if (Handle->run.count != 0 && Handle->run.done >= Handle->run.count)
        {
            prv_Reset(Handle); /* 响满了, 结束, 不再等间隔 */
            break;
        }

        if (Handle->run.stop_tick == 0)
        {
            Handle->step = MICROBUZZER_STEP_START; /* 无间隔, 直接下一声 */
        }
        else
        {
            Handle->run_tick = Handle->run.stop_tick;
            Handle->step = MICROBUZZER_STEP_OFF;
        }
        break;

    case MICROBUZZER_STEP_OFF: /* 间隔时间到了? */
        if (Handle->run_tick == 0)
        {
            Handle->step = MICROBUZZER_STEP_START;
        }
        break;

    default:
        prv_Reset(Handle);
        break;
    }
}
