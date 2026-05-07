#ifndef __KEY_H
#define __KEY_H

#include "sys.h"
#include "delay.h"

/*
 * KEY1=PA0  开发板WKUP引脚, 按下为高电平(下拉电阻), 需下拉输入
 * KEY2=PC8  上拉输入, 按下低电平
 * KEY3=PC9  上拉输入, 按下低电平
 */

#define KEY_NONE    0
#define KEY1_PRESS  1
#define KEY2_PRESS  2
#define KEY3_PRESS  3

void KEY_Init(void);
u8   KEY_Scan(void);

#endif
