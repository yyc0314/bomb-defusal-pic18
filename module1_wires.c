/*
 * module1_wires.c — 模組 1【簡易線路】（組員 A）
 * ------------------------------------------------------------
 * 硬體：6 條杜邦線，一端插 GND。
 *   插著 → 腳位被拉到 GND → 讀到 0
 *   拔掉 → 10k 上拉電阻把腳位拉回 5V → 讀到 1
 *
 * ============ 拆彈手冊（給玩家看的規則）============
 * 先數炸彈上「插著」的線有幾條，從編號小的數到大的：
 *
 *   線數 │ 序號末碼為偶數 │ 序號末碼為奇數
 *   ─────┼────────────────┼──────────────
 *    3   │  拔第 2 條     │  拔最後一條
 *    4   │  拔第 1 條     │  拔第 3 條
 *    5   │  拔第 4 條     │  拔第 2 條
 *    6   │  拔第 5 條     │  拔第 1 條
 *
 * 注意「第幾條」是只算有插的線。
 * 例：插著的是 1、3、4、6 號（共 4 條），末碼偶數 → 拔第 1 條 = 1 號線
 *                                       末碼奇數 → 拔第 3 條 = 4 號線
 * ==================================================
 */
#include "bomb.h"

#define WIRE_COUNT 6

/* RULE[線數-3][末碼奇偶] = 要拔「插著的線裡的第幾條」（從 1 開始數） */
static const uint8_t RULE[4][2] = {
    /* 偶  奇 */
    {  2,  3 },   /* 3 條 */
    {  1,  3 },   /* 4 條 */
    {  4,  2 },   /* 5 條 */
    {  5,  1 },   /* 6 條 */
};

static Debounce wire_db[WIRE_COUNT];
static uint8_t  plugged_mask;   /* 開局時插著的線（bit i = 第 i 條） */
static uint8_t  cut_mask;       /* 已經被拔掉的線 */
static uint8_t  target;         /* 正確答案：第幾號線（0~5） */
static uint8_t  solved;
static uint8_t  active;

/* 讀第 i 條線的原始值。因為 6 條線分散在 PORTD 和 PORTB，用 switch 統一 */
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

uint8_t M1_CountPlugged(void)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < WIRE_COUNT; i++)
        if (read_wire(i) == 0) n++;
    return n;
}

void M1_Init(void)
{
    uint8_t n = 0;

    plugged_mask = 0;
    cut_mask = 0;
    solved = 0;
    LED_M1_PASS = 0;

    /* 1. 記下開局時哪些線插著 */
    for (uint8_t i = 0; i < WIRE_COUNT; i++) {
        uint8_t raw = read_wire(i);
        Debounce_Init(&wire_db[i], raw);
        if (raw == 0) {
            plugged_mask |= (uint8_t)(1 << i);
            n++;
        }
    }

    /* 單人測試模式，或線數不在 3~6 條：模組 1 直接算過關
     * （n < 3 時 RULE[n-3] 會讀到陣列外面，一定要擋掉） */
    if (SOLO_TEST || n < 3) {
        solved = 1;
        LED_M1_PASS = 1;
        active = 1;
        return;
    }

    /* 2. 查表：要拔第幾條（插著的線裡面數） */
    uint8_t nth = RULE[n - 3][Serial_LastDigitOdd()];

    /* 3. 把「第 nth 條插著的線」換算成實際的線號 */
    for (uint8_t i = 0; i < WIRE_COUNT; i++) {
        if (plugged_mask & (1 << i)) {
            if (--nth == 0) { target = i; break; }
        }
    }

    active = 1;
}

void M1_Update(void)
{
    if (!active || solved) return;

    for (uint8_t i = 0; i < WIRE_COUNT; i++) {
        uint8_t bit = (uint8_t)(1 << i);
        if (!(plugged_mask & bit) || (cut_mask & bit)) continue;   /* 本來就沒插、或已經拔過 → 不管 */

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
