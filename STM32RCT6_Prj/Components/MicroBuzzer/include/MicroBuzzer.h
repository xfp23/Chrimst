/**
 * @file MicroBuzzer.h
 * @author xfp23
 * @brief Buzzer driver supporting beep patterns with configurable on/off durations and repeat count.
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

#if MICROBUZZER_USE_MEM
/**
 * @brief Initialize a buzzer instance (dynamic allocation).
 *
 * The buzzer is switched off by calling the configured stop callback
 * during initialization.
 *
 * @param Handle Pointer to the handle. The handle must be NULL before the call.
 * @param conf   Pointer to the configuration. Its content is copied.
 * @return MICROBUZZER_OK            Success.
 * @return MICROBUZZER_INVALID_PARAM Handle or conf is NULL.
 * @return MICROBUZZER_ERR           The handle has already been initialized.
 * @return MICROBUZZER_MEMFULL       Memory allocation failed.
 */
extern MicroBuzzer_Status_t MicroBuzzer_Init(MicroBuzzer_Handle_t *Handle, MicroBuzzer_Conf_t *conf);
#else
/**
 * @brief Initialize a buzzer instance (user-provided static object).
 *
 * The buzzer is switched off by calling the configured stop callback
 * during initialization.
 *
 * @param Obj  Pointer to the buzzer object. It is cleared during initialization.
 * @param conf Pointer to the configuration. Its content is copied.
 * @return MICROBUZZER_OK            Success.
 * @return MICROBUZZER_INVALID_PARAM Obj or conf is NULL.
 */
extern MicroBuzzer_Status_t MicroBuzzer_Init(MicroBuzzer_Obj_t *Obj, MicroBuzzer_Conf_t *conf);
#endif

/**
 * @brief Set and start a beep pattern.
 *
 * The pattern is executed by MicroBuzzer_TimerHandler(). Durations are
 * expressed in ticks of MicroBuzzer_TickHandler().
 *
 * @param Handle     Buzzer handle.
 * @param start_tick Duration of each beep in ticks. Must be greater than 0.
 * @param stop_tick  Interval between beeps in ticks. May be 0.
 * @param count      Number of beeps. Must be greater than 0, or
 *                   MICROBUZZER_FOREVER (-1) to repeat until MicroBuzzer_Stop() is called.
 * @return MICROBUZZER_OK            Success.
 * @return MICROBUZZER_INVALID_PARAM Handle is NULL, start_tick is 0, or count is 0 / less than -1.
 * @return MICROBUZZER_BUSY          A previous pattern is still running. Call MicroBuzzer_Stop() first.
 */
extern MicroBuzzer_Status_t MicroBuzzer_SetAction(MicroBuzzer_Handle_t Handle, uint32_t start_tick, uint32_t stop_tick, int32_t count);

/**
 * @brief Stop the current pattern and switch the buzzer off.
 *
 * The stop callback is always invoked, regardless of the current state.
 *
 * @param Handle Buzzer handle.
 * @return MICROBUZZER_OK            Success.
 * @return MICROBUZZER_INVALID_PARAM Handle is NULL.
 */
extern MicroBuzzer_Status_t MicroBuzzer_Stop(MicroBuzzer_Handle_t Handle);

/**
 * @brief Query whether a pattern is currently running.
 *
 * @param Handle Buzzer handle.
 * @return true  A pattern is running.
 * @return false Idle, or Handle is NULL.
 */
extern bool MicroBuzzer_IsBusy(MicroBuzzer_Handle_t Handle);

/**
 * @brief Periodic tick handler.
 *
 * Call this from a fixed-period timer interrupt (e.g. 1 ms). It only
 * decrements the internal countdown.
 *
 * @param Handle Buzzer handle.
 */
extern void MicroBuzzer_TickHandler(MicroBuzzer_Handle_t Handle);

/**
 * @brief Buzzer state machine handler.
 *
 * Call this periodically from the main loop or a task. The call interval
 * determines the timing accuracy of the pattern.
 *
 * @param Handle Buzzer handle.
 */
extern void MicroBuzzer_TimerHandler(MicroBuzzer_Handle_t Handle);

#ifdef __cplusplus
}
#endif

#endif
