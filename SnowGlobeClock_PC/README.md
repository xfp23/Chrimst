# SnowGlobeClock UI：接口与移植说明

本文档描述当前源码中的全局接口，定义以 [`src/app/UI_Interface.h`](src/app/UI_Interface.h) 为准。UI 负责页面状态和 U8g2 单色绘制；RTC、Flash、电池采样、蜂鸣器和息屏由宿主/BSP 负责。

屏幕按 128×64 单色 OLED 布局。Pomodoro 不在当前 UI 中。

## 1. 生命周期与调度

```c
void UI_App_Init(u8g2_t *display);
void UI_App_Task(void);
void UI_App_Exit(void);
void UI_Tick_1ms_ISR(void);
```

1. 宿主先初始化 U8g2 显示对象，并在调用 UI 前初始化 `UI_In` 和设置共享变量。
2. 调用一次 `UI_App_Init(&u8g2)`。
3. 主任务每 5–10 ms 更新输入，再调用 `UI_App_Task()`。
4. 1 ms 硬件定时器中断只调用 `UI_Tick_1ms_ISR()`。它只递增 `UI_TickMs`，不访问 U8g2 或硬件外设。
5. 每次 `UI_App_Task()` 后读取并处理 `UI_Out`，处理完成后由宿主清除相应请求标志。
6. 退出 UI 时调用 `UI_App_Exit()`；该函数让 U8g2 进入 power-save。U8g2 对象和总线仍由宿主管理。

`UI_App_Init()` 会清零 `UI_Out` 并重置 UI 状态，不会替宿主读取 Flash，也不会初始化 `UI_In`。

## 2. 全局输入 `UI_In`

宿主写入 `UI_In`，UI 在 `UI_App_Task()` 中读取。实时值每次调用前更新；按键和旋转事件以一次性事件写入。除注明外，整数字段均为 `uint8_t`。

| 字段 | 类型 | 含义 |
|---|---|---|
| `has_notification` | `volatile uint8_t` | 1 表示首页显示通知栏。 |
| `notification_text` | `const unsigned char *` | 以 `\0` 结尾的通知文本；指针指向的内容需在 UI 使用期间保持有效。首页最多显示约 30 个字符。 |
| `weekday` | `volatile uint8_t` | 星期，1=周日，2=周一，…，7=周六。 |
| `software_version` | `const char *` | 软件版本字符串。字段已定义，当前 About 页面尚未读取它。 |
| `hardware_version` | `const char *` | 硬件版本字符串。字段已定义，当前 About 页面尚未读取它。 |
| `encoder_left` | `volatile uint8_t` | 左转事件；置 1 表示一次事件。UI 消费后清零。 |
| `encoder_right` | `volatile uint8_t` | 右转事件；置 1 表示一次事件。UI 消费后清零。 |
| `middle_key` | `volatile uint8_t` | 0=无事件，1=短按事件，2=长按事件。UI 每次任务结束时清零。 |
| `vibration` | `volatile uint8_t` | 振动事件；置 1 表示触发一次。UI 消费后清零。启用 Shake snow 时触发 5 秒雪花动画。 |
| `rtc_hour` | `volatile uint8_t` | RTC 小时，建议范围 0–23。 |
| `rtc_minute` / `rtc_second` | `volatile uint8_t` | RTC 分钟、秒，范围 0–59。 |
| `rtc_day` / `rtc_month` | `volatile uint8_t` | RTC 日、月。 |
| `rtc_year` | `volatile uint16_t` | RTC 年。 |
| `battery_charging` / `battery_full` | `volatile uint8_t` | 充电中、已充满状态，0/1。 |
| `battery_voltage` | `volatile float` | 电池电压，单位 V。 |
| `battery_percent` | `volatile uint8_t` | 电池百分比，0–100。 |
| `ntc_temperature` | `volatile float` | 已换算的 NTC 温度，单位 °C。 |
| `alarm_triggered` | `volatile uint8_t` | 闹钟触发事件。UI 消费后清零，并进入响铃页面。 |
| `alarm_id` | `volatile uint8_t` | 闹钟编号，1–3。与 `alarm_triggered` 一起提供。 |

