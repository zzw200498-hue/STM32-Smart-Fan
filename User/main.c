/**
  ******************************************************************************
  * @file    main.c
  * @brief   智能温控风扇 — 主程序
  * @details 功能说明：
  *          1. 自动模式：温度传感器检测环境温度，自动调节风扇转速
  *          2. 手动模式：通过旋转编码器手动调节风扇转速
  *          3. 高温报警：温度超过阈值时，红灯闪烁 + 蜂鸣器报警
  *          4. OLED显示：实时显示温度、转速、模式等信息
  *
  * @硬件平台 STM32F103C8T6 (Blue Pill)
  * @引脚分配
  *   PA0  - ADC1_IN0  (NTC温度传感器)
  *   PA2  - TIM2_CH3  (PWM输出 → 电机转速)
  *   PA4/5 - 电机方向控制 (H桥)
  *   PA8  - 红色LED (报警)
  *   PA9  - 绿色LED (正常运行)
  *   PB0/1 - 旋转编码器 (A/B相)
  *   PB8  - OLED SCL
  *   PB9  - OLED SDA
  *   PB11 - 按键 (模式切换)
  *   PB12 - 蜂鸣器
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "LED.h"
#include "Motor.h"
#include "Key.h"
#include "Encoder.h"
#include "AD.h"
#include "Timer.h"

/* 全局变量（用于中断服务函数） ----------------------------------------------*/
volatile uint8_t  Buzzer_Flag = 0;      // 蜂鸣器使能标志
volatile uint16_t Buzzer_ARR  = 200;     // 蜂鸣器音调 (ARR值)

/* 系统状态枚举 --------------------------------------------------------------*/
typedef enum {
    MODE_AUTO   = 0,    // 自动温控模式
    MODE_MANUAL = 1,    // 手动调节模式
    MODE_ALARM  = 2     // 高温报警模式
} SystemMode_t;

/* 系统参数结构体 ------------------------------------------------------------*/
typedef struct {
    SystemMode_t mode;          // 当前模式
    uint16_t     adcValue;      // ADC原始值 (0~4095)
    float        tempLevel;     // 温度等级 (0.0 ~ 100.0)
    int8_t       fanSpeed;      // 风扇转速 (-100 ~ 100)
    uint8_t      keyPressed;    // 按键按下标志
    int16_t      encoderDelta;  // 编码器增量值
    uint8_t      alarmCount;    // 报警计时器
} System_t;

static System_t sys = {
    .mode      = MODE_AUTO,
    .adcValue  = 0,
    .tempLevel = 0.0f,
    .fanSpeed  = 0,
    .keyPressed = 0,
    .encoderDelta = 0,
    .alarmCount = 0
};

/* 常量定义 ------------------------------------------------------------------*/
#define TEMP_AUTO_THRESHOLD     25.0f    // 自动模式启动温度
#define TEMP_WARN_THRESHOLD     55.0f    // 警告温度
#define TEMP_ALARM_THRESHOLD    65.0f    // 报警温度
#define TEMP_MAX                100.0f   // 温度上限
#define FAN_SPEED_MAX           99       // 风扇最大转速
#define FAN_SPEED_MIN           0        // 风扇最小转速
#define ALARM_BLINK_CYCLE       25       // 报警闪烁周期 (约250ms @10ms循环)
#define ALARM_ARR_HIGH          190      // 蜂鸣器高频音调
#define ALARM_ARR_LOW           240      // 蜂鸣器低频音调

/* 函数声明 ------------------------------------------------------------------*/
static void System_Init(void);
static void ADC_Process(void);
static void Key_Process(void);
static void Encoder_Process(void);
static void Mode_Update(void);
static void Fan_Control(void);
static void Alarm_Process(void);
static void OLED_Display(void);

