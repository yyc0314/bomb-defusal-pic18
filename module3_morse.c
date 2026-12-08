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

#include <stdlib.h>
#include "bomb.h"

/* 整合測試用：1 = 假裝已過關，寫好後改成 0 */
#define STUB_AUTO_SOLVE 0

/* 摩斯電碼基本時間單位（毫秒）：點=1T, 劃=3T, 元素間隔=1T, 字母間隔=3T, 單字循環間隔=7T */
#define MORSE_UNIT_MS   200UL

/* 16 個單字（依《Keep Talking and Nobody Explodes》官方手冊順序） */
static const char * const MORSE_WORDS[16] = {
    "shell",  /* 0: 3.505 MHz */
    "halls",  /* 1: 3.515 MHz */
    "slick",  /* 2: 3.522 MHz */
    "trick",  /* 3: 3.532 MHz */
    "boxes",  /* 4: 3.535 MHz */
    "leaks",  /* 5: 3.542 MHz */
    "strobe", /* 6: 3.545 MHz */
    "bistro", /* 7: 3.552 MHz */
    "flick",  /* 8: 3.555 MHz */
    "bombs",  /* 9: 3.565 MHz */
    "break",  /* 10: 3.572 MHz */
    "brick",  /* 11: 3.575 MHz */
    "steak",  /* 12: 3.582 MHz */
    "sting",  /* 13: 3.592 MHz */
    "vector", /* 14: 3.595 MHz */
    "beats"   /* 15: 3.600 MHz */
};

/* 官方原版拆彈手冊對應頻率（單位：kHz）
 * 若全組最後決定改用等差數列 3505~3580，只需將此表改為 3505 + idx * 5 即可 */
static const uint16_t MORSE_FREQ_KHZ[16] = {
    3505, 3515, 3522, 3532,
    3535, 3542, 3545, 3552,
    3555, 3565, 3572, 3575,
    3582, 3592, 3595, 3600
};

/* A ~ Z 摩斯電碼對照表（索引 0='a' ~ 25='z'） */
static const char * const ALPHA_MORSE[26] = {
    ".-",   /* a */ "-...", /* b */ "-.-.", /* c */ "-..",  /* d */
    ".",    /* e */ "..-.", /* f */ "--.",  /* g */ "....", /* h */
    "..",   /* i */ ".---", /* j */ "-.-",  /* k */ ".-..", /* l */
    "--",   /* m */ "-.",   /* n */ "---",  /* o */ ".--.", /* p */
    "--.-", /* q */ ".-.",  /* r */ "...",  /* s */ "-",    /* t */
    "..-",  /* u */ "...-", /* v */ ".--",  /* w */ "-..-", /* x */
    "-.--", /* y */ "--.."  /* z */
};

/* 模組內部狀態變數 */
static uint8_t solved;
static uint8_t  target_idx;     
static Debounce submit_btn;

/* 摩斯閃爍播放狀態機 */
static uint8_t  char_idx;         /* 目前播到單字的第幾個字母 */
static uint8_t  sym_idx;          /* 目前播到該字母的第幾個點/劃 */
static uint8_t  led_is_on;        /* 目前 LED 是否處於點亮階段 */
static uint32_t state_timer;      /* 上次切換亮滅的時間點 */
static uint32_t phase_duration;   /* 目前階段需維持的毫秒數 */

/* 啟動（或重新循環）播放目標單字的第一個筆劃 */
static void start_word_playback(void)
{
    char_idx = 0;
    sym_idx  = 0;

    char c = MORSE_WORDS[target_idx][0];
    const char *code = ALPHA_MORSE[c - 'a'];

    led_is_on = 1;
    LED_MORSE = 1;
    state_timer = millis();
    phase_duration = (code[0] == '-') ? (3 * MORSE_UNIT_MS) : MORSE_UNIT_MS;
}

/* 非阻塞更新摩斯 LED 閃爍 */
static void update_morse_led(void)
{
    uint32_t now = millis();
    if (now - state_timer < phase_duration) {
        return; /* 時間還沒到，直接返回不卡住主迴圈 */
    }
    state_timer = now;

    const char *word = MORSE_WORDS[target_idx];
    const char *code = ALPHA_MORSE[word[char_idx] - 'a'];

    if (led_is_on) {
        /* 剛亮完一個點或劃 → 轉為熄滅狀態，決定要滅多久 */
        led_is_on = 0;
        LED_MORSE = 0;

        if (code[sym_idx + 1] != '\0') {
            /* 同一字母還有下一個符號：元素間隔 1 單位 */
            phase_duration = MORSE_UNIT_MS;
        } else if (word[char_idx + 1] != '\0') {
            /* 該字母結束，還有下一個字母：字母間隔 6 單位 */
            phase_duration = 6 * MORSE_UNIT_MS;
        } else {
            /* 整個單字播放完畢：單字間隔 15 單位後重新循環 */
            phase_duration = 15 * MORSE_UNIT_MS;
        }
    } else {
        /* 剛滅完間隔時間 → 推進索引並點亮下一個點或劃 */
        if (code[sym_idx + 1] != '\0') {
            sym_idx++;
        } else if (word[char_idx + 1] != '\0') {
            char_idx++;
            sym_idx = 0;
        } else {
            /* 單字循環重頭開始 */
            char_idx = 0;
            sym_idx = 0;
        }

        const char *next_code = ALPHA_MORSE[word[char_idx] - 'a'];
        led_is_on = 1;
        LED_MORSE = 1;
        phase_duration = (next_code[sym_idx] == '-') ? (3 * MORSE_UNIT_MS) : MORSE_UNIT_MS;
    }
}

void M3_Init(void)
{
    Debounce_Init(&submit_btn, PIN_MORSE_SUBMIT);

    solved = STUB_AUTO_SOLVE;
    LED_M3_PASS = solved;

    if (solved) {
        LED_MORSE = 0;
        return;
    }
    
    /* 混入 AN0 類比讀值雜訊，避免 SOLO_TEST=1 每次上電第一局都抽到同一題 */
    srand((unsigned int)(millis() ^ (ADC_ReadAN0() * 31U)));
    target_idx = (uint8_t)(rand() % 16);
    start_word_playback();
    /* TODO: 隨機選單字、轉成亮滅時間陣列 */
}

void M3_Update(void)
{
    if (solved) return;

    /* 1. 持續更新摩斯燈號閃爍 */
    update_morse_led();

    /* 2. 偵測提交按鈕（按下瞬間觸發） */
    uint8_t ev = Debounce_Update(&submit_btn, PIN_MORSE_SUBMIT);
    if (ev == DEB_PRESSED) {
        uint8_t selected_idx = (uint8_t)(ADC_ReadAN0() >> 6); /* 0~15 檔 */
        if (selected_idx == target_idx) {
            solved = 1;
            LED_M3_PASS = 1;
            LED_MORSE = 0; /* 過關後關閉閃爍燈 */
        } else {
            if (Game_GetStrikes() >= 2) {
                LED_MORSE = 0; /* 第 3 次失誤即將爆炸，先關掉摩斯燈避免凍結在長亮 */
                led_is_on = 0;
            }
            Trigger_Strike();
        }
    }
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
    uint8_t idx = (uint8_t)(ADC_ReadAN0() >> 6); /* 1024 / 64 = 16 檔 */
    if (idx > 15) idx = 15;
    return MORSE_FREQ_KHZ[idx];
}

