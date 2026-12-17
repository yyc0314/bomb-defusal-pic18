/*
 * game.c — 遊戲狀態機（主控核心）
 * ------------------------------------------------------------
 *   IDLE ─START─▶ SETUP ─插好線+START─▶ PLAYING ─四關全過─▶ DEFUSED ─┐
 *                (出題者照螢幕插線)         │                          │ 5 秒
 *                                           └─失誤3次/時間到─▶ BOOM ──┤
 *   ▲                                                                 │
 *   └─────────────────────────────────────────────────────────────────┘
 *
 *   單人測試模式（SOLO_TEST）會跳過 SETUP，直接 IDLE → PLAYING。
 *
 * 「狀態機」的意思：用一個變數 game_state 記住現在在哪個階段，
 * 主迴圈每一圈根據 game_state 做不同的事，條件成立就切換到下一個狀態。
 */
#include <stdlib.h>
#include <string.h>
#include "bomb.h"
#include "oled.h"
#include "max7219.h"

#define GAME_TIME_MS    300000UL  /* 5 分鐘 */
#define MAX_STRIKES     3
#define RESULT_SHOW_MS  5000UL    /* 結局畫面停留 5 秒 */
#define OLED_REFRESH_MS 100       /* 螢幕每 0.1 秒最多更新一次 */

enum { ST_IDLE, ST_SETUP, ST_PLAYING, ST_DEFUSED, ST_BOOM };

static uint8_t  game_state;      /* 取名 game_state 而不是 state：模組 2 也有一個 static state，除錯時 WATCH 會分不清 */
static uint32_t state_since;      /* 進入目前狀態的時間 */
static char     serial[6];        /* 5 碼 + 結尾 '\0' */
static uint8_t  strikes;
static uint32_t end_time;         /* 炸彈爆炸的時間點（扣秒 = 把它往前移） */
static uint32_t last_tick;        /* 上次滴答聲的時間 */
static uint32_t last_draw;
static Debounce start_btn;

/* 螢幕快取：內容沒變就不重畫（I2C 傳一行要幾毫秒，能省則省） */
static char shown_time[8], shown_sn[22], shown_freq[22], shown_done[22], shown_setup[22];

/* ============================================================
 * 給其他模組用的 API
 * ============================================================ */
uint8_t     Game_GetStrikes(void) { return strikes; }
const char *Game_GetSerial(void)  { return serial; }

