/*
 * module2_simon.c — 模組 2【四色方塊】（組員 B 負責）
 * ------------------------------------------------------------
 * ★ 這是空殼。組員 B 把自己的程式填進下面 4 個函式即可。
 *
 * 可用的東西（都在 bomb.h / max7219.h）：
 *   PIN_BTN_RED / BLUE / GREEN / YELLOW   按鈕（0 = 按下）
 *   LED_M2_PASS                           過關綠燈
 *   MAX7219_SetRaw(MAX_DIG_COLOR, COLOR_RED | COLOR_BLUE)  控制四色燈
 *   Debounce_Init / Debounce_Update       防彈跳
 *   Serial_HasVowel(), Game_GetStrikes()  規則判斷用
 *   Trigger_Strike()                      按錯時呼叫
 *   millis()                              計時（禁止 __delay_ms！）
 *   rand()                                Init 時出題用（主控已經 srand 過）
 */
#include "bomb.h"
#include "max7219.h"

/* 整合測試用：1 = 假裝已過關（組員 A 單獨測試時用），寫好後改成 0 */
#define STUB_AUTO_SOLVE 1

static uint8_t solved;

void M2_Init(void)
{
    solved = STUB_AUTO_SOLVE;
    LED_M2_PASS = solved;
    /* TODO: 隨機產生 4 色順序 */
}

void M2_Update(void)
{
    /* TODO: 用 millis() 輪流閃燈、讀按鈕、判斷對錯 */
}

uint8_t M2_IsSolved(void) { return solved; }

void M2_Reset(void)
{
    solved = 0;
    LED_M2_PASS = 0;
    MAX7219_SetRaw(MAX_DIG_COLOR, 0);
}
