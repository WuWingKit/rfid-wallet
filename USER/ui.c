#include "ui.h"
#include "lcd_init.h"
#include <stdio.h>

/* sizey只能用16或32 (lcd.c的LCD_ShowChar限制) */
#define SZ  16          /* 正文字号: 16px, 字宽8px */
#define SZB 32          /* 大字号:   32px, 字宽16px */
#define LH  18          /* 行高: 字高16 + 2px间距  */

const s32 AMOUNT_TABLE[AMOUNT_LEVELS] = {100, 500, 1000, 5000};

static const char *AMT_STR[AMOUNT_LEVELS] = {
    " 1 Yuan",
    " 5 Yuan",
    "10 Yuan",
    "50 Yuan"
};

/* 分 -> "XX.XXY" */
static void fmt_money(s32 fen, u8 *buf)
{
    if(fen < 0)
        sprintf((char*)buf, "-%d.%02dY", (int)(-fen/100), (int)(-fen%100));
    else
        sprintf((char*)buf, "%d.%02dY",  (int)(fen/100),  (int)(fen%100));
}

/*
 * page_start: 整屏白色 + 标题色块(y=0..21) + 标题文字 + 分割线
 * 标题字号16, 最多16字符(=128px宽)
 */
static void page_start(const char *title, u16 hdr_bg)
{
    u8 tmp[18];
    u8 i = 0;
    LCD_Fill(0, 0, LCD_W, LCD_H, UI_BG);
    LCD_Fill(0, 0, LCD_W, 22, hdr_bg);
    while(title[i] && i < 16) { tmp[i] = (u8)title[i]; i++; }
    tmp[i] = '\0';
    LCD_ShowString(2, 3, tmp, UI_HDR_FG, hdr_bg, SZ, 0);
    LCD_DrawLine(0, 22, LCD_W-1, 22, 0x8410);
}

/*
 * row: 在y位置画一行文字
 * 先Fill该行背景色(高度LH=18), 再ShowString
 * 这样前景色/背景色完全匹配，不会透明乱色
 */
static void row(u16 y, const char *str, u16 fg, u16 bg)
{
    LCD_Fill(0, y, LCD_W, y + LH, bg);
    LCD_ShowString(4, y + 1, (u8*)str, fg, bg, SZ, 0);
}

/* ================================================================
 * 主菜单
 * y=0..21   标题 "RFID Wallet"
 * y=26..43  K1: Init Wallet
 * y=46..63  K2: Add/Sub Value
 * y=66..83  K3: Query Balance
 * y=105..   hint
 * ================================================================ */
void UI_DrawMain(void)
{
    page_start("RFID Wallet", UI_HDR_BG);
    row(26,  "K1: Init Wallet",   UI_TXT,  UI_BG);
    row(46,  "K2: Add/Sub Value", UI_TXT,  UI_BG);
    row(66,  "K3: Query Balance", UI_TXT,  UI_BG);
    LCD_DrawLine(0, 92, LCD_W-1, 92, 0xC618);
    row(96,  "Press key to start", UI_HINT, UI_BG);
}

/* ================================================================
 * 初始化 - 等待刷卡
 * ================================================================ */
void UI_DrawInitPrompt(void)
{
    page_start("Init Wallet", 0x0400);
    row(28, "Reset balance=0", UI_TXT, UI_BG);
    row(48, "Place card now!", UI_TXT, UI_BG);
    /* 蓝色提示框 */
    LCD_Fill(4, 72, LCD_W-4, 94, UI_SEL_BG);
    LCD_ShowString(6, 76, (u8*)">> Waiting...", WHITE, UI_SEL_BG, SZ, 0);
}

/* ================================================================
 * 初始化 - 结果
 * ================================================================ */
void UI_DrawInitResult(u8 ok)
{
    page_start("Init Wallet", 0x0400);
    if(ok)
    {
        LCD_Fill(4, 30, LCD_W-4, 76, UI_GRN_BG);
        LCD_ShowString(14, 43, (u8*)"SUCCESS!", WHITE, UI_GRN_BG, SZ, 0);
        row(82, "Balance = 0.00Y", UI_TXT, UI_BG);
    }
    else
    {
        LCD_Fill(4, 30, LCD_W-4, 76, UI_RED_BG);
        LCD_ShowString(20, 43, (u8*)"FAILED!", WHITE, UI_RED_BG, SZ, 0);
        row(82, "Card error!", 0xC000, UI_BG);
    }
    LCD_DrawLine(0, 108, LCD_W-1, 108, 0xC618);
    row(110, "Any key: back", UI_HINT, UI_BG);
}

