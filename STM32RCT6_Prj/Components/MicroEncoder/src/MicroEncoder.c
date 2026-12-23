#include "MicroEncoder.h"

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

MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    Handle->up_count   = 0;
    Handle->down_count = 0;
    Handle->idle_tick  = 0;
    Handle->up_done    = Handle->up_event;
    Handle->down_done  = Handle->down_event;

    return MICROENCODER_OK;
}

MicroEncoder_Status_t MicroEncoder_SetUp(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    Handle->down_count = 0;
    Handle->idle_tick  = Handle->conf.timeout;

    if (++Handle->up_count >= Handle->conf.debounce)
    {
        Handle->up_count = 0;
        Handle->up_event++;
    }

    return MICROENCODER_OK;
}

MicroEncoder_Status_t MicroEncoder_SetDown(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL)
    {
        return MICROENCODER_INVALID_PARAM;
    }

    Handle->up_count  = 0;
    Handle->idle_tick = Handle->conf.timeout;

    if (++Handle->down_count >= Handle->conf.debounce)
    {
        Handle->down_count = 0;
        Handle->down_event++;
    }

    return MICROENCODER_OK;
}

void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL || Handle->conf.timeout == 0)
    {
        return;
    }

    if (Handle->idle_tick > 0 && --Handle->idle_tick == 0)
    {
        Handle->up_count   = 0;
        Handle->down_count = 0;
    }
}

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