/*
 * module2_simon.c — 模組 2【四色方塊】（組員 B）
 * 每局抽四次顏色（可以重複），四關依序播放同一組序列的前 1～4 顆。
 * 玩家按下的顏色依序號和當下的總失誤次數查表。按錯就從第一關重來（題目不變）。
 */
#include <stdlib.h>
#include "bomb.h"
#include "max7219.h"

#define STUB_AUTO_SOLVE 0
#define M2_ROUNDS       4
#define M2_FLASH_MS     300
#define M2_GAP_MS       200
#define M2_REPEAT_MS    3000  /* 等玩家按的時候，還沒按第一顆就每 3 秒重播一次 */
#define M2_GUARD_MS     500   /* 每次開始播放後，前 0.5 秒不收按鍵 */

enum { M2_RED, M2_BLUE, M2_GREEN, M2_YELLOW, M2_COLOR_COUNT };
enum { M2_IDLE, M2_GAP, M2_FLASH, M2_INPUT, M2_SOLVED };

static const uint8_t led_mask[M2_COLOR_COUNT] = {
    COLOR_RED, COLOR_BLUE, COLOR_GREEN, COLOR_YELLOW
};

/* 自訂換色表：第一維 0=無母音、1=有母音，第二維是總失誤 0～2 次。
 * 每列由左到右對應亮紅、藍、綠、黃時要按的鍵。 */
static const uint8_t answer_color[2][3][M2_COLOR_COUNT] = {
    {   /* 沒有母音：依手冊（本地測試用，待 B 確認） */
        { M2_BLUE,   M2_YELLOW, M2_GREEN,  M2_RED   },  /* 失誤 0 次 */
        { M2_RED,    M2_BLUE,   M2_YELLOW, M2_GREEN },  /* 失誤 1 次 */
        { M2_YELLOW, M2_GREEN,  M2_BLUE,   M2_RED   }   /* 失誤 2 次 */
    },
    {
        { M2_BLUE,   M2_RED,   M2_YELLOW, M2_GREEN },
        { M2_YELLOW, M2_GREEN, M2_BLUE,   M2_RED   },
        { M2_GREEN,  M2_RED,   M2_YELLOW, M2_BLUE  }
    }
};

static Debounce buttons[M2_COLOR_COUNT];
static uint8_t sequence[M2_ROUNDS];
static uint8_t round_length;
static uint8_t position;  /* 播放和作答各自從第 0 顆開始 */
static uint8_t state;
static uint32_t state_since;
static uint32_t playback_since;  /* 這次播放從什麼時候開始（state_since 每次亮滅都會更新，不能拿來算） */

static uint8_t read_button(uint8_t color)
{
    switch (color) {
        case M2_RED:    return PIN_BTN_RED;
        case M2_BLUE:   return PIN_BTN_BLUE;
        case M2_GREEN:  return PIN_BTN_GREEN;
        case M2_YELLOW: return PIN_BTN_YELLOW;
    }
    return 1;
}

static void start_playback(uint32_t now)
{
    position = 0;
    state = M2_GAP;
    state_since = now;
    playback_since = now;
    MAX7219_SetRaw(MAX_DIG_COLOR, 0);
}

void M2_Init(void)
{
    if (STUB_AUTO_SOLVE) {
        state = M2_SOLVED;
        LED_M2_PASS = 1;
        return;
    }

    LED_M2_PASS = 0;
    for (uint8_t i = 0; i < M2_ROUNDS; ++i) {
        sequence[i] = (uint8_t)(rand() % M2_COLOR_COUNT);
    }
    /* 按鈕從開局就一直讀（播放中也讀），所以只在這裡初始化一次 */
    for (uint8_t i = 0; i < M2_COLOR_COUNT; ++i) {
        Debounce_Init(&buttons[i], read_button(i));
    }
    round_length = 1;
    start_playback(millis());
}

void M2_Update(void)
{
    if (state == M2_IDLE || state == M2_SOLVED) return;

    uint32_t now = millis();

    /* 1. 每圈都讀四顆按鈕（包括播放中），記下這圈有幾顆被按下 */
    uint8_t pressed_color = 0;
    uint8_t press_count = 0;
    for (uint8_t i = 0; i < M2_COLOR_COUNT; ++i) {
        if (Debounce_Update(&buttons[i], read_button(i)) == DEB_PRESSED) {
            pressed_color = i;
            ++press_count;
        }
    }

    /* 剛開始播放的 0.5 秒內，按鍵一律不算。
     * 上一關最後一下如果彈跳或多按，才不會被當成這一關的第 1 顆答案。
     * 上面的 Debounce_Update 還是有跑，所以這一下會被「吃掉」，不會留到 0.5 秒後才算 */
    if (state != M2_INPUT && now - playback_since < M2_GUARD_MS) {
        press_count = 0;
    }

    /* 2. 播放中被按 → 關燈、停止播放，這一下直接當作第 1 顆答案 */
    if (press_count > 0 && state != M2_INPUT) {
        MAX7219_SetRaw(MAX_DIG_COLOR, 0);
        position = 0;
        state = M2_INPUT;
    }

    switch (state) {
        case M2_GAP:
            if (now - state_since < M2_GAP_MS) return;
            if (position == round_length) {
                position = 0;
                state = M2_INPUT;
                state_since = now;   /* 記下開始等待的時間，用來算重播 */
            } else {
                MAX7219_SetRaw(MAX_DIG_COLOR, led_mask[sequence[position]]);
                state = M2_FLASH;
                state_since = now;
            }
            return;

        case M2_FLASH:
            if (now - state_since < M2_FLASH_MS) return;
            MAX7219_SetRaw(MAX_DIG_COLOR, 0);
            ++position;
            state = M2_GAP;
            state_since = now;
            return;

        case M2_INPUT: {
            if (press_count == 0) {
                /* 這一關還沒按任何一顆、又等超過 3 秒 → 重播（不換題、不扣秒） */
                if (position == 0 && now - state_since >= M2_REPEAT_MS) {
                    start_playback(now);
                }
                return;
            }

            uint8_t strikes = Game_GetStrikes();
            if (strikes >= 3) return;  /* 主控已判定遊戲結束 */
            uint8_t vowel = Serial_HasVowel() ? 1 : 0;
            uint8_t expected = answer_color[vowel][strikes][sequence[position]];

            /* 一次只接受一個顏色。答錯時題目不變，但退回第一關。 */
            if (press_count != 1 || pressed_color != expected) {
                Trigger_Strike();
                round_length = 1;   /* 回到第一關：只播第 1 顆 */
                start_playback(now);
            } else if (++position == round_length) {
                if (round_length == M2_ROUNDS) {
                    LED_M2_PASS = 1;
                    state = M2_SOLVED;
                } else {
                    ++round_length;
                    start_playback(now);
                }
            }
            return;
        }
    }
}

uint8_t M2_IsSolved(void) { return state == M2_SOLVED; }

void M2_Reset(void)
{
    state = M2_IDLE;
    LED_M2_PASS = 0;
    MAX7219_SetRaw(MAX_DIG_COLOR, 0);
}