/* ================================================================
 * 增减值 - 选择增/减
 * y=26..43  K1: ADD Value  (选中=蓝底白字  未选=白底黑字)
 * y=48..65  K2: SUB Value
 * y=86..103 K3: Confirm
 * y=108..   K1/K2: Switch
 * ================================================================ */
void UI_DrawWalletSelect(u8 is_add)
{
    page_start("Add/Sub Value", 0xC600);

    if(is_add)
    {
        LCD_Fill(0, 26, LCD_W, 44, UI_SEL_BG);
        LCD_ShowString(4, 28, (u8*)"K1: ADD Value", UI_SEL_FG, UI_SEL_BG, SZ, 0);
        LCD_Fill(0, 48, LCD_W, 66, UI_BG);
        LCD_ShowString(4, 50, (u8*)"K2: SUB Value", UI_TXT,    UI_BG,     SZ, 0);
    }
    else
    {
        LCD_Fill(0, 26, LCD_W, 44, UI_BG);
        LCD_ShowString(4, 28, (u8*)"K1: ADD Value", UI_TXT,    UI_BG,     SZ, 0);
        LCD_Fill(0, 48, LCD_W, 66, UI_SEL_BG);
        LCD_ShowString(4, 50, (u8*)"K2: SUB Value", UI_SEL_FG, UI_SEL_BG, SZ, 0);
    }

    LCD_DrawLine(0, 74, LCD_W-1, 74, 0xC618);
    row(78,  "K1/K2: Switch",  UI_HINT, UI_BG);
    row(98,  "K3: Confirm",    UI_TXT,  UI_BG);
}

/* ================================================================
 * 增减值 - 选择金额
 * 4个选项各占22px行高
 * y=24,46,68,90
 * ================================================================ */
void UI_DrawAmountSelect(u8 is_add, u8 idx)
{
    u8   i;
    u8   buf[18];
    u16  hc = is_add ? 0x0400 : 0xC000;

    page_start(is_add ? "Add: Amount" : "Sub: Amount", hc);

    for(i = 0; i < AMOUNT_LEVELS; i++)
    {
        u16 y = 24 + i * 22;
        sprintf((char*)buf, "%c %s", (i == idx) ? '>' : ' ', AMT_STR[i]);
        if(i == idx)
        {
            LCD_Fill(0, y, LCD_W, y + 20, UI_SEL_BG);
            LCD_ShowString(4, y + 2, buf, UI_SEL_FG, UI_SEL_BG, SZ, 0);
        }
        else
        {
            LCD_Fill(0, y, LCD_W, y + 20, UI_BG);
            LCD_ShowString(4, y + 2, buf, UI_TXT, UI_BG, SZ, 0);
        }
    }
    /* y=112..127 底部提示 */
    LCD_DrawLine(0, 112, LCD_W-1, 112, 0xC618);
    LCD_Fill(0, 113, LCD_W, LCD_H, UI_BG);
    LCD_ShowString(2, 114, (u8*)"K1/K2:Move K3:OK", UI_HINT, UI_BG, SZ, 0);
}

/* ================================================================
 * 增减值 - 等待刷卡
 * ================================================================ */
void UI_DrawSwipeCard(u8 is_add, s32 amount)
{
    u8   buf[20];
    u16  hc    = is_add ? 0x0400 : 0xC000;
    u16  amt_c = is_add ? UI_AMT_ADD : UI_AMT_SUB;

    page_start(is_add ? "Add Value" : "Sub Value", hc);

    row(28, "Amount:", UI_TXT, UI_BG);

    fmt_money(amount, buf);
    /* 金额大字显示 */
    LCD_Fill(0, 48, LCD_W, 82, UI_BG);
    LCD_ShowString(4, 50, buf, amt_c, UI_BG, SZB, 0);

    /* 蓝色提示框 */
    LCD_Fill(4, 88, LCD_W-4, 110, UI_SEL_BG);
    LCD_ShowString(6, 92, (u8*)">> Place card <<", WHITE, UI_SEL_BG, SZ, 0);
}