### 输入事件约定

事件不是队列。每次 `UI_App_Task()` 最多处理一个普通按键/旋转事件；宿主应先完成消抖，再在调用 UI 前写好本轮事件。多个不相关事件不要同时置位，否则会按 UI 内部优先级处理。

秒表计次使用编码器组合键：在 Stopwatch 页面同一轮 `UI_App_Task()` 前，同时写入：

```c
UI_In.encoder_right = 1;
UI_In.middle_key = 1;   /* 短按 */
```

UI 会将这对输入消费为一次计次，不会再作为普通右转或短按处理。其他页面收到同一组合时会忽略它。PC 仿真中的 **L** 键由 `src/main.c` 映射为这对输入；MCU 端不需要单独的 `lap_triggered` 接口。

## 3. 全局输出 `UI_Out`

UI 写入 `UI_Out`，宿主在每次 `UI_App_Task()` 后读取。请求标志由 UI 置 1 后保持，宿主完成处理后清零。

| 字段 | 类型 | 含义 |
|---|---|---|
| `settings_changed` | `volatile uint8_t` | 设置保存或恢复出厂设置后置 1。宿主应保存共享设置变量到 Flash，再清零。 |
| `alarms_changed` | `volatile uint8_t` | 闹钟编辑保存后置 1。宿主应保存 `alarms[3]`，再清零。 |
| `alarm_id` | `volatile uint8_t` | 最近保存的闹钟编号，1–3。 |
| `alarms[3]` | `UI_Alarm[3]` | 三组闹钟；数组下标 0、1、2 对应编号 1、2、3。 |
| `rtc_changed` | `volatile uint8_t` | UI 请求宿主写 RTC。处理后清零。 |
| `rtc_hour/minute/second/day/month/year` | `volatile uint8_t` | UI 请求写入的 RTC 时间字段。当前源码的时间编辑器尚未完整填充全部日期字段，宿主接入前需按实际编辑流程核对。 |
| `screen_off_seconds` | `volatile uint16_t` | 设置保存时同步的息屏时长：10、30、60 秒；0 表示不息屏。UI 不负责关闭显示。 |
| `factory_reset` | `volatile uint8_t` | 确认恢复出厂设置时置 1。宿主按需擦写 Flash 后清零。 |
| `buzzer` | `volatile UI_BuzzerMode` | 蜂鸣器请求：0 静默、1 闹钟、2 倒计时结束。宿主按当前值驱动蜂鸣器；停止响铃后 UI 会写回静默。 |

闹钟结构如下：

```c
typedef struct {
    uint8_t hour, minute, second;
    uint8_t repeat;   /* UI_REPEAT_ONCE / UI_REPEAT_DAILY / UI_REPEAT_WEEKDAYS */
    uint8_t enabled;
} UI_Alarm;
```

当前闹钟编辑页面保存时写入所选 `UI_Out.alarms[]` 元素，并置 `alarms_changed`。`UI_Repeat` 枚举已定义单次、每日、工作日；页面提供单次/每日选择，但当前保存代码把 `repeat` 固定写成每日，宿主若依赖重复模式需先修正该字段赋值。

## 4. Flash 共享设置变量

这些变量由 UI 和宿主共享。宿主应在 `UI_App_Init()` 前从 Flash 载入；UI 修改后通过 `UI_Out.settings_changed` 通知宿主持久化。

| 变量 | 类型 | 含义 |
|---|---|---|
| `UI_ScreenOffSeconds` | `volatile uint16_t` | 息屏秒数：10、30、60 或 0（永不息屏）。 |
| `UI_KeyBeepEnabled` | `volatile uint8_t` | 按键音开关，0/1。 |
| `UI_ShakeSnowEnabled` | `volatile uint8_t` | 振动触发雪花动画开关，0/1。 |
| `UI_24HourMode` | `volatile uint8_t` | 24 小时制开关，0/1。 |
| `UI_TempOnClock` | `volatile uint8_t` | 首页温度显示开关，0/1。 |
| `UI_ChimeEnabled` | `volatile uint8_t` | 整点报时开关，0/1。 |

