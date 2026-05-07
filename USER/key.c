#include "key.h"

/* PA0读值 */
#define KEY1_VAL  GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0)
/* PC8读值 */
#define KEY2_VAL  GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_8)
/* PC9读值 */
#define KEY3_VAL  GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_9)

void KEY_Init(void)
{
    GPIO_InitTypeDef G;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC, ENABLE);

    /* PA0: 下拉输入, 按下=高电平 (WKUP) */
    G.GPIO_Pin   = GPIO_Pin_0;
    G.GPIO_Mode  = GPIO_Mode_IPD;   /* 下拉 */
    G.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &G);

    /* PC8: 上拉输入, 按下=低电平 */
    G.GPIO_Pin  = GPIO_Pin_8;
    G.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOC, &G);

    /* PC9: 上拉输入, 按下=低电平 */
    G.GPIO_Pin  = GPIO_Pin_9;
    G.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOC, &G);
}

u8 KEY_Scan(void)
{
    /* KEY1: PA0 高电平触发 */
    if(KEY1_VAL == 1)
    {
        delay_ms(20);
        if(KEY1_VAL == 1)
        {
            while(KEY1_VAL == 1);
            return KEY1_PRESS;
        }
    }
    /* KEY2: PC8 低电平触发 */
    if(KEY2_VAL == 0)
    {
        delay_ms(20);
        if(KEY2_VAL == 0)
        {
            while(KEY2_VAL == 0);
            return KEY2_PRESS;
        }
    }
    /* KEY3: PC9 低电平触发 */
    if(KEY3_VAL == 0)
    {
        delay_ms(20);
        if(KEY3_VAL == 0)
        {
            while(KEY3_VAL == 0);
            return KEY3_PRESS;
        }
    }
    return KEY_NONE;
}