/* ================================================================
 * 增减值 - 结果
 * ================================================================ */
void UI_DrawWalletResult(u8 ok, u8 is_add, s32 amount, s32 balance)
{
    u8   buf[20];
    u16  hc    = is_add ? 0x0400 : 0xC000;
    u16  amt_c = is_add ? UI_AMT_ADD : UI_AMT_SUB;

    page_start(is_add ? "Add Complete" : "Sub Complete", hc);

    if(ok)
    {
        /* 操作金额 */
        fmt_money(amount, buf);
        LCD_Fill(0, 24, LCD_W, 56, UI_BG);
        LCD_ShowString(4, 26, buf, amt_c, UI_BG, SZB, 0);

        LCD_DrawLine(0, 60, LCD_W-1, 60, 0xC618);
        row(64, "New Balance:", UI_TXT, UI_BG);

        /* 余额大字 */
        fmt_money(balance, buf);
        LCD_Fill(0, 84, LCD_W, 116, UI_BG);
        LCD_ShowString(4, 86, buf, 0x0400, UI_BG, SZB, 0);
    }
    else
    {
        LCD_Fill(4, 30, LCD_W-4, 90, UI_RED_BG);
        LCD_ShowString(20, 48, (u8*)"FAILED!", WHITE, UI_RED_BG, SZB, 0);
        row(96, "Any key: back", UI_HINT, UI_BG);
    }

    if(ok)
    {
        LCD_DrawLine(0, 118, LCD_W-1, 118, 0xC618);
        row(120, "Any key:back", UI_HINT, UI_BG);
    }
}

/* ================================================================
 * 查询 - 等待刷卡
 * ================================================================ */
void UI_DrawQuery(void)
{
    page_start("Query Balance", 0x4A49);
    row(28, "Read card balance", UI_TXT, UI_BG);
    LCD_Fill(4, 52, LCD_W-4, 74, UI_SEL_BG);
    LCD_ShowString(6, 56, (u8*)">> Place card <<", WHITE, UI_SEL_BG, SZ, 0);
    row(80, "Waiting...", UI_HINT, UI_BG);
}

/* ================================================================
 * 查询 - 显示余额
 * ================================================================ */
void UI_DrawBalance(u8 ok, s32 balance)
{
    u8 buf[20];

    page_start("Query Balance", 0x4A49);

    if(ok)
    {
        row(26, "Current Balance:", UI_TXT, UI_BG);

        fmt_money(balance, buf);
        /* 余额大字 + 蓝色背景框 */
        LCD_Fill(4, 46, LCD_W-4, 90, 0x04FF);
        LCD_ShowString(6, 54, buf, WHITE, 0x04FF, SZB, 0);

        LCD_Fill(4, 96, LCD_W-4, 112, UI_GRN_BG);
        LCD_ShowString(20, 100, (u8*)"Card  OK", WHITE, UI_GRN_BG, SZ, 0);
    }
    else
    {
        LCD_Fill(4, 30, LCD_W-4, 90, UI_RED_BG);
        LCD_ShowString(20, 48, (u8*)"FAILED!", WHITE, UI_RED_BG, SZB, 0);
        row(96, "Read error!", 0xC000, UI_BG);
    }

    LCD_DrawLine(0, 116, LCD_W-1, 116, 0xC618);
    row(118, "Any key: back", UI_HINT, UI_BG);
}

/* ================================================================
 * 超时提示
 * ================================================================ */
void UI_DrawTimeout(void)
{
    page_start("Timeout!", 0xC000);
    LCD_Fill(4, 30, LCD_W-4, 90, UI_RED_BG);
    LCD_ShowString(4, 46, (u8*)"No card found!", WHITE, UI_RED_BG, SZ, 0);
    LCD_DrawLine(0, 108, LCD_W-1, 108, 0xC618);
    row(110, "Any key: back", UI_HINT, UI_BG);
}