/* 主函数 --------------------------------------------------------------------*/
int main(void)
{
    System_Init();

    /* 显示开机画面 */
    OLED_ShowString(1, 1, " Smart Fan ");
    OLED_ShowString(2, 1, "  System OK ");
    OLED_ShowString(4, 1, "  AUTO Mode");
    Delay_ms(1000);

    while (1)
    {
        /* 1. 采集传感器数据 */
        ADC_Process();

        /* 2. 处理按键输入 */
        Key_Process();

        /* 3. 处理编码器输入 */
        Encoder_Process();

        /* 4. 更新系统模式 */
        Mode_Update();

        /* 5. 控制风扇 */
        Fan_Control();

        /* 6. 报警处理 */
        Alarm_Process();

        /* 7. 更新显示 */
        OLED_Display();

        /* 主循环延时约10ms */
        Delay_ms(10);
    }
}

/* 系统初始化 ----------------------------------------------------------------*/
static void System_Init(void)
{
    OLED_Init();        // OLED初始化   (PB8, PB9)
    LED_Init();          // LED初始化    (PA8, PA9)
    Motor_Init();        // 电机初始化   (PA2, PA4, PA5)
    Key_Init();          // 按键初始化   (PB11)
    Encoder_Init();      // 编码器初始化 (PB0, PB1)
    AD_Init();           // ADC初始化    (PA0)
    Timer_Init();        // 定时器初始化 (TIM3 → 蜂鸣器PB12)
}

/* ADC数据处理 ---------------------------------------------------------------*/
static void ADC_Process(void)
{
    sys.adcValue = AD_GetValue();

    /*
     * 温度等级换算：
     *   NTC热敏电阻在25℃时约10kΩ，与10kΩ电阻分压
     *   温度升高 → 阻值下降 → ADC值下降
     *   将ADC值映射到0~100的范围
     *   公式：tempLevel = 100 - ((adcValue - 1730) / 2.1)
     *   其中1730为常温(约25℃)参考值，2.1为经验比例系数
     */
    float temp = 100.0f - ((float)sys.adcValue - 1730.0f) / 2.1f;

    /* 限幅 */
    if (temp < 0.0f)       temp = 0.0f;
    if (temp > TEMP_MAX)   temp = TEMP_MAX;

    sys.tempLevel = temp;
}

/* 按键处理 ------------------------------------------------------------------*/
static void Key_Process(void)
{
    if (Key_GetNum() == 1)
    {
        sys.keyPressed = 1;
    }
}

/* 编码器处理 ----------------------------------------------------------------*/
static void Encoder_Process(void)
{
    sys.encoderDelta = Encoder_Get();
}

/* 模式更新 ------------------------------------------------------------------*/
static void Mode_Update(void)
{
    /* 根据温度等级判断报警模式 */
    if (sys.tempLevel >= TEMP_ALARM_THRESHOLD)
    {
        /* 强制进入报警模式 */
        sys.mode = MODE_ALARM;
        return;
    }

    /* 按键切换自动/手动模式 */
    if (sys.keyPressed)
    {
        sys.keyPressed = 0;
        if (sys.mode == MODE_AUTO)
        {
            sys.mode = MODE_MANUAL;
            /* 进入手动模式时，保持当前转速 */
        }
        else if (sys.mode == MODE_MANUAL)
        {
            sys.mode = MODE_AUTO;
        }
        /* 报警模式下按键无切换作用 */
    }
}

