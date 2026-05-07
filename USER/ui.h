#ifndef __UI_H
#define __UI_H

#include "sys.h"
#include "lcd.h"

/* 状态机 */
typedef enum {
    UI_STATE_MAIN = 0,
    UI_STATE_INIT,
    UI_STATE_WALLET,
    UI_STATE_QUERY,
    UI_STATE_RESULT,
} UI_State_t;

typedef enum {
    WALLET_SELECT = 0,
    WALLET_AMOUNT,
    WALLET_SWIPE,
    WALLET_RESULT,
} Wallet_SubState_t;

#define AMOUNT_LEVELS  4
extern const s32 AMOUNT_TABLE[AMOUNT_LEVELS];

/* 颜色定义 (白底方案) */
#define UI_BG       WHITE       /* 全局背景: 白色 */
#define UI_HDR_BG   0x4A49      /* 标题背景: 深灰蓝 */
#define UI_HDR_FG   WHITE       /* 标题文字: 白色   */
#define UI_TXT      BLACK       /* 正文文字: 黑色   */
#define UI_SEL_BG   0x04FF      /* 选中项背景: 蓝色 */
#define UI_SEL_FG   WHITE       /* 选中项文字: 白色 */
#define UI_GRN_BG   0x0660      /* 成功色背景       */
#define UI_RED_BG   0xC000      /* 失败/减值背景    */
#define UI_AMT_ADD  0x0400      /* 增值金额颜色     */
#define UI_AMT_SUB  0xC000      /* 减值金额颜色     */
#define UI_HINT     0x8410      /* 提示文字: 深灰   */

void UI_DrawMain(void);
void UI_DrawInitPrompt(void);
void UI_DrawInitResult(u8 ok);
void UI_DrawWalletSelect(u8 is_add);
void UI_DrawAmountSelect(u8 is_add, u8 idx);
void UI_DrawSwipeCard(u8 is_add, s32 amount);
void UI_DrawWalletResult(u8 ok, u8 is_add, s32 amount, s32 balance);
void UI_DrawQuery(void);
void UI_DrawBalance(u8 ok, s32 balance);
void UI_DrawTimeout(void);

#endif
