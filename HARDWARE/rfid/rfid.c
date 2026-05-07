#include "rfid.h"
#include "delay.h"
#include "stm32f10x.h"

u8 rfid_rx_buf[RFID_RX_BUF_LEN];
u8 rfid_rx_cnt  = 0;
u8 rfid_rx_flag = 0;

/* ============================================================
 * USART2 初始化: PA2=TX  PA3=RX
 * ============================================================ */
void RFID_UART_Init(u32 baud)
{
    GPIO_InitTypeDef  G;
    USART_InitTypeDef U;
    NVIC_InitTypeDef  N;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    G.GPIO_Pin   = GPIO_Pin_2;          /* PA2 TX */
    G.GPIO_Mode  = GPIO_Mode_AF_PP;
    G.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &G);

    G.GPIO_Pin  = GPIO_Pin_3;           /* PA3 RX */
    G.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &G);

    U.USART_BaudRate            = baud;
    U.USART_WordLength          = USART_WordLength_8b;
    U.USART_StopBits            = USART_StopBits_1;
    U.USART_Parity              = USART_Parity_No;
    U.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    U.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &U);

    N.NVIC_IRQChannel                   = USART2_IRQn;
    N.NVIC_IRQChannelPreemptionPriority = 2;
    N.NVIC_IRQChannelSubPriority        = 0;
    N.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&N);

    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART2, ENABLE);
}

/* USART2 接收中断 */
void USART2_IRQHandler(void)
{
    if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        u8 d = (u8)USART_ReceiveData(USART2);
        if(rfid_rx_cnt < RFID_RX_BUF_LEN)
            rfid_rx_buf[rfid_rx_cnt++] = d;
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}

/* ============================================================
 * 校验计算: Buf[0]^Buf[1]^...^Buf[len-2] 取反 -> Buf[len-1]
 * 手册第9章
 * ============================================================ */
void RFID_TxCheckSum(u8 *buf, u8 len)
{
    u8 i, cs = 0;
    for(i = 0; i < (u8)(len - 1); i++) cs ^= buf[i];
    buf[len - 1] = ~cs;
}

/* 验证应答包校验: 返回RFID_OK=正确 */
u8 RFID_RxVerify(u8 *buf, u8 len)
{
    u8 i, cs = 0;
    for(i = 0; i < (u8)(len - 1); i++) cs ^= buf[i];
    cs = ~cs;
    return (cs == buf[len - 1]) ? RFID_OK : RFID_ERR;
}

/* ============================================================
 * 发送字节流
 * ============================================================ */
void RFID_SendBytes(u8 *buf, u8 len)
{
    u8 i;
    for(i = 0; i < len; i++)
    {
        while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, buf[i]);
    }
}

/* ============================================================
 * 等待应答: 先清空缓冲, 轮询timeout_ms毫秒
 * 返回RFID_OK=收到数据  RFID_TIMEOUT=超时
 * ============================================================ */
u8 RFID_WaitResponse(u32 timeout_ms)
{
    u32 t;
    rfid_rx_cnt  = 0;
    rfid_rx_flag = 0;
    for(t = 0; t < timeout_ms; t++)
    {
        delay_ms(1);
        if(rfid_rx_cnt > 0)
        {
            delay_ms(50);   /* 等整帧收完 */
            rfid_rx_flag = 1;
            return RFID_OK;
        }
    }
    return RFID_TIMEOUT;
}

/* ============================================================
 * 3.1 读卡号命令: 0xA1
 *
 * 发送(8字节):
 *   01 08 A1 20 00 [BEEP] 00 [CS]
 *   [0]=CMD_TYPE [1]=LEN=08 [2]=CMD=A1 [3]=ADDR=20
 *   [4]=保留00  [5]=状态提示(蜂鸣) [6]=保留00 [7]=CS
 *
 * 应答成功(12字节):
 *   01 0C A1 20 00 [卡类型2B] [卡号4B] [CS]
 *   [0]  [1]  [2] [3] [4]   [5][6]    [7][8][9][10] [11]
 *
 * 应答失败(8字节):
 *   01 08 A1 20 01 00 00 76
 * ============================================================ */
u8 RFID_ReadUID(u8 *uid)
{
    u8 pkt[8];
    u8 plen;

    pkt[0] = RFID_CMD_TYPE; /* 01 */
    pkt[1] = 0x08;          /* 包长8 */
    pkt[2] = CMD_READ_UID;  /* A1 */
    pkt[3] = RFID_ADDR;     /* 20 */
    pkt[4] = 0x00;          /* 保留 */
    pkt[5] = BEEP_ON;       /* 蜂鸣提示 */
    pkt[6] = 0x00;          /* 保留 */
    RFID_TxCheckSum(pkt, 8);

    RFID_SendBytes(pkt, 8);

    if(RFID_WaitResponse(500) == RFID_TIMEOUT) return RFID_TIMEOUT;

    plen = rfid_rx_buf[1];

    /* 应答包基本校验 */
    if(rfid_rx_cnt < plen)              return RFID_ERR;
    if(rfid_rx_buf[0] != RFID_CMD_TYPE) return RFID_ERR;
    if(rfid_rx_buf[2] != CMD_READ_UID)  return RFID_ERR;
    if(rfid_rx_buf[4] != 0x00)          return RFID_ERR; /* status=01失败 */
    if(RFID_RxVerify(rfid_rx_buf, plen) != RFID_OK) return RFID_ERR;

    /* 成功: buf[5..6]=卡类型(04 00), buf[7..10]=4字节卡号 */
    if(uid != 0)
    {
        uid[0] = rfid_rx_buf[7];
        uid[1] = rfid_rx_buf[8];
        uid[2] = rfid_rx_buf[9];
        uid[3] = rfid_rx_buf[10];
    }
    return RFID_OK;
}

