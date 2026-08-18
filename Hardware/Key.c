#include "stm32f10x.h"
#include "Delay.h"

/**
  * @brief  按键初始化（PB11，上拉输入）
  * @param  无
  * @retval 无
  */
void Key_Init(void)
{
    /* 开启时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* GPIO初始化：上拉输入 */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/**
  * @brief  获取按键键码（非阻塞式）
  * @param  无
  * @retval 1 = 按键按下, 0 = 无按键
  */
uint8_t Key_GetNum(void)
{
    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
    {
        Delay_ms(20);                               // 消抖
        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
        {
            while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0);  // 等待松手
            Delay_ms(20);
            return 1;
        }
    }
    return 0;
}