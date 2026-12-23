#include "MgrEncoder.h"

MicroEncoder_Handle_t Encoder = NULL;

void MgrEncoder_Init(void)
{
    MicroEncoder_Conf_t enc_conf = {
        .debounce = 50,
        .down_cb = NULL,
        .down_param = NULL,
        .up_cb = NULL,
        .up_param = NULL
    };

    MicroEncoder_Init(&Encoder,&enc_conf);
}

void MgrEncoder_TickHandler(void)
{
    MicroEncoder_TickHandler(Encoder);
}

void MgrEncoder_TimerHandler(void)
{
    MicroEncoder_TimerHandler(Encoder);

}