/* ============================================================
 * 内部辅助: s32 -> 4字节小端
 * ============================================================ */
static void s32ToLE(s32 val, u8 *out)
{
    u32 v = (u32)val;
    out[0] = (u8)(v & 0xFF);
    out[1] = (u8)((v >> 8)  & 0xFF);
    out[2] = (u8)((v >> 16) & 0xFF);
    out[3] = (u8)((v >> 24) & 0xFF);
}

static s32 LEtos32(u8 *in)
{
    return (s32)((u32)in[0]
              | ((u32)in[1] << 8)
              | ((u32)in[2] << 16)
              | ((u32)in[3] << 24));
}

/* ============================================================
 * 钱包命令通用发送/接收
 * 适用于: A6(初始化) A7(减值) A8(加值)
 *
 * 发送(11字节):
 *   01 0B [CMD] 20 [BLOCK] [BEEP] [VALUE_LE4] [CS]
 *   [0]  [1]   [2] [3]    [4]    [5]   [6][7][8][9]  [10]
 *
 * 应答成功(10字节):
 *   01 0A [CMD] 20 00 [VALUE_LE4] [CS]
 *   [0]  [1]   [2] [3][4]  [5..8]  [9]
 *
 * 应答失败(8字节):
 *   01 08 [CMD] 20 [01或03] 00 00 [CS]
 * ============================================================ */
static u8 RFID_WalletCmd(u8 cmd, u8 block, s32 value, s32 *ret_val)
{
    u8 pkt[11];
    u8 plen;

    pkt[0] = RFID_CMD_TYPE;
    pkt[1] = 0x0B;          /* 包长11 */
    pkt[2] = cmd;
    pkt[3] = RFID_ADDR;
    pkt[4] = block;
    pkt[5] = BEEP_ON;       /* 操作提示 */
    s32ToLE(value, &pkt[6]);
    RFID_TxCheckSum(pkt, 11);

    RFID_SendBytes(pkt, 11);

    if(RFID_WaitResponse(1000) == RFID_TIMEOUT) return RFID_TIMEOUT;

    plen = rfid_rx_buf[1];

    if(rfid_rx_cnt < plen)             return RFID_ERR;
    if(rfid_rx_buf[0] != RFID_CMD_TYPE) return RFID_ERR;
    if(rfid_rx_buf[2] != cmd)           return RFID_ERR;
    /* status: 00=成功, 01=失败, 03=操作成功但读余额失败 */
    if(rfid_rx_buf[4] != 0x00 && rfid_rx_buf[4] != 0x03) return RFID_ERR;
    if(RFID_RxVerify(rfid_rx_buf, plen) != RFID_OK) return RFID_ERR;

    /* 成功(10字节包)时buf[5..8]是返回的钱包值 */
    if(ret_val != 0 && plen >= 10)
        *ret_val = LEtos32(&rfid_rx_buf[5]);

    return RFID_OK;
}

/* ============================================================
 * 3.9 钱包余额查询: 0xA9
 *
 * 发送(8字节):
 *   01 08 A9 20 [BLOCK] [BEEP] 00 [CS]
 *   [0]  [1]   [2] [3]  [4]    [5] [6] [7]
 *
 * 应答成功(10字节):
 *   01 0A A9 20 00 [VALUE_LE4] [CS]
 *   [0]  [1]  [2] [3][4]  [5..8] [9]
 *
 * 应答失败(8字节):
 *   01 08 A9 20 01 00 00 [CS]
 * ============================================================ */
static u8 RFID_QueryCmd(u8 block, s32 *balance)
{
    u8 pkt[8];
    u8 plen;

    pkt[0] = RFID_CMD_TYPE;
    pkt[1] = 0x08;          /* 包长8 */
    pkt[2] = CMD_QUERY;     /* A9 */
    pkt[3] = RFID_ADDR;
    pkt[4] = block;
    pkt[5] = BEEP_OFF;      /* 查询不提示 */
    pkt[6] = 0x00;
    RFID_TxCheckSum(pkt, 8);

    RFID_SendBytes(pkt, 8);

    if(RFID_WaitResponse(800) == RFID_TIMEOUT) return RFID_TIMEOUT;

    plen = rfid_rx_buf[1];

    if(rfid_rx_cnt < plen)              return RFID_ERR;
    if(rfid_rx_buf[0] != RFID_CMD_TYPE) return RFID_ERR;
    if(rfid_rx_buf[2] != CMD_QUERY)     return RFID_ERR;
    if(rfid_rx_buf[4] != 0x00)          return RFID_ERR;
    if(RFID_RxVerify(rfid_rx_buf, plen) != RFID_OK) return RFID_ERR;

    /* buf[5..8]=4字节余额(小端) */
    if(balance != 0)
        *balance = LEtos32(&rfid_rx_buf[5]);

    return RFID_OK;
}

/* ============================================================
 * 对外钱包接口
 * ============================================================ */

u8 RFID_InitWallet(s32 init_val)
{
    return RFID_WalletCmd(CMD_INIT_WALLET, WALLET_BLOCK, init_val, 0);
}

u8 RFID_QueryBalance(s32 *balance)
{
    return RFID_QueryCmd(WALLET_BLOCK, balance);
}

u8 RFID_Increment(s32 amount)
{
    return RFID_WalletCmd(CMD_INCREMENT, WALLET_BLOCK, amount, 0);
}

u8 RFID_Decrement(s32 amount)
{
    return RFID_WalletCmd(CMD_DECREMENT, WALLET_BLOCK, amount, 0);
}
