#include "MicroEncoder.h"

static const int8_t s_table[16] = {
     0, +1, -1,  0,
    -1,  0,  0, +1,
    +1,  0,  0, -1,
     0, -1, +1,  0
};

static bool conf_valid(const MicroEncoder_Conf_t *conf)
{
    return conf != NULL && conf->read_cb != NULL &&
           (conf->steps == 2 || conf->steps == 4);
}

static void obj_setup(MicroEncoder_Obj_t *obj, const MicroEncoder_Conf_t *conf)
{
    memset(obj, 0, sizeof(*obj));
    obj->conf = *conf;
    obj->last = conf->read_cb(conf->read_param) & 0x03u;
}

#if MICROENCODER_USE_MEM
MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Handle_t *Handle, const MicroEncoder_Conf_t *conf)
{
    if (Handle == NULL || !conf_valid(conf)) return MICROENCODER_INVALID_PARAM;
    if (*Handle != NULL) return MICROENCODER_ERR;

    MicroEncoder_Obj_t *obj = MicroMem_Alloc(1, sizeof(*obj));
    if (obj == NULL) return MICROENCODER_MEMFULL;

    obj_setup(obj, conf);
    *Handle = obj;      /* 初始化完再暴露给中断 */
    return MICROENCODER_OK;
}
#else
MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Obj_t *Obj, const MicroEncoder_Conf_t *conf)
{
    if (Obj == NULL || !conf_valid(conf)) return MICROENCODER_INVALID_PARAM;

    obj_setup(Obj, conf);
    return MICROENCODER_OK;
}
#endif

MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL) return MICROENCODER_INVALID_PARAM;

    Handle->done = Handle->pos;
    return MICROENCODER_OK;
}

void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL) return;

    uint8_t now = Handle->conf.read_cb(Handle->conf.read_param) & 0x03u;
    if (now == Handle->last) return;

    Handle->acc += s_table[(Handle->last << 2) | now];
    Handle->last = now;

    bool detent = (now == 3) || (Handle->conf.steps == 2 && now == 0);
    if (!detent) return;

    int8_t need = (Handle->conf.steps == 4) ? 3 : 1;
    int8_t dir = 0;
    if (Handle->acc >= need)       dir = 1;
    else if (Handle->acc <= -need) dir = -1;
    Handle->acc = 0;

    if (Handle->conf.reverse) dir = -dir;
    if (dir > 0)      Handle->pos++;
    else if (dir < 0) Handle->pos--;
}

void MicroEncoder_TimerHandler(MicroEncoder_Handle_t Handle)
{
    if (Handle == NULL) return;

    int32_t diff = (int32_t)(Handle->pos - Handle->done);

    if (diff > 0)
    {
        Handle->done++;
        if (Handle->conf.up_cb) Handle->conf.up_cb(Handle->conf.up_param);
    }
    else if (diff < 0)
    {
        Handle->done--;
        if (Handle->conf.down_cb) Handle->conf.down_cb(Handle->conf.down_param);
    }
}