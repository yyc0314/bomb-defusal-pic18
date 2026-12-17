/*
 * module4_memory.c — 模組 4【記憶】（組員 D 負責）
 * ------------------------------------------------------------
 * 功能：
 *   1. 隨機產生五個階段的記憶題目
 *   2. 使用 MAX7219 控制單位及四位七段顯示器
 *   3. 透過 Debounce 讀取四顆按鈕
 *   4. 記錄玩家各階段選擇的位置及數字
 *   5. 使用小數點顯示關卡進度
 *   6. 答錯觸發 Strike 並重回第一關
 *   7. 完成五關後亮起過關 LED
 *
 * 使用團隊共用的 MAX7219 驅動及系統計時機制。
 * 採用非阻塞式設計，不使用 Delay。
 */

#include <stdlib.h>
#include "bomb.h"
#include "max7219.h"

#define STUB_AUTO_SOLVE 0   /* 1 = 跳過這個模組，直接算過關（只給整合除錯用） */

static uint8_t solved;
static uint8_t stage;
static uint8_t displayNumber;
static uint8_t labels[4];

static uint8_t positionHistory[5];
static uint8_t labelHistory[5];

static Debounce buttons[4];

static void ClearHistory(void)
{
    for (uint8_t i = 0; i < 5; i++)
    {
        positionHistory[i] = 0;
        labelHistory[i] = 0;
    }
}

static void DisplayQuestion(void)
{
    MAX7219_SetNumber(MAX_DIG_MEM_TOP, displayNumber, 0);

    for (uint8_t i = 0; i < 4; i++)
    {
        uint8_t dp = 0;

        if (i < stage - 1)
        {
            dp = 1;
        }

        MAX7219_SetNumber(MAX_DIG_MEM_LOW1 + i, labels[i], dp);
    }
}

static void GenerateQuestion(void)
{
    displayNumber = rand() % 4 + 1;

    for (uint8_t i = 0; i < 4; i++) labels[i] = i + 1;
    for (uint8_t i = 3; i > 0; i--){
        uint8_t j = rand() % (i + 1);

        uint8_t temp = labels[i];
        labels[i] = labels[j];
        labels[j] = temp;
    }
}

static uint8_t ReadButton(void)
{
    uint8_t raw[4] = {
        PIN_MEM_BTN1,
        PIN_MEM_BTN2,
        PIN_MEM_BTN3,
        PIN_MEM_BTN4
    };

    uint8_t pressed = 0;

    for (uint8_t i = 0; i < 4; i++)
    {
        if (Debounce_Update(&buttons[i], raw[i]) == DEB_PRESSED)
        {
            if (pressed == 0)
            {
                pressed = i + 1;
            }
        }
    }

    return pressed;
}

static uint8_t FindPositionByLabel(uint8_t targetLabel)
{
    for (uint8_t i = 0; i < 4; i++)
    {
        if (labels[i] == targetLabel)
        {
            return i + 1;
        }
    }

    return 0;
}

static uint8_t GetCorrectPosition(void)
{
    switch (stage)
    {
        case 1:
            switch (displayNumber)
            {
                case 1:
                case 2:
                    return 2;

                case 3:
                    return 3;

                case 4:
                    return 4;
            }
            break;

        case 2:
            switch (displayNumber)
            {
                case 1:
                    return FindPositionByLabel(4);

                case 2:
                case 4:
                    return positionHistory[0];

                case 3:
                    return 1;
            }
            break;

        case 3:
            switch (displayNumber)
            {
                case 1:
                    return FindPositionByLabel(labelHistory[1]);

                case 2:
                    return FindPositionByLabel(labelHistory[0]);

                case 3:
                    return 3;

                case 4:
                    return FindPositionByLabel(4);
            }
            break;

        case 4:
            switch (displayNumber)
            {
                case 1:
                    return positionHistory[0];

                case 2:
                    return 1;

                case 3:
                case 4:
                    return positionHistory[1];
            }
            break;
        case 5:
            switch (displayNumber)
            {
                case 1:
                    return FindPositionByLabel(labelHistory[0]);

                case 2:
                    return FindPositionByLabel(labelHistory[1]);

                case 3:
                    return FindPositionByLabel(labelHistory[3]);

                case 4:
                    return FindPositionByLabel(labelHistory[2]);
            }
            break;
    }

    return 0;
}

void M4_Init(void)
{
    if (STUB_AUTO_SOLVE) {   /* 直接算過關，不出題、不讀按鈕 */
        solved = 1;
        LED_M4_PASS = 1;
        return;
    }

    // Initialize game state
    solved = 0;
    LED_M4_PASS = 0;
    stage = 1;

    // Clear history
    ClearHistory();

    // Initialize buttons
    Debounce_Init(&buttons[0], PIN_MEM_BTN1);
    Debounce_Init(&buttons[1], PIN_MEM_BTN2);
    Debounce_Init(&buttons[2], PIN_MEM_BTN3);
    Debounce_Init(&buttons[3], PIN_MEM_BTN4);

    // Generate the first random question
    GenerateQuestion();
    DisplayQuestion();
}

void M4_Update(void)
{
    if (solved == 1) return;

    uint8_t pressed = ReadButton();
    if (pressed == 0) return;

    uint8_t selectedLabel = labels[pressed - 1];
    uint8_t correctPosition = GetCorrectPosition();

    if (pressed == correctPosition)
    {
        // Save history
        positionHistory[stage - 1] = pressed;
        labelHistory[stage - 1] = selectedLabel;

        // Check if all stages are completed
        if (stage == 5)
        {
            solved = 1;
            LED_M4_PASS = 1;
            return;
        }

        // Next stage
        stage++;
        GenerateQuestion();
        DisplayQuestion();
    }
    else
    {
        Trigger_Strike();

        stage = 1;

        // Clear history
        ClearHistory();

        GenerateQuestion();
        DisplayQuestion();
    }
}

uint8_t M4_IsSolved(void) { return solved; }

void M4_Reset(void)
{
    solved = 0;
    stage = 1;
    displayNumber = 0;

    LED_M4_PASS = 0;

    ClearHistory();

    for (uint8_t i = 0; i < 4; i++)
    {
        labels[i] = 0;
    }

    MAX7219_SetRaw(MAX_DIG_MEM_TOP, 0);

    for (uint8_t i = 0; i < 4; i++)
    {
        MAX7219_SetRaw(MAX_DIG_MEM_LOW1 + i, 0);
    }
}
