#include "stm32f10x.h"

/**
  * @brief  定时器3初始化（用于蜂鸣器PWM/系统节拍）
  *         TIM3挂载在APB1上，72MHz -> 72分频 -> 1MHz -> ARR=200 -> 5kHz
  * @param  无
  * @retval 无
  */
void Timer_Init(void)
{
    /* 开启时钟：TIM3在APB1上 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    /* 时基单元初始化 */
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = 200 - 1;          // ARR = 199
    TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;        // PSC = 71, 72MHz/72 = 1MHz
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

    /* 清除更新标志位，避免一开启就进中断 */
    TIM_ClearFlag(TIM3, TIM_FLAG_Update);

    /* 开启更新中断 */
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);

    /* NVIC中断分组（仅在首次调用时配置） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* NVIC配置 */
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);

    /* 使能TIM3 */
    TIM_Cmd(TIM3, ENABLE);
}

/**
  * @brief  设置TIM3自动重装值（用于调节蜂鸣器音调频率）
  * @param  arr 自动重装值
  * @retval 无
  */
void Timer_SetAutoreload(uint16_t arr)
{
    TIM_SetAutoreload(TIM3, arr);
}