UI 不会直接读写 Flash；宿主负责保存和恢复。

## 5. STM32 调用示例

```c
/* U8g2 对象和硬件回调由 BSP 初始化。 */
UI_In.weekday = rtc_weekday;
UI_In.rtc_year = rtc_year;
UI_In.rtc_month = rtc_month;
UI_In.rtc_day = rtc_day;
UI_In.rtc_hour = rtc_hour;
UI_In.rtc_minute = rtc_minute;
UI_In.rtc_second = rtc_second;
/* 其他输入以及 Flash 共享变量也在 Init 前填好。 */
UI_App_Init(&u8g2);

/* 1 ms 定时器中断 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    UI_Tick_1ms_ISR();
}

/* UI 主任务，每 5–10 ms */
void UI_Task(void)
{
    UI_In.encoder_left = encoder_left_event;
    UI_In.encoder_right = encoder_right_event;
    UI_In.middle_key = key_short ? 1u : (key_long ? 2u : 0u);
    UI_App_Task();

    if (UI_Out.settings_changed) {
        /* 保存 UI_ScreenOffSeconds、UI_KeyBeepEnabled 等共享设置 */
        UI_Out.settings_changed = 0;
    }
    if (UI_Out.alarms_changed) {
        /* 保存 UI_Out.alarms[0..2] */
        UI_Out.alarms_changed = 0;
    }
    if (UI_Out.rtc_changed) {
        /* 将 UI_Out 中的时间字段写入 RTC */
        UI_Out.rtc_changed = 0;
    }
    if (UI_Out.factory_reset) {
        /* 按产品策略恢复/清除 Flash */
        UI_Out.factory_reset = 0;
    }
    /* 按 UI_Out.buzzer 的当前值驱动蜂鸣器。 */
}
```

组合计次需由 BSP 在同一轮任务前同时置位 `encoder_right` 和 `middle_key=1`。若编码器按键是在释放时才产生短按事件，BSP 应暂存右转事件，直到能与短按事件在同一轮提交。

## 6. U8g2 绘制约定

宿主先用与实际 OLED 控制器匹配的 U8g2 setup 函数初始化 `u8g2_t`，包括 SSD1306/SH1106 所需的 I2C 或 SPI 回调，再把对象传给 `UI_App_Init()`。MCU 使用适合硬件的 U8g2 全缓冲构造函数。

每次 `UI_App_Task()` 内部都会清空绘图缓冲区、调用 U8g2 绘图 API，并发送完整缓冲区：

```c
u8g2_ClearBuffer(display);
/* UI 绘制本帧 */
u8g2_SendBuffer(display);
```

不要在 `UI_App_Task()` 外重复清缓冲或发送。SDL 虚拟屏幕 setup 只用于 PC，不应编入 STM32 固件。

## 7. Windows SDL 键盘操作

| 按键 | 模拟输入 |
|---|---|
| ↑ / ← | 编码器左转 |
| ↓ / → | 编码器右转 |
| Enter | 编码器短按 |
| Esc | 编码器长按/返回 |
| Space | 振动触发 |
| L | 秒表计次组合键 |
| Q | 退出仿真 |

常用操作：进入菜单后用方向键移动，Enter 确认。Timer 列表用方向键选预设、Enter 进入；计时页 Enter 开始/暂停。Stopwatch 页 Enter 开始/暂停，按 L 记录当前累计时间。圈计显示两个固定槽位：第 1、3、5…次更新 L1，第 2、4、6…次更新 L2；第三次起只覆盖对应奇偶槽位，另一槽保持原值。

## 8. PC 仿真范围

PC 版本用 Windows 本地时间更新 RTC 输入，电池和温度为演示值。SDL 不会实际驱动蜂鸣器、Flash、RTC、ADC、振动传感器或息屏；这些工作由 STM32 宿主根据 `UI_Out` 和共享变量完成。
