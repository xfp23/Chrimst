#include "app/UI_Interface.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

typedef enum { CLOCK, MENU, TIMER, TIMER_RUN, TIMER_DONE, SW, XMAS, ALARM, ALARM_EDIT, ALARM_RING, STATUS, SETTINGS, SETTING_EDIT, ABOUT, RESET_CONFIRM, EDIT } Screen;
static Screen s=CLOCK, edit_return=MENU;
static int sel, sub, field, val, active, paused, alarm_on[3], alarm_h[3]={7,8,9}, alarm_m[3]={30,0,30};
static int timer_sec=300, sw_sec, timer_cs=30000, sw_cs;
static int laps[2], lap_count;
static uint32_t last_update_ms, cs_remainder;
static u8g2_t *display;
static char notification[24];
static uint32_t notification_until;
static int ringing;

static uint32_t snow_until;
UI_Input UI_In;
UI_Output UI_Out;
volatile uint32_t UI_TickMs;
volatile uint16_t UI_ScreenOffSeconds=30;
volatile uint8_t UI_KeyBeepEnabled=1, UI_ShakeSnowEnabled=1, UI_24HourMode=1, UI_TempOnClock=1, UI_ChimeEnabled=1;
#define INPUT_NONE UI_EVENT_NONE
#define INPUT_ROTATE_CW UI_EVENT_ROTATE_CW
#define INPUT_ROTATE_CCW UI_EVENT_ROTATE_CCW
#define INPUT_SHORT_PRESS UI_EVENT_PRESS_SHORT
#define INPUT_LONG_PRESS UI_EVENT_PRESS_LONG
#define INPUT_SHAKE UI_EVENT_SHAKE
#define INPUT_LAP UI_EVENT_LAP
static const char *menu[]={"Timer","Stopwatch","Xmas","Alarm","Status","Settings"};
static const char *settings[]={"Time & Date","Screen off","Key beep","Shake snow","24h mode","Temp on clock","Chime","Factory reset","About"};

