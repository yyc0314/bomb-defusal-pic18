/*
 * system.c — 時脈、腳位方向、ADC、Timer0 中斷、millis()、防彈跳
 */
#include "bomb.h"

/* volatile：告訴編譯器「這個變數會被中斷偷偷改掉」，
 * 每次都要真的去記憶體讀，不可以把舊值暫存在暫存器裡。 */
static volatile uint32_t sys_tick_ms = 0;

/* ------------------------------------------------------------
 * Timer0 設定：每 1ms 中斷一次
 * ------------------------------------------------------------
 * 指令時脈 Fcy = 32MHz / 4 = 8MHz
 * 預除器 1:32 → Timer0 每秒數 8MHz/32 = 250,000 下
 * 1ms 要數 250 下。8-bit 計數器數到 256 溢位，
 * 所以從 256-250 = 6 開始數 → 數 250 下剛好 1ms。
 */
#define TMR0_RELOAD 6

void __interrupt() isr(void)
{
    if (INTCONbits.TMR0IF) {
        TMR0L = TMR0_RELOAD;
        INTCONbits.TMR0IF = 0;   /* 清旗標，不然會一直重複進中斷 */
        sys_tick_ms++;
    }
}

/* 為什麼不能直接讀 sys_tick_ms？
 * PIC18 是 8 位元 CPU，讀 32 位元變數要分 4 次讀（一次 1 byte）。
 * 如果讀到一半剛好中斷進來把它 +1（例如 0x000000FF → 0x00000100），
 * 就可能讀到 0x000001FF 這種錯誤的值。
 * 所以讀的時候先暫停 Timer0 中斷，讀完再打開。
 * （中斷旗標還是會被設起來，打開後馬上補做，不會漏掉任何一毫秒） */
uint32_t millis(void)
{
    uint32_t t;
    INTCONbits.TMR0IE = 0;
    t = sys_tick_ms;
    INTCONbits.TMR0IE = 1;
    return t;
}

void System_Init(void)
{
    /* --- 1. 時脈：內部 8MHz，開 PLL → 32MHz --- */
    OSCCON = 0x70;               /* IRCF = 111 → 8MHz */
    OSCTUNEbits.PLLEN = 1;       /* ×4 */
    while (!OSCCONbits.IOFS);    /* 等振盪器穩定 */

    /* --- 2. 類比/數位：只留 AN0（摩斯旋鈕）當類比，其餘全數位 ---
     * PCFG = 1110 → 只有 AN0 是類比
     * ★ 沒設這行，RA1~RA5、RE0~RE2、RB0~RB4 都會讀到 0，按鈕全失效 */
    ADCON1 = 0x0E;
    CMCON  = 0x07;               /* 關掉比較器 */

    /* --- 3. 腳位方向 TRIS：1 = 輸入(Input)，0 = 輸出(Output) ---
     * 沒用到的腳設成輸出低電位，避免浮接亂跳 */
    /*           76543210 */
    TRISA = 0b00101111; /* RA0 旋鈕, RA1 紅, RA2 藍, RA3 提交, RA5 綠 = 輸入；RA6 記憶模組 MAX7219 的 LOAD = 輸出 */
    TRISB = 0b11111110; /* RB1/RB2/RB3 電線, RB4 START, RB5 黃 = 輸入；RB6/7 燒錄器保持輸入；RB0 沒用到 = 輸出 */
    TRISC = 0b00011010; /* RC1 記憶鈕4, RC3/RC4 I2C = 輸入；RC0 摩斯燈, RC2 蜂鳴器, RC5~7 MAX7219 = 輸出 */
    TRISD = 0b10111111; /* RD0/1/3 電線, RD4/5/7 記憶鈕 = 輸入；RD2 不用了（可能壞掉），保持輸入；RD6 過關燈 = 輸出 */
    TRISE = 0b00000000; /* RE0~2 過關燈 = 輸出 */

    /* PORTB 內建弱上拉（RB 設成輸入的腳才有效）。RBPU 是「寫 0 才開啟」。
     * 替代 RB4 START、RB1/RB2/RB3 電線的外接 10k；跟外接電阻並聯也沒關係 */
    INTCON2bits.RBPU = 0;

    LATA = 0; LATB = 0; LATC = 0; LATD = 0; LATE = 0;

    /* --- 4. ADC（給模組 3 讀可變電阻） ---
     * ADCON2：右對齊、20 TAD 取樣時間、Fosc/64 */
    ADCON2 = 0xBE;
    ADCON0 = 0x01;               /* 選 AN0，開啟 ADC */

    /* --- 5. Timer0：8-bit、預除 1:32 --- */
    T0CON = 0b11000100;          /* TMR0ON=1, T08BIT=1, 內部時脈, PSA=0, T0PS=100(1:32) */
    TMR0L = TMR0_RELOAD;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    INTCONbits.GIE = 1;          /* 打開全域中斷 → 從這裡開始 millis() 會走 */
}

/* 讀一次 AN0（約 62µs，很短，不算卡住）
 * TAD = 64 / 32MHz = 2µs；取樣 20 TAD（40µs）+ 轉換 11 TAD（22µs）= 62µs */
uint16_t ADC_ReadAN0(void)
{
    ADCON0bits.GO = 1;
    while (ADCON0bits.GO);
    return ((uint16_t)ADRESH << 8) | ADRESL;   /* 0~1023 */
}

/* ------------------------------------------------------------
 * 防彈跳
 * ------------------------------------------------------------
 * 按鈕按下去的瞬間，金屬片會彈跳，讀到 0101100 這種亂跳的值。
 * 做法：原始值要「連續 20ms 都沒變」才算真的變了。
 */
void Debounce_Init(Debounce *d, uint8_t raw)
{
    d->stable = raw;
    d->last_raw = raw;
    d->changed_at = millis();
}

uint8_t Debounce_Update(Debounce *d, uint8_t raw)
{
    uint32_t now = millis();

    if (raw != d->last_raw) {        /* 還在跳 → 重新計時 */
        d->last_raw = raw;
        d->changed_at = now;
        return DEB_NONE;
    }
    if (raw != d->stable && (now - d->changed_at) >= DEBOUNCE_MS) {
        d->stable = raw;             /* 穩定 20ms 了，確認改變 */
        return raw ? DEB_RELEASED : DEB_PRESSED;
    }
    return DEB_NONE;
}