uint8_t Serial_HasVowel(void)
{
    for (uint8_t i = 0; i < 5; i++) {
        char c = serial[i];
        if (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U') return 1;
    }
    return 0;
}

uint8_t Serial_LastDigitOdd(void)
{
    return (uint8_t)((serial[4] - '0') & 1);
}

static void explode(void);

void Trigger_Strike(void)
{
    if (game_state != ST_PLAYING) return;
    strikes++;
    if (strikes >= MAX_STRIKES) {
        explode();
        return;
    }
    end_time -= (uint32_t)strikes * 10000UL;  /* 第 1 次扣 10 秒，第 2 次扣 20 秒 */
    Buzzer_Beep(800);                         /* 長警報 */
}

/* ============================================================
 * 小工具
 * ============================================================ */
static void make_serial(void)
{
    static const char ALNUM[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for (uint8_t i = 0; i < 4; i++)
        serial[i] = ALNUM[rand() % 36];
    serial[4] = (char)('0' + (uint8_t)(rand() % 10));    /* 末碼一定是數字（決定奇偶） */
    serial[5] = '\0';
}

/* 剩餘毫秒，已經過了就回傳 0 */
static uint32_t remaining_ms(void)
{
    int32_t r = (int32_t)(end_time - millis());
    return (r > 0) ? (uint32_t)r : 0;
}

static void draw_if_changed(uint8_t page, char *cache, const char *text, uint8_t big)
{
    if (strcmp(cache, text) == 0) return;
    strcpy(cache, text);
    if (big) OLED_PrintBig(page, text);
    else     OLED_PrintLine(page, text);
}

static void draw_playing_screen(void)
{
    char buf[22];

    /* 第 1 行：剩餘時間 "  MM:SS"（大字） */
    uint32_t sec = (remaining_ms() + 999) / 1000;   /* 無條件進位，剩 0.3 秒還是顯示 1 */
    uint8_t m = (uint8_t)(sec / 60), s = (uint8_t)(sec % 60);
    buf[0] = ' '; buf[1] = ' ';
    buf[2] = (char)('0' + m / 10); buf[3] = (char)('0' + m % 10);
    buf[4] = ':';
    buf[5] = (char)('0' + s / 10); buf[6] = (char)('0' + s % 10);
    buf[7] = '\0';
    draw_if_changed(0, shown_time, buf, 1);

    /* 第 2 行："SN:A74B9  ERR:X__" */
    strcpy(buf, "SN:");
    strcat(buf, serial);
    strcat(buf, "  ERR:");
    for (uint8_t i = 0; i < MAX_STRIKES; i++)
        strcat(buf, (i < strikes) ? "X" : "_");
    draw_if_changed(3, shown_sn, buf, 0);

    /* 第 3 行："FREQ: 3.550 MHZ" */
    uint16_t khz = M3_GetFreqKHz();
    strcpy(buf, "FREQ: 0.000 MHZ");
    buf[6]  = (char)('0' + (khz / 1000) % 10);
    buf[8]  = (char)('0' + (khz / 100) % 10);
    buf[9]  = (char)('0' + (khz / 10) % 10);
    buf[10] = (char)('0' + khz % 10);
    draw_if_changed(5, shown_freq, buf, 0);

    /* 第 4 行：各模組過關狀態（除錯好用） "DONE:[1][ ][3][ ]" */
    strcpy(buf, "DONE:[ ][ ][ ][ ]");
    if (M1_IsSolved()) buf[6]  = '1';
    if (M2_IsSolved()) buf[9]  = '2';
    if (M3_IsSolved()) buf[12] = '3';
    if (M4_IsSolved()) buf[15] = '4';
    draw_if_changed(7, shown_done, buf, 0);
}

/* ============================================================
 * 狀態切換
 * ============================================================ */
static void enter_idle(void)
{
    game_state = ST_IDLE;
    state_since = millis();
    M1_Reset(); M2_Reset(); M3_Reset(); M4_Reset();
    MAX7219_ClearAll();
    PIN_BUZZER = 0;

    OLED_Clear();
    OLED_PrintBig(1, " DEFUSE!");
    OLED_PrintLine(4, "    PRESS START");
}

/* 出題畫面的一行：兩個孔，例如 "1:RED     2:---" */
static void slot_line(char *buf, uint8_t a)
{
    for (uint8_t k = 0; k < 2; k++) {
        const char *name = M1_SlotText(a + k);
        *buf++ = (char)('1' + a + k);
        *buf++ = ':';
        for (uint8_t j = 0; j < 8; j++)            /* 顏色名稱補空白到 8 格，對齊第二欄 */
            *buf++ = *name ? *name++ : ' ';
    }
    *buf = '\0';
}

static void enter_setup(void)
{
    char buf[22];

    game_state = ST_SETUP;
    state_since = millis();
    M1_GenerateSetup();                /* 隨機決定哪些孔插什麼顏色 */

    OLED_Clear();
    OLED_PrintLine(0, "SETUP WIRES");
    slot_line(buf, 0); OLED_PrintLine(2, buf);
    slot_line(buf, 2); OLED_PrintLine(3, buf);
    slot_line(buf, 4); OLED_PrintLine(4, buf);
    shown_setup[0] = '\0';
    last_draw = 0;
}

/* 出題階段每圈呼叫：檢查插得對不對，按 START 才開始 */
static void start_game(void);

static void update_setup(uint8_t start_ev)
{
    uint8_t bad = M1_SetupMismatch();          /* 0 = 插對；否則是第一個錯的孔號 */

    if (millis() - last_draw >= 200) {
        last_draw = millis();
        if (bad) {
            char msg[] = "CHECK SLOT ?";
            msg[11] = (char)('0' + bad);
            draw_if_changed(6, shown_setup, msg, 0);
        } else {
            draw_if_changed(6, shown_setup, "OK -> PRESS START", 0);
        }
    }

    if (start_ev == DEB_PRESSED) {
        if (bad) Buzzer_Beep(300);             /* 還沒插對，不能開始 */
        else     start_game();
    }
}

static void start_game(void)
{
    strikes = 0;
    end_time = millis() + GAME_TIME_MS;
    last_tick = millis();
    last_draw = 0;

    /* 每局重新設定兩顆 MAX7219：它們上電時是關閉狀態，
     * 如果某塊板子比 PIC 晚通電（或線鬆過），開機時的設定它沒收到就會一直暗 */
    MAX7219_Init();

    M1_Init(); M2_Init(); M3_Init(); M4_Init();

    OLED_Clear();
    shown_time[0] = shown_sn[0] = shown_freq[0] = shown_done[0] = '\0';  /* 強制重畫 */

    game_state = ST_PLAYING;
    state_since = millis();
}

static void explode(void)
{
    game_state = ST_BOOM;
    state_since = millis();
    Buzzer_Beep(2000);                 /* 長鳴 2 秒 */
    OLED_Clear();
    OLED_PrintBig(2, "  BOOM!");
    OLED_PrintLine(5, "     GAME OVER");
}

static void defused(void)
{
    game_state = ST_DEFUSED;
    state_since = millis();
    Buzzer_Beep(150);
    OLED_PrintLine(3, "");
    OLED_PrintLine(5, "  BOMB DEFUSED!");
    OLED_PrintLine(7, "");
    /* 第 1 行的剩餘時間保留在螢幕上，等於「停表」 */
}

/* ============================================================
 * 主迴圈每圈呼叫一次
 * ============================================================ */
void Game_Init(void)
{
    Debounce_Init(&start_btn, PIN_START);
    enter_idle();
}

void Game_Update(void)
{
    uint8_t start_ev = Debounce_Update(&start_btn, PIN_START);

    switch (game_state) {

    case ST_IDLE:
        /* 單人測試模式：沒有 START 按鈕，待機 1 秒後自動開始 */
        if (start_ev == DEB_PRESSED ||
            (SOLO_TEST && millis() - state_since >= 1000)) {
            srand((unsigned int)millis());   /* 用「按下的時間」當亂數種子 → 每局不同 */
            make_serial();
            if (SOLO_TEST) start_game();     /* 單人測試沒有電線，跳過出題 */
            else           enter_setup();
        }
        break;

    case ST_SETUP:
        update_setup(start_ev);
        break;

    case ST_PLAYING:
        M1_Update(); M2_Update(); M3_Update(); M4_Update();
        if (game_state != ST_PLAYING) break;          /* 剛剛有模組觸發第 3 次失誤 → 已爆炸 */

        if (M1_IsSolved() && M2_IsSolved() && M3_IsSolved() && M4_IsSolved()) {
            draw_playing_screen();               /* 先畫出最後的時間 */
            defused();
            break;
        }

        uint32_t rem = remaining_ms();
        if (rem == 0) {
            explode();
            break;
        }

        /* 滴答聲：平常每 1 秒，最後 30 秒每 0.5 秒 */
        uint16_t interval = (rem <= 30000UL) ? 500 : 1000;
        if (millis() - last_tick >= interval) {
            last_tick = millis();
            Buzzer_Beep(30);
        }

        if (millis() - last_draw >= OLED_REFRESH_MS) {
            last_draw = millis();
            draw_playing_screen();
        }
        break;

    case ST_DEFUSED:
    case ST_BOOM:
        if (millis() - state_since >= RESULT_SHOW_MS)
            enter_idle();                        /* 5 秒後自動回待機 */
        break;
    }
}
