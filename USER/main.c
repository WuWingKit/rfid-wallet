/*************************************************************
 * RFID 钱包系统 - STM32F10x + YMC1501 S50
 *
 * 连线:
 *   YMC1501 TX->PA3(RX2)  RX->PA2(TX2)  VCC->5V  GND->GND
 *   LCD 128x128 SPI: PB4~PB9
 *   LED: PA8
 *   KEY1=PA0(WKUP,高电平)  KEY2=PC8(低电平)  KEY3=PC9(低电平)
 *
 * 操作说明:
 *   主菜单:
 *     K1 -> 初始化钱包(刷卡写入余额=0)
 *     K2 -> 增/减值   (先选增或减->再选金额->刷卡)
 *     K3 -> 查询余额  (刷卡显示余额)
 *   等待刷卡时按任意键返回主菜单
 *************************************************************/
#include "stm32f10x.h"
#include "sys.h"
#include "delay.h"
#include "led.h"
#include "lcd_init.h"
#include "lcd.h"
#include "key.h"
#include "rfid.h"
#include "ui.h"
#include "usart.h"

static UI_State_t        g_state      = UI_STATE_MAIN;
static Wallet_SubState_t g_wallet_sub = WALLET_SELECT;
static u8  g_is_add     = 1;
static u8  g_amount_idx = 0;
static u8  g_uid[4]     = {0};

/* 等待刷卡倒计时: 主循环10ms/次, 500次=5秒 */
#define WAIT_TICKS  500u
static u16 g_tick = 0;

static void wait_start(void) { g_tick = WAIT_TICKS; }

/*
 * 非阻塞轮询读卡
 * 返回: RFID_OK=读到卡  RFID_TIMEOUT=超时  RFID_NONE=继续等
 */
static u8 wait_poll(void)
{
    u8 r;
    if(g_tick == 0) return RFID_TIMEOUT;
    g_tick--;
    r = RFID_ReadUID(g_uid);
    if(r == RFID_OK) return RFID_OK;
    return RFID_NONE;   /* ERR或TIMEOUT都算"本次未读到,继续等" */
}

