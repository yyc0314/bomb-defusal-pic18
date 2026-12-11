/*
 * tests/max_test/main.c — 只測 B 的 MAX7219 通訊（不看按鈕）
 *
 * 現象（正常的話），每 0.5 秒換一次，一直循環：
 *   全暗 → 紅 → 藍 → 綠 → 黃 → 全亮 → 全暗 → ...
 *
 * 判斷方式：
 *   照順序換                → MAX7219 收資料正常
 *   一直全亮、完全不變      → 沒收到資料：檢查 DIN/CLK 有沒有對調、LOAD 有沒有接對
 *   會變，但順序或顏色亂掉  → 有收到但資料錯：接觸不良、線太長、沒共地，或 LED 接錯 SEG
 *
 * 接線：PIC pin 24 (RC5) → MAX7219 pin 1  (DIN)
 *       PIC pin 25 (RC6) → MAX7219 pin 13 (CLK)
 *       PIC pin 26 (RC7) → MAX7219 pin 12 (LOAD)
 *
 * 獨立的小程式，不會和主專案一起編譯。測試程式可以用 __delay_ms。
 */
#include <xc.h>
#include <stdint.h>

#pragma config OSC = INTIO67   /* 內部振盪器，RA6/RA7 當一般 I/O */
#pragma config WDT = OFF       /* 關掉看門狗 */
#pragma config LVP = OFF       /* 關掉低電壓燒錄 */
#pragma config PBADEN = OFF    /* PORTB 開機時是數位腳 */
#pragma config MCLRE = ON
#pragma config XINST = OFF

#define _XTAL_FREQ 8000000

#define MAX_DIN   LATCbits.LATC5
#define MAX_CLK   LATCbits.LATC6
#define MAX_LOAD  LATCbits.LATC7

#define DIG_COLOR_REG 7        /* DIG6 的暫存器位址是 6+1 */

/* 送 16 bit：先位址、再資料，最後 LOAD 拉高鎖存（和 simon_test 一樣） */
static void max_write(uint8_t reg, uint8_t data)
{
    uint16_t word = ((uint16_t)reg << 8) | data;
    MAX_LOAD = 0;
    for (uint8_t i = 0; i < 16; i++) {
        MAX_DIN = (word & 0x8000) ? 1 : 0;
        MAX_CLK = 1;
        MAX_CLK = 0;
        word <<= 1;
    }
    MAX_LOAD = 1;
}

/* 每次都重新初始化：就算上一次收錯（例如誤進測試模式），這次也會被改回來 */
static void max_init(void)
{
    max_write(0x0F, 0x00);   /* 關閉測試模式 */
    max_write(0x09, 0x00);   /* 不解碼 */
    max_write(0x0B, 0x07);   /* 掃描 DIG0~DIG7 */
    max_write(0x0A, 0x08);   /* 亮度 */
    for (uint8_t d = 1; d <= 8; d++) max_write(d, 0x00);   /* 全部清掉 */
    max_write(0x0C, 0x01);   /* 開始運作 */
}

void main(void)
{
    OSCCON = 0x72;       /* 內部振盪器 8 MHz */
    ADCON1 = 0x0F;       /* 全部數位 */
    CMCON  = 0x07;

    MAX_LOAD = 1;
    MAX_CLK = 0;
    MAX_DIN = 0;
    TRISCbits.TRISC5 = 0;
    TRISCbits.TRISC6 = 0;
    TRISCbits.TRISC7 = 0;

    /* 全暗、紅、藍、綠、黃、全亮 */
    const uint8_t steps[6] = { 0x00, 0x40, 0x20, 0x10, 0x08, 0x78 };

    while (1) {
        for (uint8_t i = 0; i < 6; i++) {
            max_init();
            max_write(DIG_COLOR_REG, steps[i]);
            __delay_ms(500);
        }
    }
}
