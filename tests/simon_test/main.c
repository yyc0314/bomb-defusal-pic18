/*
 * tests/simon_test/main.c — 單獨測試模組 2（四色方塊）的硬體，不需要 OLED、START、電線
 *
 * 現象：
 *   沒按按鈕     → 四色 LED 紅藍綠黃「全亮」          （確認 MAX7219 和四顆 LED 都通）
 *   按住某顆按鈕 → 只亮那一色，過關 LED（RE1）也亮   （確認按鈕和顏色對得上）
 *
 * 這是獨立的小程式，不會和主專案一起編譯（主專案只編譯根目錄的 *.c）。
 * 腳位和 bomb.h、max7219.c 一樣。
 */
#include <xc.h>
#include <stdint.h>

#pragma config OSC = INTIO67   /* 內部振盪器，RA6/RA7 當一般 I/O */
#pragma config WDT = OFF       /* 關掉看門狗 */
#pragma config LVP = OFF       /* 關掉低電壓燒錄，RB5（黃按鈕）才能當一般 I/O */
#pragma config PBADEN = OFF    /* PORTB 開機時是數位腳 */
#pragma config MCLRE = ON
#pragma config XINST = OFF

/* MAX7219 的三條線（和 max7219.c 相同） */
#define MAX_DIN   LATCbits.LATC5
#define MAX_CLK   LATCbits.LATC6
#define MAX_LOAD  LATCbits.LATC7

/* 四色 LED 接在 SEG A~D，共陰極接 DIG6（和 max7219.h 相同） */
#define COLOR_RED     0x40
#define COLOR_BLUE    0x20
#define COLOR_GREEN   0x10
#define COLOR_YELLOW  0x08
#define DIG_COLOR_REG 7        /* DIG6 的暫存器位址是 6+1 */

/* 送 16 bit 給 MAX7219：先位址、再資料，最後 LOAD 拉高鎖存 */
static void max_write(uint8_t reg, uint8_t data)
{
    uint16_t word = ((uint16_t)reg << 8) | data;
    MAX_LOAD = 0;
    for (uint8_t i = 0; i < 16; i++) {
        MAX_DIN = (word & 0x8000) ? 1 : 0;   /* 從最高位元開始送 */
        MAX_CLK = 1;                         /* CLK 上升時 MAX7219 讀入 DIN */
        MAX_CLK = 0;
        word <<= 1;
    }
    MAX_LOAD = 1;
}

void main(void)
{
    OSCCON = 0x72;       /* 內部振盪器 8 MHz */
    ADCON1 = 0x0F;       /* 全部數位 I/O（RA1/RA2/RA5/RE1 預設是類比腳） */
    CMCON  = 0x07;       /* 關掉比較器 */

    /* 按鈕：RA1 紅、RA2 藍、RA5 綠、RB5 黃 = 輸入 */
    TRISAbits.TRISA1 = 1;
    TRISAbits.TRISA2 = 1;
    TRISAbits.TRISA5 = 1;
    TRISBbits.TRISB5 = 1;
    INTCON2bits.RBPU = 0;          /* PORTB 內建上拉（黃按鈕用） */

    /* 輸出：RE1 過關 LED、RC5/6/7 接 MAX7219 */
    LATEbits.LATE1 = 0;
    TRISEbits.TRISE1 = 0;
    MAX_LOAD = 1;
    MAX_CLK = 0;
    TRISCbits.TRISC5 = 0;
    TRISCbits.TRISC6 = 0;
    TRISCbits.TRISC7 = 0;

    /* MAX7219 初始化（和 max7219.c 的 MAX7219_Init 相同） */
    max_write(0x0F, 0x00);   /* 關閉測試模式 */
    max_write(0x09, 0x00);   /* 不解碼：每一段自己控制 */
    max_write(0x0B, 0x07);   /* 掃描 DIG0~DIG7 */
    max_write(0x0A, 0x08);   /* 亮度 */
    for (uint8_t d = 1; d <= 8; d++) max_write(d, 0x00);   /* 全部清掉 */
    max_write(0x0C, 0x01);   /* 開始運作 */

    uint8_t shown = 0xFF;    /* 上次送出的值，不一樣才重送 */

    while (1) {
        /* 按鈕低電位觸發：讀到 0 = 按下 */
        uint8_t leds = 0;
        if (PORTAbits.RA1 == 0) leds |= COLOR_RED;
        if (PORTAbits.RA2 == 0) leds |= COLOR_BLUE;
        if (PORTAbits.RA5 == 0) leds |= COLOR_GREEN;
        if (PORTBbits.RB5 == 0) leds |= COLOR_YELLOW;

        LATEbits.LATE1 = (leds != 0);      /* 有按任何一顆，過關 LED 就亮 */
        if (leds == 0) leds = COLOR_RED | COLOR_BLUE | COLOR_GREEN | COLOR_YELLOW;  /* 沒按 = 全亮 */

        if (leds != shown) {
            max_write(DIG_COLOR_REG, leds);
            shown = leds;
        }
    }
}
