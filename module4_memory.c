/*
 * module4_memory.c — 模組 4【記憶】（組員 D 負責）
 * ------------------------------------------------------------
 * ★ 這是空殼。組員 D 把自己的程式填進下面 4 個函式即可。
 *
 * 可用的東西（都在 bomb.h / max7219.h）：
 *   PIN_MEM_BTN1 ~ 4                     按鈕（0 = 按下）
 *   LED_M4_PASS                          過關綠燈
 *   MAX7219_SetNumber(MAX_DIG_MEM_TOP, 3, 0)          上方顯示 3
 *   MAX7219_SetNumber(MAX_DIG_MEM_LOW1 + i, n, dp)    下方第 i 位（i=0~3）
 *   Debounce_*、Trigger_Strike()、millis()、rand()
 *
 * ※ MAX7219 只能用 max7219.c 這一份驅動，不要自己另外寫初始化。
 */
#include "bomb.h"
#include "max7219.h"

/* 整合測試用：1 = 假裝已過關，寫好後改成 0 */
#define STUB_AUTO_SOLVE 1

static uint8_t solved;

void M4_Init(void)
{
    solved = STUB_AUTO_SOLVE;
    LED_M4_PASS = solved;
    /* TODO: 產生第 1 關題目並顯示 */
}

void M4_Update(void)
{
    /* TODO: 讀按鈕、依規則判斷、進下一關 */
}

uint8_t M4_IsSolved(void) { return solved; }

void M4_Reset(void)
{
    solved = 0;
    LED_M4_PASS = 0;
    for (uint8_t d = 0; d <= 4; d++)
        MAX7219_SetRaw(d, 0);
}
