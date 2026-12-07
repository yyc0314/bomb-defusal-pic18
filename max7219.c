/*
 * max7219.c — 用 3 支 GPIO 模擬 SPI（bit-bang）送資料給 MAX7219
 * ------------------------------------------------------------
 * MAX7219 每次收 16 bit：前 8 bit = 暫存器位址，後 8 bit = 資料。
 *   1. LOAD 拉低
 *   2. 從最高位元開始，每個 bit：放到 DIN → CLK 拉高（MAX7219 在此讀取）→ CLK 拉低
 *   3. LOAD 拉高 → 資料鎖存生效
 */
#include "bomb.h"
#include "max7219.h"

#define MAX_DIN   LATCbits.LATC5
#define MAX_CLK   LATCbits.LATC6
#define MAX_LOAD  LATCbits.LATC7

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
        MAX_CLK = 1;
        MAX_CLK = 0;
        b <<= 1;
    }
}

void MAX7219_Write(uint8_t reg, uint8_t data)
{
    MAX_LOAD = 0;
    shift_byte(reg);
    shift_byte(data);
    MAX_LOAD = 1;
}

void MAX7219_SetRaw(uint8_t digit, uint8_t segments)
{
    MAX7219_Write(digit + 1, segments);   /* DIG0 的暫存器位址是 0x01 */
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
        MAX7219_SetRaw(d, 0x00);
}

void MAX7219_Init(void)
{
    MAX_LOAD = 1;
    MAX_CLK = 0;
    MAX7219_Write(REG_TEST, 0x00);       /* 關閉測試模式 */
    MAX7219_Write(REG_DECODE, 0x00);     /* 全部 no-decode：自己決定每一段亮不亮 */
    MAX7219_Write(REG_SCANLIMIT, 0x07);  /* 掃描 DIG0~DIG7（DIG6 有用到，所以要掃到 7） */
    MAX7219_Write(REG_INTENSITY, 0x08);  /* 亮度 0~15 */
    MAX7219_ClearAll();
    MAX7219_Write(REG_SHUTDOWN, 0x01);   /* 正常運作 */
}
