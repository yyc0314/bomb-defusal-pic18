/*
 * module2_simon.c — 模組 2【四色方塊】（組員 B）
 * 每局抽四次顏色（可以重複），四關依序播放同一組序列的前 1～4 顆。
 * 玩家按下的顏色依序號和當下的總失誤次數查表。按錯就重播當關。
 */
#include <stdlib.h>
#include "bomb.h"
#include "max7219.h"

#define STUB_AUTO_SOLVE 0
#define M2_ROUNDS       4
#define M2_FLASH_MS     300
#define M2_GAP_MS       200

enum { M2_RED, M2_BLUE, M2_GREEN, M2_YELLOW, M2_COLOR_COUNT };
enum { M2_IDLE, M2_GAP, M2_FLASH, M2_INPUT, M2_SOLVED };

static const uint8_t led_mask[M2_COLOR_COUNT] = {
    COLOR_RED, COLOR_BLUE, COLOR_GREEN, COLOR_YELLOW
};

/* 自訂換色表：第一維 0=無母音、1=有母音，第二維是總失誤 0～2 次。
 * 每列由左到右對應亮紅、藍、綠、黃時要按的鍵。 */
static const uint8_t answer_color[2][3][M2_COLOR_COUNT] = {
    {
        { M2_BLUE,   M2_GREEN, M2_YELLOW, M2_RED   },
        { M2_GREEN,  M2_YELLOW, M2_RED,   M2_BLUE  },
        { M2_YELLOW, M2_RED,   M2_BLUE,   M2_GREEN }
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
    round_length = 1;
    start_playback(millis());
}

void M2_Update(void)
{
    if (state == M2_IDLE || state == M2_SOLVED) return;

    uint32_t now = millis();
    switch (state) {
        case M2_GAP:
            if (now - state_since < M2_GAP_MS) return;
            if (position == round_length) {
                /* 播放時已經按住的鍵，必須先放開再按才算輸入。 */
                for (uint8_t i = 0; i < M2_COLOR_COUNT; ++i) {
                    Debounce_Init(&buttons[i], read_button(i));
                }
                position = 0;
                state = M2_INPUT;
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
            uint8_t pressed_color = 0;
            uint8_t press_count = 0;
            for (uint8_t i = 0; i < M2_COLOR_COUNT; ++i) {
                if (Debounce_Update(&buttons[i], read_button(i)) == DEB_PRESSED) {
                    pressed_color = i;
                    ++press_count;
                }
            }
            if (press_count == 0) return;

            uint8_t strikes = Game_GetStrikes();
            if (strikes >= 3) return;  /* 主控已判定遊戲結束 */
            uint8_t vowel = Serial_HasVowel() ? 1 : 0;
            uint8_t expected = answer_color[vowel][strikes][sequence[position]];

            /* 一次只接受一個顏色。答錯時保留題目和關數。 */
            if (press_count != 1 || pressed_color != expected) {
                Trigger_Strike();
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
