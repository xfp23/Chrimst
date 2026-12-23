#ifndef UI_CONFIG_H
#define UI_CONFIG_H

#define UI_SCREEN_W          128U
#define UI_SCREEN_H          64U

#define UI_BOOT_MS           2000U    /* 开机画面时长 */
#define UI_FRAME_MS          40U      /* 最小帧间隔：限制刷新率，减轻 I2C/SPI 负担 */
#define UI_SNOW_MS           5000U    /* 摇一摇雪花时长 */
#define UI_SNOW_FLAKES       24U
#define UI_TOAST_MS          1500U    /* 底部提示条时长 */
#define UI_RING_TIMEOUT_MS   60000U   /* 响铃最长时间，到点自动停止 */
#define UI_SUBMENU_TIMEOUT_MS 10000U /* 二级页面无操作后返回时钟主界面 */

#define UI_ALARM_COUNT       3U
#define UI_TIMER_PRESETS     7U       /* 6 个预设 + Custom */
#define UI_TIMER_MAX_MIN     99U
#define UI_NOTIFY_MAX_CHARS  30U      /* 首页通知文本最大显示字符数 */

#define UI_LOW_BATTERY_MV    3550     /* 低于此电压且未充电：显示 LOW BATTERY */

#define UI_XMAS_DEFAULT_MON  12U
#define UI_XMAS_DEFAULT_DAY  25U

/* 调试：置 1 时在 UI_App_Task 里记录执行阶段，便于排查死机；发布时可置 0 */
#ifndef UI_APP_DEBUG
#define UI_APP_DEBUG         1
#endif

#endif /* UI_CONFIG_H */ 
