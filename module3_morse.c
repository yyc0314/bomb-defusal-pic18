/*
 * module3_morse.c — 模組 3【摩斯密碼】（組員 C 負責）
 * ------------------------------------------------------------
 * ★ 這是空殼。組員 C 把自己的程式填進下面的函式即可。
 *
 * 可用的東西（都在 bomb.h）：
 *   LED_MORSE           閃爍 LED（RC0）
 *   PIN_MORSE_SUBMIT    提交按鈕（0 = 按下）
 *   LED_M3_PASS         過關綠燈
 *   ADC_ReadAN0()       讀旋鈕 0~1023（ADC 已經由主控初始化好）
 *   Debounce_*、Trigger_Strike()、millis()、rand()
 *
 * M3_GetFreqKHz() 會被主控每 0.1 秒呼叫一次，回傳值顯示在 OLED 上。
 */
#include "bomb.h"

/* 整合測試用：1 = 假裝已過關，寫好後改成 0 */
#define STUB_AUTO_SOLVE 1

static uint8_t solved;

void M3_Init(void)
{
    solved = STUB_AUTO_SOLVE;
    LED_M3_PASS = solved;
    /* TODO: 隨機選單字、轉成亮滅時間陣列 */
}

void M3_Update(void)
{
    /* TODO: 用 millis() 控制 LED_MORSE 閃爍、讀提交按鈕 */
}

uint8_t M3_IsSolved(void) { return solved; }

void M3_Reset(void)
{
    solved = 0;
    LED_M3_PASS = 0;
    LED_MORSE = 0;
}

/* 範例實作：旋鈕 0~1023 分成 16 檔，每檔 5kHz，從 3.505 MHz 起
 * （注意：這樣最高是 3.580，不是文件寫的 3.600，請組員 C 確認） */
uint16_t M3_GetFreqKHz(void)
{
    uint8_t idx = (uint8_t)(ADC_ReadAN0() >> 6);   /* 1024 / 64 = 16 檔 */
    return 3505 + idx * 5;
}
