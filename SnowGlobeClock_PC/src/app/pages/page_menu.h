#ifndef PAGE_MENU_H
#define PAGE_MENU_H

#include "u8g2.h"
#include "app/input_event.h"

void Page_Menu_Init(void);
void Page_Menu_Event(InputEvent_t event);
void Page_Menu_Draw(u8g2_t *u8g2);

#endif
