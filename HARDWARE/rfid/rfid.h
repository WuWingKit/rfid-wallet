#ifndef __RFID_H
#define __RFID_H

#include "sys.h"

/*************************************************************
 * YMC1501 S50 Mifare 高频读写器驱动
 * 协议版本: V1.0.5  (文档 YM-RD-F0003)
 * USART2: PA2=TX, PA3=RX, 9600bps, 8N1
 *
 * 帧格式(上位机发送):
 *   [CMD_TYPE][LEN][CMD][ADDR][...DATA...][CS]
 *   CS = Buf[0]^Buf[1]^...^Buf[LEN-2], 再取反
 *
 * 帧格式(读写器应答):
 *   [CMD_TYPE][LEN][CMD][ADDR][STATUS][...DATA...][CS]
 *************************************************************/

/* 状态码 */
#define RFID_OK         0x00
#define RFID_ERR        0x01
#define RFID_TIMEOUT    0x02
#define RFID_LOW_BAL    0x03
#define RFID_NONE       0xFF    /* 还在等待,内部用 */

/* 命令类型 */
#define RFID_CMD_TYPE   0x01    /* IC卡操作命令 */
#define RFID_ADDR       0x20    /* 读写器默认地址 */

/*
 * 命令码 (验证KEYA)
 * 3.1  读卡号:        0xA1  (无需密钥)
 * 3.3  读数据块:      0xA3  (验KEYA)
 * 3.4  写数据块:      0xA4  (验KEYA)
 * 3.6  初始化钱包:    0xA6  (验KEYA)
 * 3.7  钱包减值:      0xA7  (验KEYA)
 * 3.8  钱包加值:      0xA8  (验KEYA)
 * 3.9  钱包余额查询:  0xA9  (验KEYA)
 */
#define CMD_READ_UID    0xA1
#define CMD_READ_BLOCK  0xA3
#define CMD_WRITE_BLOCK 0xA4
#define CMD_INIT_WALLET 0xA6
#define CMD_DECREMENT   0xA7
#define CMD_INCREMENT   0xA8
#define CMD_QUERY       0xA9

/* 状态提示(蜂鸣器/LED): 第5字节 */
#define BEEP_OFF        0x00
#define BEEP_ON         0x01

/* 钱包使用的块号 (扇区1数据块0 = 绝对块4) */
#define WALLET_BLOCK    4

/* S50每块16字节 */
#define S50_BLOCK_LEN   16

/* 接收缓冲区 */
#define RFID_RX_BUF_LEN  32

extern u8  rfid_rx_buf[RFID_RX_BUF_LEN];
extern u8  rfid_rx_cnt;
extern u8  rfid_rx_flag;

/* 底层 */
void RFID_UART_Init(u32 baud);
void RFID_SendBytes(u8 *buf, u8 len);
u8   RFID_WaitResponse(u32 timeout_ms);
void RFID_TxCheckSum(u8 *buf, u8 len);
u8   RFID_RxVerify(u8 *buf, u8 len);

/* 业务 */
/* 读卡号: uid[4]=4字节卡号(S50)  */
u8 RFID_ReadUID(u8 *uid);

/* 钱包操作 */
u8 RFID_InitWallet(s32 init_val);                    /* 初始化余额 */
u8 RFID_QueryBalance(s32 *balance);                  /* 查询余额   */
u8 RFID_Increment(s32 amount);                       /* 充值       */
u8 RFID_Decrement(s32 amount);                       /* 扣款       */

#endif
