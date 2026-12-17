/*
 * tests/wire_test/main.c — 單獨測試 RD0 電線拔插（不需要 OLED）
 *
 * 接法：RD0 ── 10k 上拉電阻 ── 5V，杜邦線一端插 RD0、另一端接 GND
 *   線插上 → RD0 被拉到 GND → 讀到 0 → RE0 燈「滅」
 *   線拔掉 → 上拉電阻把 RD0 拉高 → 讀到 1 → RE0 燈「亮」
 *
 * 這是獨立的小程式，不會和主專案一起編譯（主專案只編譯根目錄的 *.c）。
 */
#include <xc.h>

#pragma config OSC = INTIO67   /* 內部振盪器，RA6/RA7 當一般 I/O */
#pragma config WDT = OFF       /* 關掉看門狗，不然程式會一直被重置 */
#pragma config LVP = OFF       /* 關掉低電壓燒錄，RB5 才能當一般 I/O */
#pragma config PBADEN = OFF    /* PORTB 開機時是數位腳 */
#pragma config MCLRE = ON      /* MCLR 腳當 reset 用 */
#pragma config XINST = OFF

void main(void)
{
    OSCCON = 0x62;       /* 內部振盪器 4 MHz（這個測試不需要很快） */
    ADCON1 = 0x0F;       /* 所有類比腳改成數位 I/O（RE0 也是類比腳，沒設會讀錯） */
    CMCON = 0x07;        /* 關掉比較器 */

    TRISDbits.TRISD0 = 1;  /* RD0：輸入（電線） */
    LATEbits.LATE0 = 0;
    TRISEbits.TRISE0 = 0;  /* RE0：輸出（LED） */

    while (1) {
        LATEbits.LATE0 = PORTDbits.RD0;   /* 讀到什麼就輸出什麼 */
    }
}