static const char *choices[9][4]={{0},{"10 sec","30 sec","60 sec","Always"},{"Off","On",0,0},{"Off","On",0,0},{"12 hour","24 hour",0,0},{"Off","On",0,0},{"Off","On",0,0},{0},{0}};
static const int choice_count[9]={0,4,2,2,2,2,2,0,0};
static const char *presets[]={"5 min","10 min","15 min","20 min","30 min","50 min","Custom"};
static void draw_battery(u8g2_t*,int,int);
static void draw_bell(u8g2_t*,int,int);
static void draw_tree(u8g2_t*,int,int);
static void draw_menu_icon(u8g2_t*,int,int,int);
static void draw_snowflake(u8g2_t*,int,int);
static void draw_gear(u8g2_t*,int,int);
static void draw_alarm_clock(u8g2_t*,int,int);
static void text(u8g2_t*u,int x,int y,const char*t){u8g2_DrawStr(u,x,y,t);}
static void head(u8g2_t*u,const char*t){u8g2_SetFont(u,u8g2_font_6x10_tf);text(u,2,9,t);draw_battery(u,104,0);u8g2_DrawHLine(u,0,11,128);}
static void hint(u8g2_t*u,const char*t){(void)u;(void)t;}
static void list(u8g2_t*u,const char**items,int count,int top,int selected){for(int i=0;i<4&&top+i<count;i++){int y=23+i*10;if(top+i==selected){u8g2_DrawBox(u,0,y-7,128,9);u8g2_SetDrawColor(u,0);}text(u,3,y,items[top+i]);u8g2_SetDrawColor(u,1);}if(count>4){u8g2_DrawFrame(u,123,15,4,47);u8g2_DrawBox(u,124,16+(selected*40/count),2,8);}}
static void notify(const char*m){snprintf(notification,sizeof notification,"%s",m);notification_until=UI_TickMs+3000u;}
static void app_init(void){s=CLOCK;sel=sub=field=val=active=paused=0;timer_sec=300;timer_cs=30000;sw_sec=sw_cs=0;last_update_ms=cs_remainder=0;}
static void app_event(UI_Event e){if(e==INPUT_NONE)return;if(e==INPUT_SHAKE&&UI_ShakeSnowEnabled){snow_until=UI_TickMs+5000u;}if((s==TIMER_DONE||s==ALARM_RING)&&e!=INPUT_NONE){ringing=0;UI_Out.buzzer=UI_BEEP_SILENT;s=CLOCK;return;}if(e==INPUT_SHORT_PRESS&&ringing){ringing=0;UI_Out.buzzer=UI_BEEP_SILENT;notify("Alarm stopped");s=CLOCK;return;}
 if(s==CLOCK){if(e==INPUT_SHAKE)return;if(e==INPUT_ROTATE_CW||e==INPUT_ROTATE_CCW||e==INPUT_SHORT_PRESS){s=MENU;sel=0;}return;}
 if(s==MENU){if(e==INPUT_LONG_PRESS){s=CLOCK;return;}if(e==INPUT_ROTATE_CW)sel=(sel+1)%6;if(e==INPUT_ROTATE_CCW)sel=(sel+5)%6;if(e==INPUT_SHORT_PRESS){sub=0;switch(sel){case 0:s=TIMER;break;case 1:s=SW;break;case 2:s=XMAS;break;case 3:s=ALARM;break;case 4:s=STATUS;break;default:s=SETTINGS;sel=0;}}return;}
 if(s==SETTINGS){if(e==INPUT_LONG_PRESS){s=MENU;sel=5;return;}if(e==INPUT_ROTATE_CW)sel=(sel+1)%9;if(e==INPUT_ROTATE_CCW)sel=(sel+8)%9;if(e==INPUT_SHORT_PRESS){if(sel==0){s=SETTING_EDIT;field=0;val=0;}else if(sel==7){s=RESET_CONFIRM;val=0;}else if(sel==8)s=ABOUT;else{s=SETTING_EDIT;val=sel==1?(UI_ScreenOffSeconds==10?0:UI_ScreenOffSeconds==30?1:UI_ScreenOffSeconds==60?2:3):sel==2?UI_KeyBeepEnabled:sel==3?UI_ShakeSnowEnabled:sel==4?UI_24HourMode:sel==5?UI_TempOnClock:UI_ChimeEnabled;}}return;}
 if(s==SETTING_EDIT){int n=choice_count[sel];if(e==INPUT_LONG_PRESS){s=SETTINGS;return;}if(sel==0){if(e==INPUT_ROTATE_CW)val=(val+1)%60;if(e==INPUT_ROTATE_CCW)val=(val+59)%60;if(e==INPUT_SHORT_PRESS){field++;if(field>=6){UI_Out.rtc_changed=1;UI_Out.rtc_hour=(uint8_t)val;UI_Out.rtc_minute=UI_In.rtc_minute;UI_Out.rtc_second=UI_In.rtc_second;s=SETTINGS;field=0;notify("RTC set");}}}else{if(e==INPUT_ROTATE_CW)val=(val+1)%n;if(e==INPUT_ROTATE_CCW)val=(val+n-1)%n;if(e==INPUT_SHORT_PRESS){if(sel==1)UI_ScreenOffSeconds=(uint16_t[]){10,30,60,0}[val];else if(sel==2)UI_KeyBeepEnabled=(uint8_t)val;else if(sel==3)UI_ShakeSnowEnabled=(uint8_t)val;else if(sel==4)UI_24HourMode=(uint8_t)val;else if(sel==5)UI_TempOnClock=(uint8_t)val;else if(sel==6)UI_ChimeEnabled=(uint8_t)val;UI_Out.settings_changed=1;UI_Out.screen_off_seconds=UI_ScreenOffSeconds;s=SETTINGS;notify("Saved");}}return;}
 if(s==RESET_CONFIRM){if(e==INPUT_LONG_PRESS){UI_Out.factory_reset=1;UI_Out.settings_changed=1;UI_ScreenOffSeconds=30;UI_KeyBeepEnabled=UI_ShakeSnowEnabled=UI_24HourMode=UI_TempOnClock=UI_ChimeEnabled=1;s=SETTINGS;notify("Reset complete");}else if(e==INPUT_SHORT_PRESS)s=SETTINGS;return;}
 if(s==ABOUT){if(e==INPUT_LONG_PRESS||e==INPUT_SHORT_PRESS)s=SETTINGS;return;}
 if(s==TIMER){if(e==INPUT_LONG_PRESS){s=MENU;return;}if(e==INPUT_ROTATE_CW)sub=(sub+1)%7;if(e==INPUT_ROTATE_CCW)sub=(sub+6)%7;if(e==INPUT_SHORT_PRESS){int mins[]={5,10,15,20,30,50,1};timer_sec=mins[sub]*60;if(sub==6){s=EDIT;edit_return=TIMER;val=1;field=0;}else{timer_cs=timer_sec*100;s=TIMER_RUN;active=0;paused=1;}}return;}
 if(s==EDIT){if(e==INPUT_LONG_PRESS){s=edit_return;return;}if(e==INPUT_ROTATE_CW)val++;if(e==INPUT_ROTATE_CCW&&val>1)val--;if(e==INPUT_SHORT_PRESS){if(field==0){timer_sec=val*60;field=1;val=0;}else{timer_sec+=val;timer_cs=timer_sec*100;s=TIMER_RUN;active=0;paused=1;}}return;}
 if(s==TIMER_RUN){if(e==INPUT_LONG_PRESS){s=MENU;return;}if(e==INPUT_SHORT_PRESS){paused=!paused;active=1;last_update_ms=UI_TickMs;cs_remainder=0;}return;}
 if(s==SW){if(e==INPUT_LONG_PRESS){if(active){s=MENU;}else if(sw_sec){sw_sec=sw_cs=0;lap_count=0;}else s=MENU;return;}if(e==INPUT_SHORT_PRESS){active=!active;last_update_ms=UI_TickMs;cs_remainder=0;return;}if(e==INPUT_LAP&&sw_cs>0){laps[lap_count&1]=sw_cs;lap_count++;return;}return;}
 if(s==XMAS){if(e==INPUT_LONG_PRESS){s=MENU;return;}if(e==INPUT_SHORT_PRESS){s=EDIT;edit_return=XMAS;field=0;val=25;}return;}
 if(s==ALARM){if(e==INPUT_LONG_PRESS){s=MENU;return;}if(e==INPUT_ROTATE_CW)sel=(sel+1)%3;if(e==INPUT_ROTATE_CCW)sel=(sel+2)%3;if(e==INPUT_SHORT_PRESS){s=ALARM_EDIT;field=0;val=alarm_h[sel];}return;}
 if(s==ALARM_EDIT){if(e==INPUT_LONG_PRESS){s=ALARM;notify("Cancelled");return;}if(e==INPUT_ROTATE_CW)val++;if(e==INPUT_ROTATE_CCW)val--;if(field==0){if(val<0)val=23;if(val>23)val=0;}else if(field==1){if(val<0)val=59;if(val>59)val=0;}else val=(val+2)%2;if(e==INPUT_SHORT_PRESS){if(field==0){alarm_h[sel]=val;field++;val=alarm_m[sel];}else if(field==1){alarm_m[sel]=val;field++;val=0;}else if(field==2){field++;val=alarm_on[sel];}else{alarm_on[sel]=val;UI_Out.alarms[sel].hour=(uint8_t)alarm_h[sel];UI_Out.alarms[sel].minute=(uint8_t)alarm_m[sel];UI_Out.alarms[sel].second=0;UI_Out.alarms[sel].repeat=UI_REPEAT_DAILY;UI_Out.alarms[sel].enabled=(uint8_t)alarm_on[sel];UI_Out.alarm_id=(uint8_t)(sel+1);UI_Out.alarms_changed=1;s=ALARM;notify("Alarm saved");}}return;}
 if(s==STATUS){if(e==INPUT_LONG_PRESS)s=MENU;return;}
}
static void app_update(uint32_t ms){uint32_t elapsed=ms-last_update_ms;last_update_ms=ms;if(active&&elapsed){uint32_t cs=(elapsed+cs_remainder)/10u;cs_remainder=(elapsed+cs_remainder)%10u;if(s==SW){sw_cs+=(int)cs;sw_sec=sw_cs/100;}else if(s==TIMER_RUN&&!paused){timer_cs-=(int)cs;if(timer_cs<=0){timer_cs=0;timer_sec=0;active=0;ringing=1;s=TIMER_DONE;notify("TIME UP");UI_Out.buzzer=UI_BEEP_TIMER_DONE;}else timer_sec=timer_cs/100;}}
 if(UI_In.alarm_triggered){ringing=1;s=ALARM_RING;UI_Out.buzzer=UI_BEEP_ALARM;notify("ALARM");}}
