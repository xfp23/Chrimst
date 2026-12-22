/**
 * @file MicroBuzzer.h
 * @author xfp23
 * @brief 
 * @version 0.1
 * @date 2026-12-23
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef MICROBUZZER_H
#define MICROBUZZER_H

#include "MicroBuzzer_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 初始化
 * USE_MEM=1: 内部分配对象, Handle 传指针的地址, 初始值必须为 NULL
 * USE_MEM=0: 用户提供静态对象, Handle 指向该对象
 */
#if MICROBUZZER_USE_MEM
extern MicroBuzzer_Status_t MicroBuzzer_Init(MicroBuzzer_Handle_t *Handle, MicroBuzzer_Conf_t *conf);
#else
extern MicroBuzzer_Status_t MicroBuzzer_Init(MicroBuzzer_Obj_t *Obj, MicroBuzzer_Conf_t *conf);
#endif

/**
 * @brief 设置并启动一次响铃动作
 * @param start_tick 每次响的时长 (tick), 必须 > 0
 * @param stop_tick  每次间隔的时长 (tick), 可为 0
 * @param count      响几下, 0 = 无限循环直到 Stop
 * @return BUSY: 上一个动作还没结束, 需先 Stop
 */
extern MicroBuzzer_Status_t MicroBuzzer_SetAction(MicroBuzzer_Handle_t Handle,
                                                    uint32_t start_tick,
                                                    uint32_t stop_tick,
                                                    uint32_t count);

/**
 * @brief 
 * 
 * @param Handle 
 * @return MicroBuzzer_Status_t 
 */
extern MicroBuzzer_Status_t MicroBuzzer_Stop(MicroBuzzer_Handle_t Handle);

/**
 * @brief 
 * 
 * @param Handle 
 * @return true 
 * @return false 
 */
extern bool MicroBuzzer_IsBusy(MicroBuzzer_Handle_t Handle);

/**
 * @brief 
 * 
 * @param Handle 
 */
extern void MicroBuzzer_TickHandler(MicroBuzzer_Handle_t Handle);

/**
 * @brief 
 * 
 * @param Handle 
 */
extern void MicroBuzzer_TimerHandler(MicroBuzzer_Handle_t Handle);

#ifdef __cplusplus
}
#endif

#endif