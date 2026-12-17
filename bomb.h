/*
 * bomb.h — 全組共用標頭檔（唯一標準）
 * ------------------------------------------------------------
 * 每個人的 .c 檔都要 #include "bomb.h"。
 * 這裡定義：
 *   1. 腳位名稱（不要在自己的程式裡直接寫 PORTDbits.RD0，用這裡的名字）
 *   2. 共用工具：millis() 時間、Debounce 防彈跳
 *   3. 主控提供的 API：Trigger_Strike()、序號查詢、失誤次數
 *   4. 每個模組必須實作的 4 個函式（Init / Update / IsSolved / Reset）
 */
#ifndef BOMB_H
#define BOMB_H

#include <xc.h>
#include <stdint.h>

/* ============================================================
 * 0. 單人測試模式（給 B、C、D 在自己的麵包板上測試用）
 * ============================================================
 * 開啟後：不使用 OLED、不檢查電線、開機自動開始遊戲、模組 1 自動過關。
 * 這樣只接自己的零件，也能測試自己的模組。
 *
 * 開啟方法（不要改這個檔案，免得 git 衝突）：
 *   MPLAB X → 專案按右鍵 Properties → XC8 Compiler →
 *   Define macros 加一行：SOLO_TEST=1
 */
#ifndef SOLO_TEST
#define SOLO_TEST 0
#endif

/* NO_OLED：沒有 OLED 時用（暫時的）。只跳過 OLED，其他照常運作（模組 1 照樣要插線、拔線）。
 * 看不到螢幕上的題目，就改用 PICkit 4 除錯模式看 module1_wires.c 的
 * required_mask / color[] / target。
 * 開啟方法：Define macros 加一行 NO_OLED=1（拿掉就恢復） */
#ifndef NO_OLED
#define NO_OLED 0
#endif

/* 有沒有接 OLED：oled.c、main.c 用這個判斷要不要送 I2C */
#define OLED_ENABLED (!SOLO_TEST && !NO_OLED)

/* ============================================================
 * 1. 時脈
 * ============================================================
 * 內部振盪器 8MHz × PLL 4 倍 = 32MHz
 * 指令週期 = 32MHz / 4 = 8MHz → 每個指令 125ns
 */
#define _XTAL_FREQ 32000000UL

/* ============================================================
 * 2. 腳位定義（對照《完整腳位接線對照表》）
 * ============================================================
 * 讀輸入用 PORTx，寫輸出用 LATx（寫 LAT 比較不會有 read-modify-write 問題）
 * 所有按鈕／電線：0 = 按下或插著，1 = 放開或拔掉（外接 10k 上拉）
 */
/* --- 主控 (A) --- */
#define PIN_START       PORTBbits.RB4     /* 開始按鈕（原本是 RB0，A 的晶片 RB0 不穩定，改到 RB4） */
#define PIN_BUZZER      LATCbits.LATC2    /* 蜂鳴器 */
/* RC3 = SCL, RC4 = SDA 由 MSSP 硬體控制，不用自己碰 */

/* --- 模組 1 (A) 簡易線路 --- */
#define PIN_WIRE1       PORTDbits.RD0
#define PIN_WIRE2       PORTDbits.RD1
#define PIN_WIRE3       PORTBbits.RB3     /* 第 36 腳（原本是 RD2，一直讀到 0，改到 RB3） */
#define PIN_WIRE4       PORTDbits.RD3
#define PIN_WIRE5       PORTBbits.RB1
#define PIN_WIRE6       PORTBbits.RB2
#define LED_M1_PASS     LATEbits.LATE0

/* --- 模組 2 (B) 四色方塊 --- */
#define PIN_BTN_RED     PORTAbits.RA1
#define PIN_BTN_BLUE    PORTAbits.RA2
#define PIN_BTN_GREEN   PORTAbits.RA5
#define PIN_BTN_YELLOW  PORTBbits.RB5
#define LED_M2_PASS     LATEbits.LATE1

/* --- 模組 3 (C) 摩斯密碼 --- */
/* RA0/AN0 = 可變電阻（類比），用 ADC 讀 */
#define PIN_MORSE_SUBMIT PORTAbits.RA3
#define LED_MORSE       LATCbits.LATC0
#define LED_M3_PASS     LATEbits.LATE2