static void app_draw(u8g2_t*u){char b[40];u8g2_SetDrawColor(u,1);u8g2_SetFont(u,u8g2_font_5x7_tf);
 if(s==CLOCK){static const char*wd[]={"","Sun","Mon","Tue","Wed","Thu","Fri","Sat"};snprintf(b,sizeof b,"%s %04u-%02u-%02u",UI_In.weekday<=7?wd[UI_In.weekday]:"---",UI_In.rtc_year,UI_In.rtc_month,UI_In.rtc_day);text(u,2,7,b);draw_battery(u,104,0);if(UI_In.has_notification)draw_bell(u,88,0);uint8_t hour=UI_In.rtc_hour;if(!UI_24HourMode){hour=(uint8_t)(hour%12u);if(hour==0)hour=12;}char hh[3],mm[3];snprintf(hh,sizeof hh,"%02u",hour);snprintf(mm,sizeof mm,"%02u",UI_In.rtc_minute);u8g2_SetFont(u,u8g2_font_logisoso32_tf);int wh=u8g2_GetStrWidth(u,hh),wc=u8g2_GetStrWidth(u,":");int x=(128-wh-wc-u8g2_GetStrWidth(u,mm))/2;text(u,x,43,hh);if((UI_In.rtc_second&1u)==0)text(u,x+wh,43,":");text(u,x+wh+wc,43,mm);u8g2_SetFont(u,u8g2_font_5x7_tf);if(UI_In.has_notification&&UI_In.notification_text){u8g2_SetDrawColor(u,1);u8g2_DrawBox(u,0,54,128,10);u8g2_SetDrawColor(u,0);u8g2_SetFont(u,u8g2_font_4x6_tf);char msg[32];int mi=0;while(mi<30&&UI_In.notification_text[mi]){msg[mi]=(char)UI_In.notification_text[mi];mi++;}msg[mi]=0;text(u,2,62,msg);u8g2_SetDrawColor(u,1);}else if(UI_In.battery_voltage<3.55f&&!UI_In.battery_charging) {u8g2_SetDrawColor(u,1);u8g2_DrawBox(u,0,54,128,10);u8g2_SetDrawColor(u,0);u8g2_SetFont(u,u8g2_font_4x6_tf);text(u,48,62,"LOW BATTERY");u8g2_SetDrawColor(u,1);}else{u8g2_DrawHLine(u,0,53,128);text(u,0,63,"Xmas in 5 days");if(UI_TempOnClock){sprintf(b,"%.1fC",(double)UI_In.ntc_temperature);text(u,99,63,b);}}}
 else if(s==MENU){head(u,"MENU");for(int i=0;i<6;i++){int x=23+i*16;if(i==sel)u8g2_DrawDisc(u,x,18,3,U8G2_DRAW_ALL);else u8g2_DrawCircle(u,x,18,2,U8G2_DRAW_ALL);}draw_menu_icon(u,sel,48,24);u8g2_SetFont(u,u8g2_font_8x13B_tf);int w=u8g2_GetStrWidth(u,menu[sel]);text(u,(128-w)/2,63,menu[sel]);}
 else if(s==SETTINGS){head(u,"SETTINGS");list(u,settings,9,sel<4?0:sel-3,sel);}
 else {const char*title=s==TIMER?"TIMER":s==TIMER_RUN?"TIMER":s==TIMER_DONE?"TIME UP!":s==SW?"STOPWATCH":s==XMAS?"XMAS":s==ALARM?"ALARM":s==ALARM_EDIT?"EDIT ALARM":s==ALARM_RING?"ALARM":s==STATUS?"DEVICE STATUS":s==SETTING_EDIT?"SETTING VALUE":s==ABOUT?"ABOUT":s==RESET_CONFIRM?"RESET?":"EDIT";head(u,title);
 if(s==TIMER){list(u,presets,7,sub<4?0:sub-3,sub);hint(u,"ENTER choose  ESC menu");}
 else if(s==TIMER_RUN||s==SW){int cs=s==SW?sw_cs:timer_cs;int n=cs/100;sprintf(b,"%02d:%02d",n/60,n%60);u8g2_SetFont(u,u8g2_font_logisoso32_tf);text(u,9,47,b);u8g2_SetFont(u,u8g2_font_6x10_tf);sprintf(b,".%02d",cs%100);text(u,98,40,b);u8g2_SetFont(u,u8g2_font_5x7_tf);if(s==SW){if(lap_count>0){int lap=laps[0];sprintf(b,"L1  %02d:%02d.%02d",lap/6000,(lap/100)%60,lap%100);text(u,4,55,b);}if(lap_count>1){int lap=laps[1];sprintf(b,"L2  %02d:%02d.%02d",lap/6000,(lap/100)%60,lap%100);text(u,4,63,b);}}else{u8g2_DrawFrame(u,2,52,124,7);int pct=(timer_sec>0)?(timer_sec%60)*2:0;u8g2_DrawBox(u,3,53,pct>122?122:pct,5);}hint(u,s==SW?"ENTER start/pause L lap ESC clear/back":"ENTER pause/resume ESC back");}
 else if(s==TIMER_DONE||s==ALARM_RING){u8g2_SetDrawColor(u,1);u8g2_DrawBox(u,0,0,128,64);u8g2_SetDrawColor(u,0);draw_alarm_clock(u,48,10);u8g2_SetFont(u,u8g2_font_8x13B_tf);text(u,s==TIMER_DONE?25:40,49,s==TIMER_DONE?"TIME UP!":"ALARM");u8g2_SetFont(u,u8g2_font_6x10_tf);text(u,34,61,"Press any key");u8g2_SetDrawColor(u,1);}else if(s==XMAS){draw_tree(u,83,17);u8g2_SetFont(u,u8g2_font_logisoso16_tf);text(u,3,39,"5");u8g2_SetFont(u,u8g2_font_6x10_tf);text(u,47,38,"days");u8g2_SetFont(u,u8g2_font_5x7_tf);text(u,2,51,"to December 25");hint(u,"ENTER target date ESC menu");}
 else if(s==ALARM){for(int i=0;i<3;i++){sprintf(b,"Alarm %d   %02d:%02d %s",i+1,alarm_h[i],alarm_m[i],alarm_on[i]?"ON":"OFF");int y=24+i*11;if(i==sel){u8g2_DrawBox(u,0,y-7,128,9);u8g2_SetDrawColor(u,0);}text(u,2,y,b);u8g2_SetDrawColor(u,1);}hint(u,"ENTER edit  ESC menu");}
 else if(s==ALARM_EDIT){sprintf(b,"Alarm %d field %d",sel+1,field+1);text(u,4,25,b);if(field==0)sprintf(b,"Hour %02d",val);else if(field==1)sprintf(b,"Minute %02d",val);else if(field==2)sprintf(b,"Repeat %s",val?"Daily":"Once");else sprintf(b,"Power %s",val?"ON":"OFF");text(u,12,42,b);hint(u,"arrows adjust ENTER next ESC cancel");}
 else if(s==STATUS){sprintf(b,"Battery %.2fV %u%%",(double)UI_In.battery_voltage,(unsigned)UI_In.battery_percent);text(u,2,23,b);int pct=UI_In.battery_percent;if(pct>100)pct=100;u8g2_DrawFrame(u,2,29,122,10);u8g2_DrawBox(u,4,31,(pct*118)/100,6);text(u,2,47,UI_In.battery_charging?"Charge Charging":UI_In.battery_full?"Charge Charged":"Charge Not charging");sprintf(b,"Temp %.1fC",(double)UI_In.ntc_temperature);text(u,2,58,b);}
 else if(s==SETTING_EDIT){if(sel==0){const char*f[]={"Year","Month","Day","Hour","Minute","Second"};sprintf(b,"%s  %02d",f[field%6],val);}else if(choice_count[sel])strcpy(b,choices[sel][val]);else strcpy(b,"Hold ENTER to confirm");text(u,4,32,b);hint(u,"arrows change ENTER save ESC cancel");}
 else if(s==ABOUT){text(u,2,25,"Snow Globe Clock");text(u,2,38,"UI simulator v0.1");text(u,2,51,"128x64 monochrome");hint(u,"ENTER/ESC back");}
 else if(s==RESET_CONFIRM){text(u,6,33,"Hold ENTER 2 seconds");hint(u,"ESC cancel");}
 else if(s==EDIT){sprintf(b,"%s %02d",field?"Seconds":"Minutes",val);text(u,8,36,b);hint(u,"arrows adjust ENTER next ESC cancel");}}
}

