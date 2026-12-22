#include <SDL.h>
#include <stdio.h>
#include <time.h>

#include "u8g2.h"
#include "app/UI_Interface.h"
#include "platform/pc/pc_input.h"

int main(void)
{
    static u8g2_t u8g2;
    int running = 1;

    /* SDL_MAIN_HANDLED requires this before the official driver calls SDL_Init(). */
    SDL_SetMainReady();

    /* Official U8g2 SDL virtual display: 128x64, full framebuffer. */
    u8g2_SetupBuffer_SDL_128x64(&u8g2, &u8g2_cb_r0);

    UI_In.weekday = 1;
    UI_In.rtc_year = 2026; UI_In.rtc_month = 12; UI_In.rtc_day = 20;
    UI_In.ntc_temperature = 23.5f;
    UI_In.battery_voltage = 3.92f;
    UI_In.battery_percent = 100;
    UI_In.battery_charging = 1; UI_In.battery_full = 0;
    UI_In.software_version = "0.1"; UI_In.hardware_version = "1.0";
    UI_App_Init(&u8g2);
    uint32_t last_tick = SDL_GetTicks();

    while (running)
    {
        UI_Event event;

        while (PC_Input_Poll(&event))
        {
            if (event == UI_EVENT_QUIT)
            {
                running = 0;
                break;
            }

            if(event==UI_EVENT_ROTATE_CCW)UI_In.encoder_left=1;
            else if(event==UI_EVENT_ROTATE_CW)UI_In.encoder_right=1;
            else if(event==UI_EVENT_PRESS_SHORT)UI_In.middle_key=1;
            else if(event==UI_EVENT_PRESS_LONG)UI_In.middle_key=2;
            else if(event==UI_EVENT_SHAKE)UI_In.vibration=1;
            else if(event==UI_EVENT_LAP){UI_In.encoder_right=1;UI_In.middle_key=1;}
        }

        if (!running)
            break;

        uint32_t now = SDL_GetTicks();
        while((uint32_t)(now-last_tick) > 0u) { UI_Tick_1ms_ISR(); last_tick++; }
        time_t pc_now = time(NULL);
        struct tm *pc_tm = localtime(&pc_now);
        if(pc_tm){UI_In.rtc_year=(uint16_t)(pc_tm->tm_year+1900);UI_In.rtc_month=(uint8_t)(pc_tm->tm_mon+1);UI_In.rtc_day=(uint8_t)pc_tm->tm_mday;UI_In.rtc_hour=(uint8_t)pc_tm->tm_hour;UI_In.rtc_minute=(uint8_t)pc_tm->tm_min;UI_In.rtc_second=(uint8_t)pc_tm->tm_sec;UI_In.weekday=(uint8_t)pc_tm->tm_wday+1;}
        UI_App_Task();

        SDL_Delay(10);
    }

    UI_App_Exit();
    return 0;
}