/* ============================================================ */
int main(void)
{
    u8  key;
    u8  cr;     /* card_ret */
    u8  or_;    /* op_ret   */
    s32 bal = 0;

    SystemInit();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init();
    LED_Init();
    KEY_Init();
    uart_init(115200);
    LCD_Init();
    RFID_UART_Init(9600);

    /* 启动画面 */
    LCD_Fill(0, 0, LCD_W, LCD_H, WHITE);
    LCD_Fill(0, 0, LCD_W, 20, 0x4A49);
    LCD_ShowString(10, 2,  (u8*)"RFID  Wallet",  WHITE, 0x4A49, 16, 0);
    LCD_DrawLine(0, 20, LCD_W-1, 20, 0x8410);
    LCD_ShowString(20, 30, (u8*)"STM32+YMC1501", BLACK, WHITE, 12, 0);
    LCD_ShowString(28, 48, (u8*)"S50 Mifare",   BLACK, WHITE, 12, 0);
    LCD_ShowString(32, 72, (u8*)"Starting...",  0x8410, WHITE, 12, 0);
    LED = 1; delay_ms(800); LED = 0;

    g_state = UI_STATE_MAIN;
    UI_DrawMain();

    while(1)
    {
        key = KEY_Scan();

        switch(g_state)
        {
        /* ---------- 主菜单 ---------- */
        case UI_STATE_MAIN:
            if(key == KEY1_PRESS)
            {
                g_state = UI_STATE_INIT;
                UI_DrawInitPrompt();
                wait_start();
            }
            else if(key == KEY2_PRESS)
            {
                g_state      = UI_STATE_WALLET;
                g_wallet_sub = WALLET_SELECT;
                g_is_add     = 1;
                UI_DrawWalletSelect(g_is_add);
            }
            else if(key == KEY3_PRESS)
            {
                g_state = UI_STATE_QUERY;
                UI_DrawQuery();
                wait_start();
            }
            break;

        /* ---------- 初始化钱包 ---------- */
        case UI_STATE_INIT:
            cr = wait_poll();
            if(cr == RFID_OK)
            {
                LED = 1;
                or_ = RFID_InitWallet(0);
                LED = 0;
                UI_DrawInitResult(or_ == RFID_OK ? 1 : 0);
                g_state = UI_STATE_RESULT;
            }
            else if(cr == RFID_TIMEOUT)
            {
                UI_DrawTimeout();
                g_state = UI_STATE_RESULT;
            }
            else if(key != KEY_NONE)
            {
                g_state = UI_STATE_MAIN;
                UI_DrawMain();
            }
            break;

        /* ---------- 增减值 ---------- */
        case UI_STATE_WALLET:
            switch(g_wallet_sub)
            {
            case WALLET_SELECT:
                if(key == KEY1_PRESS)
                    { g_is_add = 1; UI_DrawWalletSelect(1); }
                else if(key == KEY2_PRESS)
                    { g_is_add = 0; UI_DrawWalletSelect(0); }
                else if(key == KEY3_PRESS)
                {
                    g_amount_idx = 0;
                    g_wallet_sub = WALLET_AMOUNT;
                    UI_DrawAmountSelect(g_is_add, g_amount_idx);
                }
                break;

            case WALLET_AMOUNT:
                if(key == KEY1_PRESS)
                {
                    if(g_amount_idx > 0) g_amount_idx--;
                    UI_DrawAmountSelect(g_is_add, g_amount_idx);
                }
                else if(key == KEY2_PRESS)
                {
                    if(g_amount_idx < AMOUNT_LEVELS-1) g_amount_idx++;
                    UI_DrawAmountSelect(g_is_add, g_amount_idx);
                }
                else if(key == KEY3_PRESS)
                {
                    g_wallet_sub = WALLET_SWIPE;
                    UI_DrawSwipeCard(g_is_add, AMOUNT_TABLE[g_amount_idx]);
                    wait_start();
                }
                break;

            case WALLET_SWIPE:
                cr = wait_poll();
                if(cr == RFID_OK)
                {
                    LED = 1;
                    if(g_is_add)
                        or_ = RFID_Increment(AMOUNT_TABLE[g_amount_idx]);
                    else
                        or_ = RFID_Decrement(AMOUNT_TABLE[g_amount_idx]);

                    bal = 0;
                    if(or_ == RFID_OK) RFID_QueryBalance(&bal);
                    LED = 0;

                    UI_DrawWalletResult(or_ == RFID_OK ? 1 : 0,
                                        g_is_add,
                                        AMOUNT_TABLE[g_amount_idx],
                                        bal);
                    g_wallet_sub = WALLET_RESULT;
                }
                else if(cr == RFID_TIMEOUT)
                {
                    UI_DrawTimeout();
                    g_wallet_sub = WALLET_RESULT;
                }
                else if(key != KEY_NONE)
                {
                    g_state = UI_STATE_MAIN;
                    UI_DrawMain();
                }
                break;

            case WALLET_RESULT:
                if(key != KEY_NONE)
                {
                    g_state = UI_STATE_MAIN;
                    UI_DrawMain();
                }
                break;
            }
            break;

        /* ---------- 查询余额 ---------- */
        case UI_STATE_QUERY:
            cr = wait_poll();
            if(cr == RFID_OK)
            {
                LED = 1;
                or_ = RFID_QueryBalance(&bal);
                LED = 0;
                UI_DrawBalance(or_ == RFID_OK ? 1 : 0, bal);
                g_state = UI_STATE_RESULT;
            }
            else if(cr == RFID_TIMEOUT)
            {
                UI_DrawTimeout();
                g_state = UI_STATE_RESULT;
            }
            else if(key != KEY_NONE)
            {
                g_state = UI_STATE_MAIN;
                UI_DrawMain();
            }
            break;

        /* ---------- 结果页 ---------- */
        case UI_STATE_RESULT:
            if(key != KEY_NONE)
            {
                g_state = UI_STATE_MAIN;
                UI_DrawMain();
            }
            break;

        default:
            g_state = UI_STATE_MAIN;
            UI_DrawMain();
            break;
        }

        delay_ms(10);
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) { while(1); }
#endif
