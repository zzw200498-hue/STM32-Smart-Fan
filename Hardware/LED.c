#include "stm32f10x.h"

/**
  * @brief  LED初始化（PA8: 红灯, PA9: 绿灯）
  * @param  无
  * @retval 无
  */
void LED_Init(void)
{
    /* 开启时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* GPIO初始化 */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 默认关闭 */
    GPIO_SetBits(GPIOA, GPIO_Pin_8 | GPIO_Pin_9);
}

/**
  * @brief  红灯（报警）控制
  */
void LED_Red_ON(void)  { GPIO_ResetBits(GPIOA, GPIO_Pin_8); }
void LED_Red_OFF(void) { GPIO_SetBits(GPIOA, GPIO_Pin_8); }
void LED_Red_Toggle(void)
{
    if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_8) == 0)
        GPIO_SetBits(GPIOA, GPIO_Pin_8);
    else
        GPIO_ResetBits(GPIOA, GPIO_Pin_8);
}

/**
  * @brief  绿灯（运行）控制
  */
void LED_Green_ON(void)  { GPIO_ResetBits(GPIOA, GPIO_Pin_9); }
void LED_Green_OFF(void) { GPIO_SetBits(GPIOA, GPIO_Pin_9); }
void LED_Green_Toggle(void)
{
    if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_9) == 0)
        GPIO_SetBits(GPIOA, GPIO_Pin_9);
    else
        GPIO_ResetBits(GPIOA, GPIO_Pin_9);
}