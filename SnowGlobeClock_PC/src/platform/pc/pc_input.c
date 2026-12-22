#include <SDL.h>
#include "platform/pc/pc_input.h"

int PC_Input_Poll(UI_Event *event)
{
    SDL_Event e;
    if(event==0) return 0;
    *event=UI_EVENT_NONE;
    while(SDL_PollEvent(&e)){
        if(e.type==SDL_QUIT){*event=UI_EVENT_QUIT;return 1;}
        if(e.type!=SDL_KEYDOWN||e.key.repeat) continue;
        switch(e.key.keysym.sym){
            case SDLK_LEFT:case SDLK_UP:*event=UI_EVENT_ROTATE_CCW;return 1;
            case SDLK_RIGHT:case SDLK_DOWN:*event=UI_EVENT_ROTATE_CW;return 1;
            case SDLK_RETURN:case SDLK_KP_ENTER:*event=UI_EVENT_PRESS_SHORT;return 1;
            case SDLK_ESCAPE:*event=UI_EVENT_PRESS_LONG;return 1;
            case SDLK_SPACE:*event=UI_EVENT_SHAKE;return 1;
            case SDLK_l:*event=UI_EVENT_LAP;return 1;
            case SDLK_q:*event=UI_EVENT_QUIT;return 1;
            default:break;
        }
    }
    return 0;
}
