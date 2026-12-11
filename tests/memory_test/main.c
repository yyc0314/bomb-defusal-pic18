/*
 * tests/memory_test/main.c — 單獨測試模組 4（記憶）的硬體，不需要 OLED、START、電線
 *
 * 現象：
 *   開機           → 上方單顆顯示 8，下方四位顯示 1 2 3 4
 *   按住按鈕 k     → 下方第 k 位的小數點亮，過關 LED（RD6）也亮
 *   按住按鈕 1 和 4 → MAX7219 測試模式：所有段全亮（不管接線順序，只要電源和三條訊號線通就會亮）
 *
 * 這是獨立的小程式，不會和主專案一起編譯（主專案只編譯根目錄的 *.c）。
 * 腳位和 bomb.h、max7219.c 一樣：DIN = RC5、CLK = RC6、記憶模組那顆的 LOAD = RA6（pin 14）。
 */
#include <xc.h>
#include <stdint.h>

#pragma config OSC = INTIO67   /* 內部振盪器，RA6/RA7 當一般 I/O */
#pragma config WDT = OFF       /* 關掉看門狗 */
#pragma config LVP = OFF       /* 關掉低電壓燒錄，RB3/RB5 才能當一般 I/O */
#pragma config PBADEN = OFF    /* PORTB 開機時是數位腳 */
#pragma config MCLRE = ON
#pragma config XINST = OFF

#define MAX_DIN   LATCbits.LATC5
#define MAX_CLK   LATCbits.LATC6
#define MAX_LOAD  LATAbits.LATA6    /* 記憶模組那顆（pin 14） */

/* 數字 0~9 的段碼（bit: DP A B C D E F G），和 max7219.c 相同 */
static const uint8_t DIGIT_SEG[10] = {
    0x7E, 0x30, 0x6D, 0x79, 0x33, 0x5B, 0x5F, 0x70, 0x7F, 0x7B
};

/* 送 16 bit 給 MAX7219：先位址、再資料，最後 LOAD 拉高鎖存 */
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

void main(void)
{
    OSCCON = 0x72;       /* 內部振盪器 8 MHz */
    ADCON1 = 0x0F;       /* 全部數位 I/O */
    CMCON  = 0x07;       /* 關掉比較器 */

    /* 按鈕：RD4 = 1、RD5 = 2、RD7 = 3、RC1 = 4（輸入，外接 10k 上拉） */
    TRISDbits.TRISD4 = 1;
    TRISDbits.TRISD5 = 1;
    TRISDbits.TRISD7 = 1;
    TRISCbits.TRISC1 = 1;

    /* 輸出：RD6 過關 LED、RC5/RC6/RA6 接 MAX7219；RC7（四色那顆的 LOAD）保持高電位 */
    LATDbits.LATD6 = 0;  TRISDbits.TRISD6 = 0;
    MAX_LOAD = 1;        TRISAbits.TRISA6 = 0;
    MAX_CLK = 0;         TRISCbits.TRISC6 = 0;
                         TRISCbits.TRISC5 = 0;
    LATCbits.LATC7 = 1;  TRISCbits.TRISC7 = 0;

    /* MAX7219 初始化（和 max7219.c 的 MAX7219_Init 相同） */
    max_write(0x0F, 0x00);   /* 關閉測試模式 */
    max_write(0x09, 0x00);   /* 不解碼 */
    max_write(0x0B, 0x07);   /* 掃描 DIG0~DIG7 */
    max_write(0x0A, 0x08);   /* 亮度 */
    for (uint8_t d = 1; d <= 8; d++) max_write(d, 0x00);
    max_write(0x0C, 0x01);   /* 開始運作 */

    uint8_t shown = 0xFF;    /* 上次的按鈕狀態，不一樣才重送 */

    while (1) {
        /* 低電位觸發：讀到 0 = 按下。bit0~3 = 按鈕 1~4 */
        uint8_t btn = 0;
        if (PORTDbits.RD4 == 0) btn |= 0x01;
        if (PORTDbits.RD5 == 0) btn |= 0x02;
        if (PORTDbits.RD7 == 0) btn |= 0x04;
        if (PORTCbits.RC1 == 0) btn |= 0x08;

        LATDbits.LATD6 = (btn != 0);
        if (btn == shown) continue;
        shown = btn;

        max_write(0x0F, (btn == 0x09) ? 0x01 : 0x00);   /* 按住 1 和 4 → 測試模式全亮 */

        max_write(1, DIGIT_SEG[8]);                      /* DIG0：上方顯示 8 */
        for (uint8_t i = 0; i < 4; i++) {
            uint8_t seg = DIGIT_SEG[i + 1];              /* DIG1~4：下方顯示 1 2 3 4 */
            if (btn & (1 << i)) seg |= 0x80;             /* 按住第 i+1 顆 → 小數點亮 */
            max_write(i + 2, seg);
        }
    }
}
