/*
 * tests/io_test/main.c — 按鈕檢查：每顆按鈕對應一顆燈
 *
 * 按住按鈕 → 對應的燈亮；放開 → 滅
 *   紅   (RA1, pin 3)  → 模組 1 過關燈 RE0 (pin 8)
 *   藍   (RA2, pin 4)  → 模組 2 過關燈 RE1 (pin 9)
 *   綠   (RA5, pin 7)  → 模組 3 過關燈 RE2 (pin 10)
 *   黃   (RB5, pin 38) → 模組 4 過關燈 RD6 (pin 29)
 *   提交 (RA3, pin 5)  → 摩斯燈 RC0 (pin 15)
 *
 * 判斷方式：
 *   沒按就亮       → 那支腳讀到 0：上拉電阻沒接（浮接），或被接到 GND
 *   按了也不亮     → 按鈕沒接到那支腳，或按鈕另一端沒接 GND
 *   按一顆亮兩顆   → 兩條線碰在一起
 *
 * 獨立的小程式，不會和主專案一起編譯。兩顆 MAX7219 都不送資料（應該全暗）。
 */
#include <xc.h>

#pragma config OSC = INTIO67   /* 內部振盪器，RA6/RA7 當一般 I/O */
#pragma config WDT = OFF       /* 關掉看門狗 */
#pragma config LVP = OFF       /* 關掉低電壓燒錄，RB5 才能當一般 I/O */
#pragma config PBADEN = OFF    /* PORTB 開機時是數位腳 */
#pragma config MCLRE = ON      /* MCLR 腳當 reset 用 */
#pragma config XINST = OFF

void main(void)
{
    OSCCON = 0x72;       /* 內部振盪器 8 MHz */
    ADCON1 = 0x0F;       /* 全部數位 */
    CMCON  = 0x07;       /* 關掉比較器 */

    /* 腳位方向跟主程式 system.c 一樣 */
    TRISA = 0b00101111;
    TRISB = 0b11111110;
    TRISC = 0b00011010;
    TRISD = 0b10111111;
    TRISE = 0b00000000;
    INTCON2bits.RBPU = 0;   /* PORTB 內建上拉（RB5 黃） */

    LATA = 0; LATB = 0; LATC = 0; LATD = 0; LATE = 0;
    LATCbits.LATC7 = 1;     /* B 的 MAX7219 LOAD 拉高 = 不收資料 */
    LATAbits.LATA6 = 1;     /* D 的 MAX7219 LOAD 拉高 = 不收資料 */

    while (1) {
        /* 按下 = 讀到 0，所以用 ! 反過來：按下 → 燈 = 1 */
        LATEbits.LATE0 = !PORTAbits.RA1;   /* 紅 */
        LATEbits.LATE1 = !PORTAbits.RA2;   /* 藍 */
        LATEbits.LATE2 = !PORTAbits.RA5;   /* 綠 */
        LATDbits.LATD6 = !PORTBbits.RB5;   /* 黃 */
        LATCbits.LATC0 = !PORTAbits.RA3;   /* 提交 */
    }
}