/* 风扇控制 ------------------------------------------------------------------*/
static void Fan_Control(void)
{
    switch (sys.mode)
    {
        case MODE_AUTO:
            /* 自动模式：温度决定转速 */
            if (sys.tempLevel < TEMP_AUTO_THRESHOLD)
            {
                sys.fanSpeed = 0;                               // 温度低，风扇停转
            }
            else if (sys.tempLevel >= TEMP_AUTO_THRESHOLD &&
                     sys.tempLevel < TEMP_WARN_THRESHOLD)
            {
                /* 温度在25~55之间，线性映射到转速0~100 */
                float ratio = (sys.tempLevel - TEMP_AUTO_THRESHOLD) /
                              (TEMP_WARN_THRESHOLD - TEMP_AUTO_THRESHOLD);
                sys.fanSpeed = (int8_t)(ratio * FAN_SPEED_MAX);
            }
            else
            {
                /* 温度≥55，全速运转 */
                sys.fanSpeed = FAN_SPEED_MAX;
            }
            break;

        case MODE_MANUAL:
            /* 手动模式：编码器调节转速 */
            if (sys.encoderDelta != 0)
            {
                int16_t newSpeed = sys.fanSpeed + sys.encoderDelta * 2;
                if (newSpeed > FAN_SPEED_MAX)  newSpeed = FAN_SPEED_MAX;
                if (newSpeed < FAN_SPEED_MIN)  newSpeed = FAN_SPEED_MIN;
                sys.fanSpeed = (int8_t)newSpeed;
            }
            break;

        case MODE_ALARM:
            /* 报警模式：全速运转 */
            sys.fanSpeed = FAN_SPEED_MAX;
            break;
    }

    Motor_SetSpeed(sys.fanSpeed);
}

/* 报警处理 ------------------------------------------------------------------*/
static void Alarm_Process(void)
{
    if (sys.mode == MODE_ALARM)
    {
        sys.alarmCount++;
        Buzzer_Flag = 1;

        /* 红灯闪烁，绿灯灭 */
        if (sys.alarmCount % ALARM_BLINK_CYCLE < ALARM_BLINK_CYCLE / 2)
        {
            LED_Red_ON();
            Buzzer_ARR = ALARM_ARR_HIGH;    // 高音
        }
        else
        {
            LED_Red_OFF();
            Buzzer_ARR = ALARM_ARR_LOW;     // 低音
        }
        LED_Green_OFF();
    }
    else
    {
        sys.alarmCount = 0;
        Buzzer_Flag = 0;
        GPIO_SetBits(GPIOB, GPIO_Pin_12);   // 关闭蜂鸣器

        /* 正常指示 */
        if (sys.fanSpeed > 0)
        {
            LED_Green_ON();
            LED_Red_OFF();
        }
        else
        {
            LED_Green_OFF();
            LED_Red_OFF();
        }
    }
}

/* OLED显示 ------------------------------------------------------------------*/
static void OLED_Display(void)
{
    /* 第1行：模式 + 温度等级 */
    switch (sys.mode)
    {
        case MODE_AUTO:    OLED_ShowString(1, 1, "AUTO");   break;
        case MODE_MANUAL:  OLED_ShowString(1, 1, "MANUAL"); break;
        case MODE_ALARM:   OLED_ShowString(1, 1, "ALARM!"); break;
    }

    OLED_ShowString(1, 7, "T:");
    OLED_ShowNum(1, 9, (uint32_t)sys.tempLevel, 3);

    /* 第2行：风扇转速 */
    OLED_ShowString(2, 1, "Speed:");
    if (sys.fanSpeed >= 0)
    {
        OLED_ShowString(2, 7, " ");
        OLED_ShowNum(2, 8, (uint32_t)sys.fanSpeed, 3);
    }
    else
    {
        OLED_ShowString(2, 7, "-");
        OLED_ShowNum(2, 8, (uint32_t)(-sys.fanSpeed), 2);
    }

    /* 第3行：ADC原始值 */
    OLED_ShowString(3, 1, "ADC:");
    OLED_ShowNum(3, 5, sys.adcValue, 4);

    /* 第4行：状态提示 */
    OLED_ShowString(4, 1, "                ");  // 清空第4行
    switch (sys.mode)
    {
        case MODE_AUTO:
            if (sys.tempLevel < TEMP_AUTO_THRESHOLD)
                OLED_ShowString(4, 1, "Fan Idle");
            else if (sys.tempLevel < TEMP_WARN_THRESHOLD)
                OLED_ShowString(4, 1, "Cooling...");
            else
                OLED_ShowString(4, 1, "High Temp!");
            break;
        case MODE_MANUAL:
            OLED_ShowString(4, 1, "Manual Ctl");
            break;
        case MODE_ALARM:
            OLED_ShowString(4, 1, " !! ALARM !! ");
            break;
    }
}

/******************************* END OF FILE **********************************/