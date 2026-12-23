#ifndef MICROKEY_H
#define MICROKEY_H

/**
 * @file Microkey.h
 * @author https://github.com/xfp23
 * @brief Micro series Microkey button event dispatch driver model
 * @version 0.1
 * @date 2026-07-03
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#include "Microkey_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief Initialize a button object
 * 
 * @param obj Button object
 * @param conf Button configuration
 * @return Microkey_Status_t Operation status
 */
#if MICROKEY_USE_MEM
extern Microkey_Status_t Microkey_Init(Microkey_Handle_t *Handle, Microkey_Conf_t *conf);
#else
extern Microkey_Status_t Microkey_Init(Microkey_obj_t *obj, Microkey_Conf_t *conf);
#endif

/**
 * @brief Feed a "pressed" sample into the button state machine.
 *        Call this every scan cycle while the GPIO reads "pressed".
 * 
 * @param obj Button object
 * @return Microkey_Status_t Operation status
 */
#if MICROKEY_USE_MEM
extern Microkey_Status_t Microkey_Set(Microkey_Handle_t Handle);
#else
extern Microkey_Status_t Microkey_Set(Microkey_obj_t *obj);
#endif

/**
 * @brief Feed a "released" sample into the button state machine.
 *        Call this every scan cycle while the GPIO reads "released".
 * 
 * @param obj Button object
 * @return Microkey_Status_t Operation status
 */
#if MICROKEY_USE_MEM
extern Microkey_Status_t Microkey_Clear(Microkey_Handle_t Handle);
#else
extern Microkey_Status_t Microkey_Clear(Microkey_obj_t *obj);
#endif

/**
 * @brief Timer-driven tick handler, must be called periodically (e.g. every 1ms)
 * 
 * @param obj Button object
 * @return Microkey_Status_t Operation status
 */
#if MICROKEY_USE_MEM
extern Microkey_Status_t Microkey_Timerhandler(Microkey_Handle_t Handle);
#else
extern Microkey_Status_t Microkey_Timerhandler(Microkey_obj_t *obj);
#endif

/**
 * @brief Get and consume the latched touch result (short/long press).
 *        Calling this resets the button back toward IDLE.
 * 
 * @param obj Button object
 * @return Microkey_TouchSta_t Touch type result
 */
#if MICROKEY_USE_MEM
extern Microkey_TouchSta_t Microkey_GetKeyTouchSta(Microkey_Handle_t Handle);
#else
extern Microkey_TouchSta_t Microkey_GetKeyTouchSta(Microkey_obj_t *obj);
#endif

/**
 * @brief Get key object is busy
 *
 * @param obj button object
 * @return true busy
 * @return false idle
 */
#if MICROKEY_USE_MEM
extern bool Microkey_IsBusy(Microkey_Handle_t Handle);
#else
extern bool Microkey_IsBusy(Microkey_obj_t *obj);
#endif

/**
 * @brief Reset object all state
 *
 * @param obj button object
 */
#if MICROKEY_USE_MEM
extern void Microkey_Reset(Microkey_Handle_t Handle);
#else
extern void Microkey_Reset(Microkey_obj_t *obj);
#endif


/**
 * @brief tickHandler
 * 
 * @param obj 
 */
#if MICROKEY_USE_MEM
extern void Microkey_Tickhandler(Microkey_Handle_t Handle);
#else
extern void Microkey_Tickhandler(Microkey_obj_t *obj);
#endif

#ifdef __cplusplus
}
#endif

#endif
