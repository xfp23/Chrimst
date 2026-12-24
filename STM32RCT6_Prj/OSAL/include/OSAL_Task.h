#ifndef OSAL_TASK_H 
#define OSAL_TASK_H


#ifdef __cplusplus
extern "C"
{
#endif

enum {
    OSAL_TASK_SYSRELAY, // 此任务不可取消，为系统依赖任务，优先级最高
    OSAL_TASK_MIDDLEWARE, // 中间件驱动
		OSAL_TASK_BATSTA, // 电池状态管理
    OSAL_TASK_APP, // 显示
    OSAL_TASK_KEYDRV, // 按键驱动
//    OSAL_TASK_LIFE, // 生命心跳
    OSAL_TASK_RTC, // 时钟
};

extern void OSAL_TASK_SysRelay(void *param);

extern void OSAL_Task_Life(void *param);

extern void OSAL_Task_BatSta(void *param);

extern void OSAL_Task_UserApp(void *param);

extern void OSAL_Task_Rtc(void *param);

extern void OSAL_Task_Middleware(void *param);

extern void OSAL_Task_KeyDrv(void *param);

#ifdef __cplusplus
}
#endif

#endif
