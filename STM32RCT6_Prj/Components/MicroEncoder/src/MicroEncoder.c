#include "MicroEncoder.h"

static void prv_OnPulse(MicroEncoder_Handle_t Handle, MicroEncoder_Dir_t dir)
{
    uint8_t up = (dir == MICROENCODER_DIR_UP);

    if (Handle->lock_tick > 0)
    {
        Handle->lock_tick = Handle->conf.switch_time;   /* 还在转, 重新计时 */
        if (Handle->dir != dir)
        {
            return;                                     /* 反方向, 丢弃 */
        }
    }

    Handle->idle_tick = Handle->conf.timeout;

    if (up) Handle->down_count = 0;
    else    Handle->up_count   = 0;

    if ((up ? ++Handle->up_count : ++Handle->down_count) >= Handle->conf.debounce)
    {
        if (up) { Handle->up_count = 0;   Handle->up_event++;   }
        else    { Handle->down_count = 0; Handle->down_event++; }

        Handle->dir       = dir;                        /* 锁定方向 */
        Handle->lock_tick = Handle->conf.switch_time;
    }
}

MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    Handle->up_count   = 0;
    Handle->down_count = 0;
    Handle->idle_tick  = 0;
    Handle->lock_tick  = 0;
    Handle->up_done    = Handle->up_event;
    Handle->down_done  = Handle->down_event;

    return MICROENCODER_OK;
}

void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return;
    }

    if (Handle->lock_tick > 0)
    {
        Handle->lock_tick--;                            /* 减到 0 即解锁 */
    }

    if (Handle->idle_tick > 0 && --Handle->idle_tick == 0)
    {
        Handle->up_count   = 0;
        Handle->down_count = 0;
    }
}

#if MICROENCODER_USE_MEM
MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Handle_t *Handle, MicroEncoder_Conf_t *conf)
{
    if (Handle == NULL || conf == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    if (*Handle != NULL)
    {
        return MICROENCODER_ERR;
    }

    *Handle = (MicroEncoder_Handle_t)MicroMem_Alloc(1, sizeof(MicroEncoder_Obj_t));
    if (*Handle == NULL)
    {
        return MICROENCODER_MEMFULL;
    }

    memset(*Handle, 0, sizeof(MicroEncoder_Obj_t));
    (*Handle)->conf = *conf;

    return MICROENCODER_OK;
}
#else
MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Obj_t *Obj, MicroEncoder_Conf_t *conf)
{
    if (Obj == NULL || conf == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    memset(Obj, 0, sizeof(MicroEncoder_Obj_t));
    Obj->conf = *conf;

    return MICROENCODER_OK;
}
#endif

//MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle)
//{
//    if (Handle == NULL)
//    {
//        return MICROENCODER_INVALID_PARAM;
//    }

//    Handle->up_count   = 0;
//    Handle->down_count = 0;
//    Handle->idle_tick  = 0;
//    Handle->up_done    = Handle->up_event;
//    Handle->down_done  = Handle->down_event;

//    return MICROENCODER_OK;
//}

MicroEncoder_Status_t MicroEncoder_SetUp(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    prv_OnPulse(Handle, MICROENCODER_DIR_UP);
    return MICROENCODER_OK;
}

MicroEncoder_Status_t MicroEncoder_SetDown(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    prv_OnPulse(Handle, MICROENCODER_DIR_DOWN);
    return MICROENCODER_OK;
}

//void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle)
//{
//    if (Handle == NULL || Handle->conf.timeout == 0)
//    {
//        return;
//    }

//    if (Handle->idle_tick > 0 && --Handle->idle_tick == 0)
//    {
//        Handle->up_count   = 0;
//        Handle->down_count = 0;
//    }
//}

void MicroEncoder_TimerHandler(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return;
    }

    if (Handle->up_done != Handle->up_event)
    {
        Handle->up_done++;
        if (Handle->conf.up_cb != NULL)
        {
            Handle->conf.up_cb(Handle->conf.up_param);
        }
        return;
    }

    if (Handle->down_done != Handle->down_event)
    {
        Handle->down_done++;
        if (Handle->conf.down_cb != NULL)
        {
            Handle->conf.down_cb(Handle->conf.down_param);
        }
    }
}
