/*
 * tests/pin21_test/main.c — 不用電表，檢查 RD2（第 21 腳，模組 1 第 3 條線）
 *
 * 測試時先把第 3 孔的電線拔掉，10k 上拉電阻留著。看三顆過關燈：
 *   RE0（第  8 腳）亮 → 正常：放開後會被上拉電阻拉回高電位
 *   RE1（第  9 腳）亮 → 推得高，但放開後拉不回來：上拉電阻沒接好（或腳位漏電）
 *   RE2（第 10 腳）亮 → 連 PIC 自己都推不高：短路到 GND，或腳位壞了
 *
 * 這是獨立的小程式，不會和主專案一起編譯（主專案只編譯根目錄的 *.c）。
 */
#include <xc.h>

#pragma config OSC = INTIO67   /* 內部振盪器，RA6/RA7 當一般 I/O */
#pragma config WDT = OFF
#pragma config LVP = OFF
#pragma config PBADEN = OFF
#pragma config MCLRE = ON
#pragma config XINST = OFF

#define _XTAL_FREQ 4000000UL   /* 只有這個獨立測試可以用 __delay，遊戲模組不行 */

void main(void)
{
    unsigned char can_drive_high;
    unsigned char has_pullup;

    OSCCON = 0x62;             /* 內部振盪器 4 MHz */
    ADCON1 = 0x0F;             /* 全部數位 */
    CMCON = 0x07;              /* 關掉比較器 */
    LATE = 0;
    TRISE = 0;                 /* RE0~RE2 輸出（順便關掉 RD 的並列埠模式） */

    /* 開機先三顆全亮 1 秒：確認燈本身是好的 */
    LATE = 0x07;
    __delay_ms(1000);
    LATE = 0;

    while (1) {
        /* 測試一：推高，邊推邊讀。只推幾微秒，就算短路也不會過熱 */
        LATDbits.LATD2 = 1;
        TRISDbits.TRISD2 = 0;          /* 改成輸出 */
        __delay_us(5);
        can_drive_high = PORTDbits.RD2;

        /* 測試二：先拉低，再放開變回輸入，等 1ms。
         * 有上拉電阻 → 會被拉回 1；沒有 → 沒人拉它，停在 0 */
        LATDbits.LATD2 = 0;
        __delay_us(5);
        TRISDbits.TRISD2 = 1;          /* 放開 */
        __delay_ms(1);
        has_pullup = PORTDbits.RD2;

        if (has_pullup)          LATE = 0x01;   /* RE0：正常 */
        else if (can_drive_high) LATE = 0x02;   /* RE1：沒有上拉 */
        else                     LATE = 0x04;   /* RE2：短路或壞掉 */

        __delay_ms(50);
    }
}