/* --- 模組 4 (D) 記憶 --- */
#define PIN_MEM_BTN1    PORTDbits.RD4
#define PIN_MEM_BTN2    PORTDbits.RD5
#define PIN_MEM_BTN3    PORTDbits.RD7
#define PIN_MEM_BTN4    PORTCbits.RC1
#define LED_M4_PASS     LATDbits.LATD6

/* ============================================================
 * 3. 共用時間工具
 * ============================================================
 * millis()：開機到現在經過幾毫秒（Timer0 中斷每 1ms +1）
 *
 * ★ 規則：禁止 __delay_ms()！一律這樣寫：
 *
 *     static uint32_t last = 0;
 *     if (millis() - last >= 500) {   // 每 500ms 做一次
 *         last = millis();
 *         ...閃燈...
 *     }
 *
 * ★ 不要直接讀 sys_tick_ms，一定要用 millis()（原因見 system.c）
 */
uint32_t millis(void);

/* ------------------------------------------------------------
 * 防彈跳（按鈕、杜邦線都能用）
 * ------------------------------------------------------------
 * 用法：
 *     static Debounce btn;
 *     Debounce_Init(&btn, PIN_BTN_RED);            // 開局時呼叫一次
 *     ...
 *     uint8_t ev = Debounce_Update(&btn, PIN_BTN_RED);  // 每圈呼叫
 *     if (ev == DEB_PRESSED) { ...按下去的那一瞬間... }
 */
typedef struct {
    uint8_t  stable;      /* 目前確認過的穩定狀態 0/1 */
    uint8_t  last_raw;    /* 上一次讀到的原始值 */
    uint32_t changed_at;  /* 原始值最後一次變化的時間 */
} Debounce;

#define DEBOUNCE_MS   20
#define DEB_NONE      0
#define DEB_PRESSED   1   /* 1→0：按鈕按下 / 電線插上 */
#define DEB_RELEASED  2   /* 0→1：按鈕放開 / 電線拔掉 */

void    Debounce_Init(Debounce *d, uint8_t raw);
uint8_t Debounce_Update(Debounce *d, uint8_t raw);

/* ============================================================
 * 4. 主控提供給大家的 API
 * ============================================================ */
void        Trigger_Strike(void);      /* 答錯時呼叫：失誤+1、扣秒、警報 */
uint8_t     Game_GetStrikes(void);     /* 目前失誤次數 0~2 */
const char *Game_GetSerial(void);      /* 炸彈序號，例如 "A74B9" */
uint8_t     Serial_HasVowel(void);     /* 序號含母音 A/E/I/O/U → 1 */
uint8_t     Serial_LastDigitOdd(void); /* 序號末碼是奇數 → 1 */

/* ============================================================
 * 5. 每個模組都要實作這 4 個函式
 * ============================================================
 * Mx_Init()     按下 START 時呼叫一次：隨機出題、清狀態
 * Mx_Update()   遊戲進行中，主迴圈每一圈都會呼叫（不可卡住！）
 * Mx_IsSolved() 過關回傳 1
 * Mx_Reset()    回到待機時呼叫：關掉所有燈
 */
void M1_Init(void); void M1_Update(void); uint8_t M1_IsSolved(void); void M1_Reset(void);
void M2_Init(void); void M2_Update(void); uint8_t M2_IsSolved(void); void M2_Reset(void);
void M3_Init(void); void M3_Update(void); uint8_t M3_IsSolved(void); void M3_Reset(void);
void M4_Init(void); void M4_Update(void); uint8_t M4_IsSolved(void); void M4_Reset(void);

/* 模組 1 額外：出題階段用 */
void        M1_GenerateSetup(void);     /* 隨機決定哪些孔插什麼顏色 */
const char *M1_SlotText(uint8_t i);     /* 第 i 孔（0~5）的顏色名稱，沒插 = "---" */
uint8_t     M1_SetupMismatch(void);     /* 插對 = 0；插錯回傳第一個錯的孔號 1~6 */

/* 模組 3 額外：給 OLED 顯示的頻率，單位 kHz（例如 3550 → "3.550 MHz"） */
uint16_t M3_GetFreqKHz(void);

/* ============================================================
 * 6. 系統初始化與周邊驅動
 * ============================================================ */
void System_Init(void);   /* 時脈、腳位方向、ADC、Timer0 中斷 */
uint16_t ADC_ReadAN0(void);

void Buzzer_Init(void);
void Buzzer_Beep(uint16_t ms);  /* 響 ms 毫秒（不會卡住） */
void Buzzer_Update(void);

void Game_Init(void);
void Game_Update(void);

#endif
