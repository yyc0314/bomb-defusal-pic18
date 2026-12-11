/*
 * max7219.c — 用 GPIO 模擬 SPI（bit-bang）送資料給兩顆 MAX7219（共用 DIN/CLK，各自 LOAD）
 * ------------------------------------------------------------
 * MAX7219 每次收 16 bit：前 8 bit = 暫存器位址，後 8 bit = 資料。
 *   1. 要寫的那顆 LOAD 拉低
 *   2. 從最高位元開始，每個 bit：放到 DIN → CLK 拉高（MAX7219 在此讀取）→ CLK 拉低
 *   3. LOAD 拉高 → 資料鎖存生效
 */
#include "bomb.h"
#include "max7219.h"

#define MAX_DIN        LATCbits.LATC5   /* 兩顆共用 */
#define MAX_CLK        LATCbits.LATC6   /* 兩顆共用 */
#define MAX_LOAD_COLOR LATCbits.LATC7   /* 四色方塊（B）那顆 */
#define MAX_LOAD_MEM   LATAbits.LATA6   /* 記憶模組（D）那顆（pin 14）*/

/* 暫存器位址 */
#define REG_DECODE     0x09
#define REG_INTENSITY  0x0A
#define REG_SCANLIMIT  0x0B
#define REG_SHUTDOWN   0x0C
#define REG_TEST       0x0F

/* 數字 0~9 的段碼（bit: DP A B C D E F G） */
static const uint8_t DIGIT_SEG[10] = {
    0x7E, 0x30, 0x6D, 0x79, 0x33, 0x5B, 0x5F, 0x70, 0x7F, 0x7B
};

static void shift_byte(uint8_t b)
{
    for (uint8_t i = 0; i < 8; i++) {
        MAX_DIN = (b & 0x80) ? 1 : 0;
        NOP(); NOP();              /* 讓 DIN 先穩定（每個 NOP = 0.125us） */
        MAX_CLK = 1;
        NOP(); NOP(); NOP(); NOP();  /* CLK 高電位維持久一點：兩塊板子的線比較長，太快會讀錯 */
        MAX_CLK = 0;
        NOP(); NOP();
        b <<= 1;
    }
}

/* 兩顆同時寫：兩條 LOAD 一起拉低，兩顆收到一樣的資料（初始化、全部清除用） */
void MAX7219_Write(uint8_t reg, uint8_t data)
{
    MAX_LOAD_COLOR = 0;
    MAX_LOAD_MEM = 0;
    shift_byte(reg);
    shift_byte(data);
    MAX_LOAD_COLOR = 1;
    MAX_LOAD_MEM = 1;
}

/* 只寫一顆：看 digit 有沒有 MAX_CHIP_MEM，決定拉低哪一條 LOAD */
void MAX7219_SetRaw(uint8_t digit, uint8_t segments)
{
    uint8_t to_mem = (digit & MAX_CHIP_MEM) ? 1 : 0;
    uint8_t reg = (digit & 0x07) + 1;     /* DIG0 的暫存器位址是 0x01 */

    if (to_mem) MAX_LOAD_MEM = 0; else MAX_LOAD_COLOR = 0;
    shift_byte(reg);
    shift_byte(segments);
    if (to_mem) MAX_LOAD_MEM = 1; else MAX_LOAD_COLOR = 1;
}

void MAX7219_SetNumber(uint8_t digit, uint8_t num, uint8_t dp)
{
    uint8_t seg = (num <= 9) ? DIGIT_SEG[num] : 0x00;
    if (dp) seg |= SEG_DP;
    MAX7219_SetRaw(digit, seg);
}

void MAX7219_ClearAll(void)
{
    for (uint8_t d = 0; d < 8; d++)
        MAX7219_Write(d + 1, 0x00);       /* 兩顆的 DIG0~7 一起清掉 */
}

void MAX7219_Init(void)
{
    MAX_LOAD_COLOR = 1;
    MAX_LOAD_MEM = 1;
    MAX_CLK = 0;
    MAX7219_Write(REG_TEST, 0x00);       /* 關閉測試模式 */
    MAX7219_Write(REG_DECODE, 0x00);     /* 全部 no-decode：自己決定每一段亮不亮 */
    MAX7219_Write(REG_SCANLIMIT, 0x07);  /* 掃描 DIG0~DIG7（DIG6 有用到，所以要掃到 7） */
    MAX7219_Write(REG_INTENSITY, 0x08);  /* 亮度 0~15 */
    MAX7219_ClearAll();
    MAX7219_Write(REG_SHUTDOWN, 0x01);   /* 正常運作 */
}
