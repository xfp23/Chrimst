/**
 * @file MicroEncoder.h
 * @author xfp23
 * @brief Rotary encoder event debouncing and dispatching module.
 * @version 0.1
 * @date 2026-12-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#ifndef MICROENCODER_H
#define MICROENCODER_H

#include "MicroEncoder_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

#if MICROENCODER_USE_MEM
/**
 * @brief Initialize an encoder instance (dynamic allocation).
 *
 * @param Handle Pointer to the handle. The handle must be NULL before the call.
 * @param conf   Pointer to the configuration. Its content is copied.
 * @return MICROENCODER_OK            Success.
 * @return MICROENCODER_INVALID_PARAM Handle or conf is NULL.
 * @return MICROENCODER_ERR           The handle has already been initialized.
 * @return MICROENCODER_MEMFULL       Memory allocation failed.
 */
extern MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Handle_t *Handle, MicroEncoder_Conf_t *conf);
#else
/**
 * @brief Initialize an encoder instance (user-provided static object).
 *
 * @param Obj  Pointer to the encoder object. It is cleared during initialization.
 * @param conf Pointer to the configuration. Its content is copied.
 * @return MICROENCODER_OK            Success.
 * @return MICROENCODER_INVALID_PARAM Obj or conf is NULL.
 */
extern MicroEncoder_Status_t MicroEncoder_Init(MicroEncoder_Obj_t *Obj, MicroEncoder_Conf_t *conf);
#endif

/**
 * @brief Report one forward-rotation step.
 *
 * Call this from the A/B phase decoding routine (may be called from an ISR).
 * A step is confirmed after @ref MicroEncoder_Conf_t::debounce consecutive
 * calls in the same direction.
 *
 * @param Handle Encoder handle.
 * @return MICROENCODER_OK            Success.
 * @return MICROENCODER_INVALID_PARAM Handle is NULL.
 */
extern MicroEncoder_Status_t MicroEncoder_SetUp(MicroEncoder_Handle_t Handle);

/**
 * @brief Report one reverse-rotation step.
 *
 * Call this from the A/B phase decoding routine (may be called from an ISR).
 * A step is confirmed after @ref MicroEncoder_Conf_t::debounce consecutive
 * calls in the same direction.
 *
 * @param Handle Encoder handle.
 * @return MICROENCODER_OK            Success.
 * @return MICROENCODER_INVALID_PARAM Handle is NULL.
 */
extern MicroEncoder_Status_t MicroEncoder_SetDown(MicroEncoder_Handle_t Handle);

/**
 * @brief Reset all debounce counters and discard pending events.
 *
 * @param Handle Encoder handle.
 * @return MICROENCODER_OK            Success.
 * @return MICROENCODER_INVALID_PARAM Handle is NULL.
 */
extern MicroEncoder_Status_t MicroEncoder_Reset(MicroEncoder_Handle_t Handle);

/**
 * @brief Periodic tick handler.
 *
 * Call this from a fixed-period timer interrupt (e.g. 1 ms). It drives the
 * idle timeout that clears incomplete debounce counts. It can be omitted
 * when MicroEncoder_Conf_t::timeout is 0.
 *
 * @param Handle Encoder handle.
 */
extern void MicroEncoder_TickHandler(MicroEncoder_Handle_t Handle);

/**
 * @brief Event dispatch handler.
 *
 * Call this periodically from the main loop or a task. Each call processes
 * at most one pending event and invokes the corresponding callback, so the
 * execution time of a single call is bounded.
 *
 * @param Handle Encoder handle.
 */
extern void MicroEncoder_TimerHandler(MicroEncoder_Handle_t Handle);

#ifdef __cplusplus
}
#endif

#endif
