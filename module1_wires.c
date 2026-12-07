/*
 * module1_wires.c — 模組 1【簡易線路】（組員 A）
 * ------------------------------------------------------------
 * 硬體：6 個孔，每個孔可以插一條杜邦線（另一端接 GND）。
 *   插著 → 腳位被拉到 GND → 讀到 0
 *   拔掉 → 10k 上拉電阻把腳位拉回 5V → 讀到 1
 *
 * 流程：
 *   1. 出題（SETUP）：M1_GenerateSetup() 隨機決定插幾條、插哪些孔、什麼顏色，
 *      OLED 顯示給出題的人看，出題的人照著插好。
 *   2. 檢查：M1_SetupMatches() 確認「該插的孔都插了、該空的孔都空著」。
 *      （PIC 看不到顏色，顏色要靠出題的人插對）
 *   3. 開始（M1_Init）：依規則算出正確答案。
 *   4. 遊戲中（M1_Update）：偵測哪條線被拔掉，對了亮燈，錯了扣秒。
 *
 * ★ 規則還沒定案，目前 compute_target() 是暫時的規則，之後只要改那個函式。
 */
#include <stdlib.h>
#include "bomb.h"

#define WIRE_COUNT 6
#define NO_WIRE    0xFF

/* 可用的顏色（要增減顏色就改這兩個地方） */
enum { C_RED, C_WHITE, C_BLUE, C_YELLOW, C_BLACK, COLOR_COUNT };
static const char *const COLOR_NAME[COLOR_COUNT] = {
    "RED", "WHITE", "BLUE", "YELLOW", "BLACK"
};

static uint8_t  color[WIRE_COUNT];   /* 每個孔的顏色，沒插 = NO_WIRE */
static uint8_t  required_mask;       /* 這局應該插的孔（bit i = 第 i 孔） */
static Debounce wire_db[WIRE_COUNT];
static uint8_t  cut_mask;            /* 已經被拔掉的線 */
static uint8_t  target;              /* 正確答案：第幾孔（0~5） */
static uint8_t  solved;
static uint8_t  active;

/* ============================================================
 * 讀腳位
 * ============================================================ */
static uint8_t read_wire(uint8_t i)
{
    switch (i) {
        case 0: return PIN_WIRE1;
        case 1: return PIN_WIRE2;
        case 2: return PIN_WIRE3;
        case 3: return PIN_WIRE4;
        case 4: return PIN_WIRE5;
        case 5: return PIN_WIRE6;
    }
    return 1;
}

/* 目前「插著」的孔，6 個 bit（插著 = 1，注意跟腳位電位相反） */
static uint8_t read_plugged_mask(void)
{
    uint8_t m = 0;
    for (uint8_t i = 0; i < WIRE_COUNT; i++)
        if (read_wire(i) == 0) m |= (uint8_t)(1 << i);
    return m;
}

/* ============================================================
 * 規則（★ 之後要改規則，只改這個函式）
 * ============================================================
 * 可以用的資訊：
 *   color[i]              第 i 孔的顏色（NO_WIRE = 沒插）
 *   required_mask         哪些孔有插
 *   Serial_HasVowel()     序號有沒有母音
 *   Serial_LastDigitOdd() 序號末碼奇偶
 * 回傳：正確要拔的孔號（0~5）
 *
 * 暫時規則：只看線數 + 末碼奇偶，回傳「插著的線裡的第幾條」
 */
static uint8_t compute_target(void)
{
    static const uint8_t RULE[4][2] = {
        /* 偶  奇 */
        {  2,  3 },   /* 3 條 */
        {  1,  3 },   /* 4 條 */
        {  4,  2 },   /* 5 條 */
        {  5,  1 },   /* 6 條 */
    };
    uint8_t n = 0;
    for (uint8_t i = 0; i < WIRE_COUNT; i++)
        if (color[i] != NO_WIRE) n++;

    uint8_t nth = RULE[n - 3][Serial_LastDigitOdd()];

    /* 把「第 nth 條插著的線」換算成孔號 */
    for (uint8_t i = 0; i < WIRE_COUNT; i++)
        if (color[i] != NO_WIRE && --nth == 0) return i;
    return 0;
}

/* ============================================================
 * 出題階段（game.c 的 ST_SETUP 會呼叫）
 * ============================================================ */
void M1_GenerateSetup(void)
{
    uint8_t n = (uint8_t)(3 + rand() % 4);    /* 3~6 條 */

    required_mask = 0;
    for (uint8_t i = 0; i < WIRE_COUNT; i++) color[i] = NO_WIRE;

    /* 隨機挑 n 個不重複的孔 */
    uint8_t picked = 0;
    while (picked < n) {
        uint8_t i = (uint8_t)(rand() % WIRE_COUNT);
        if (required_mask & (1 << i)) continue;     /* 這孔已經選過，重抽 */
        required_mask |= (uint8_t)(1 << i);
        color[i] = (uint8_t)(rand() % COLOR_COUNT); /* 顏色可以重複 */
        picked++;
    }
}

/* 給 OLED 顯示：第 i 孔的顏色名稱，沒插回傳 "---" */
const char *M1_SlotText(uint8_t i)
{
    return (color[i] == NO_WIRE) ? "---" : COLOR_NAME[color[i]];
}

/* 插的位置跟題目一樣 → 回傳 0
 * 不一樣 → 回傳第一個錯的孔號 + 1（1~6），給 OLED 提示 */
uint8_t M1_SetupMismatch(void)
{
    uint8_t diff = read_plugged_mask() ^ required_mask;   /* XOR：不同的 bit 會是 1 */
    for (uint8_t i = 0; i < WIRE_COUNT; i++)
        if (diff & (1 << i)) return (uint8_t)(i + 1);
    return 0;
}

/* ============================================================
 * 遊戲階段
 * ============================================================ */
void M1_Init(void)
{
    cut_mask = 0;
    solved = 0;
    LED_M1_PASS = 0;
    active = 1;

    if (SOLO_TEST) {           /* 單人測試模式：沒有接電線，直接算過關 */
        solved = 1;
        LED_M1_PASS = 1;
        return;
    }

    for (uint8_t i = 0; i < WIRE_COUNT; i++)
        Debounce_Init(&wire_db[i], read_wire(i));

    target = compute_target();
}

void M1_Update(void)
{
    if (!active || solved) return;

    for (uint8_t i = 0; i < WIRE_COUNT; i++) {
        uint8_t bit = (uint8_t)(1 << i);
        if (!(required_mask & bit) || (cut_mask & bit)) continue;  /* 本來就沒插、或已經拔過 → 不管 */

        if (Debounce_Update(&wire_db[i], read_wire(i)) == DEB_RELEASED) {
            cut_mask |= bit;           /* 記下來，插回去再拔不會重複扣 */
            if (i == target) {
                solved = 1;
                LED_M1_PASS = 1;
            } else {
                Trigger_Strike();
            }
        }
    }
}

uint8_t M1_IsSolved(void) { return solved; }

void M1_Reset(void)
{
    active = 0;
    solved = 0;
    LED_M1_PASS = 0;
}
