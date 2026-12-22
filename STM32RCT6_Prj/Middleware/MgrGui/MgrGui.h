#ifndef MGR_GUI_H
#define MGR_GUI_H

#include "stdint.h"
#include "UI_Interface.h"
#include "u8g2.h"
#include "oled.h"
#include "u8x8.h"

void MgrGui_Init(void);
void MgrGui_Task(void);
void MgrGui_SetEncoderEvents(uint8_t left, uint8_t right, uint8_t short_press);
void MgrGui_Termination(void);

#endif