static void draw_battery(u8g2_t*u,int x,int y){u8g2_DrawFrame(u,x,y,17,8);u8g2_DrawBox(u,x+17,y+2,2,4);int n=UI_In.battery_percent>=75?4:UI_In.battery_percent>=50?3:UI_In.battery_percent>=25?2:UI_In.battery_percent>0?1:0;for(int i=0;i<n;i++)u8g2_DrawBox(u,x+2+i*3,y+2,2,4);if(UI_In.battery_charging){u8g2_DrawLine(u,x-2,y+1,x-6,y+4);u8g2_DrawLine(u,x-6,y+4,x-3,y+4);u8g2_DrawLine(u,x-3,y+4,x-5,y+7);}}
static void draw_bell(u8g2_t*u,int x,int y){u8g2_DrawLine(u,x+1,y+6,x+2,y+3);u8g2_DrawLine(u,x+2,y+3,x+4,y+1);u8g2_DrawLine(u,x+4,y+1,x+6,y+3);u8g2_DrawLine(u,x+6,y+3,x+7,y+6);u8g2_DrawHLine(u,x,y+7,9);u8g2_DrawPixel(u,x+4,y+0);u8g2_DrawDisc(u,x+4,y+8,1,U8G2_DRAW_ALL);}
static void draw_tree(u8g2_t*u,int x,int y){u8g2_DrawPixel(u,x+16,y);u8g2_DrawLine(u,x+16,y+2,x+7,y+12);u8g2_DrawLine(u,x+16,y+2,x+25,y+12);u8g2_DrawLine(u,x+7,y+12,x+25,y+12);u8g2_DrawLine(u,x+16,y+8,x+4,y+21);u8g2_DrawLine(u,x+16,y+8,x+28,y+21);u8g2_DrawLine(u,x+4,y+21,x+28,y+21);u8g2_DrawLine(u,x+16,y+15,x+1,y+29);u8g2_DrawLine(u,x+16,y+15,x+31,y+29);u8g2_DrawLine(u,x+1,y+29,x+31,y+29);u8g2_DrawBox(u,x+13,y+29,7,4);}
static void draw_snowflake(u8g2_t*u,int x,int y){int cx=x+16,cy=y+16;for(int i=0;i<3;i++){float a=(float)i*1.04719755f;int dx=(int)(13*cosf(a)),dy=(int)(13*sinf(a));u8g2_DrawLine(u,cx-dx,cy-dy,cx+dx,cy+dy);for(int side=-1;side<=1;side+=2){int ex=cx+side*dx,ey=cy+side*dy;for(int k=-1;k<=1;k+=2){float branch=a+side*3.14159265f+k*0.75f;u8g2_DrawLine(u,ex,ey,ex+(int)(5*cosf(branch)),ey+(int)(5*sinf(branch)));}}}}
static void draw_gear(u8g2_t*u,int x,int y){int cx=x+16,cy=y+16;u8g2_DrawCircle(u,cx,cy,8,U8G2_DRAW_ALL);u8g2_DrawCircle(u,cx,cy,3,U8G2_DRAW_ALL);u8g2_DrawBox(u,cx-2,cy-15,5,6);u8g2_DrawBox(u,cx-2,cy+9,5,6);u8g2_DrawBox(u,cx-15,cy-2,6,5);u8g2_DrawBox(u,cx+9,cy-2,6,5);u8g2_DrawBox(u,cx-12,cy-12,5,5);u8g2_DrawBox(u,cx+7,cy-12,5,5);u8g2_DrawBox(u,cx-12,cy+7,5,5);u8g2_DrawBox(u,cx+7,cy+7,5,5);}
static void draw_menu_icon(u8g2_t*u,int i,int x,int y){switch(i){case 0: /* Lucide-style hourglass */u8g2_DrawHLine(u,x+5,y+3,22);u8g2_DrawHLine(u,x+5,y+28,22);u8g2_DrawLine(u,x+7,y+4,x+7,y+8);u8g2_DrawLine(u,x+25,y+4,x+25,y+8);u8g2_DrawLine(u,x+7,y+8,x+15,y+15);u8g2_DrawLine(u,x+25,y+8,x+17,y+15);u8g2_DrawLine(u,x+15,y+17,x+7,y+24);u8g2_DrawLine(u,x+17,y+17,x+25,y+24);u8g2_DrawLine(u,x+7,y+24,x+7,y+27);u8g2_DrawLine(u,x+25,y+24,x+25,y+27);u8g2_DrawHLine(u,x+12,y+21,8);break;case 1:u8g2_DrawCircle(u,x+16,y+17,10,U8G2_DRAW_ALL);u8g2_DrawLine(u,x+16,y+17,x+22,y+11);u8g2_DrawLine(u,x+16,y+17,x+16,y+9);u8g2_DrawHLine(u,x+12,y+3,8);u8g2_DrawVLine(u,x+16,y+3,4);break;case 2:draw_snowflake(u,x,y);break;case 3:draw_alarm_clock(u,x,y);break;case 4:u8g2_DrawFrame(u,x+5,y+9,21,15);u8g2_DrawBox(u,x+26,y+13,3,7);u8g2_DrawLine(u,x+15,y+11,x+11,y+17);u8g2_DrawLine(u,x+11,y+17,x+17,y+17);u8g2_DrawLine(u,x+17,y+17,x+14,y+22);break;default:draw_gear(u,x,y);}}
static void draw_alarm_clock(u8g2_t*u,int x,int y){u8g2_DrawCircle(u,x+16,y+17,9,U8G2_DRAW_ALL);u8g2_DrawLine(u,x+16,y+17,x+16,y+11);u8g2_DrawLine(u,x+16,y+17,x+21,y+19);u8g2_DrawLine(u,x+8,y+6,x+11,y+3);u8g2_DrawLine(u,x+11,y+3,x+14,y+6);u8g2_DrawLine(u,x+18,y+6,x+21,y+3);u8g2_DrawLine(u,x+21,y+3,x+24,y+6);u8g2_DrawLine(u,x+11,y+25,x+8,y+29);u8g2_DrawLine(u,x+21,y+25,x+24,y+29);}
void UI_Tick_1ms_ISR(void){UI_TickMs++;}
void UI_App_Init(u8g2_t*d){display=d;memset(&UI_Out,0,sizeof UI_Out);UI_TickMs=0;app_init();}
void UI_App_Task(void){if(display==0)return;UI_Event e=UI_EVENT_NONE;if(UI_In.encoder_right&&UI_In.middle_key==1){if(s==SW)e=INPUT_LAP;UI_In.encoder_right=0;UI_In.middle_key=0;}else if(UI_In.encoder_left){e=UI_EVENT_ROTATE_CCW;UI_In.encoder_left=0;}else if(UI_In.encoder_right){e=UI_EVENT_ROTATE_CW;UI_In.encoder_right=0;}else if(UI_In.middle_key==1)e=UI_EVENT_PRESS_SHORT;else if(UI_In.middle_key==2)e=UI_EVENT_PRESS_LONG;else if(UI_In.vibration){e=UI_EVENT_SHAKE;UI_In.vibration=0;}UI_In.middle_key=0;if(UI_In.alarm_triggered){s=ALARM_RING;ringing=1;UI_Out.buzzer=UI_BEEP_ALARM;UI_Out.alarm_id=UI_In.alarm_id;UI_In.alarm_triggered=0;}app_event(e);app_update(UI_TickMs);u8g2_ClearBuffer(display);if(UI_TickMs<2000u){u8g2_SetFont(display,u8g2_font_6x10_tf);{const char*title="Snow Globe Clock";int tw=u8g2_GetStrWidth(display,title);text(display,(128-tw)/2,29,title);}u8g2_SetFont(display,u8g2_font_5x7_tf);{const char*sub="v0.1  Merry Xmas!";int sw=u8g2_GetStrWidth(display,sub);text(display,(128-sw)/2,47,sub);}}else{if(snow_until&&((int32_t)(snow_until-UI_TickMs)>0)){for(int i=0;i<24;i++){uint32_t z=UI_TickMs/60u+(uint32_t)i*977u;int x=(int)((z*37u+i*29u)%128u);int y=(int)((z/7u+i*13u)%64u);u8g2_DrawPixel(display,x,y);}}app_draw(display);}u8g2_SendBuffer(display);}
void UI_App_Exit(void){if(display){u8g2_SetPowerSave(display,1);display=0;}}










