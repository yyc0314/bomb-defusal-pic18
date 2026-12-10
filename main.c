/*
 * main.c — 程式進入點 + Configuration Bits
 * ------------------------------------------------------------
 * Configuration Bits 是「燒錄時就寫死在晶片裡」的硬體設定，
 * 程式執行中改不了。設錯的話，有些腳位會完全不能用。
 */
#include "bomb.h"
#include "oled.h"
#include "max7219.h"

#pragma config OSC    = INTIO67  /* 內部振盪器，RA6/RA7 當一般 I/O（不用外接石英）  */
#pragma config FCMEN  = OFF
#pragma config IESO   = OFF
#pragma config PWRT   = ON       /* 上電後等 ~65ms 電壓穩定才開始跑 */
#pragma config BOREN  = SBORDIS  /* 電壓過低自動重置（防止亂跑） */
#pragma config BORV   = 3
#pragma config WDT    = OFF      /* 看門狗關掉，不然程式會被定時重置 */
#pragma config MCLRE  = ON       /* Pin1 當 RESET 腳（接 10k 到 5V） */
#pragma config PBADEN = OFF      /* ★ RB0~RB4 上電時是數位腳（預設是類比！） */
#pragma config LPT1OSC = OFF
#pragma config CCP2MX = PORTC
#pragma config STVREN = ON
#pragma config LVP    = OFF      /* ★ 關掉低壓燒錄，RB5（黃色按鈕）才能當一般腳 */
#pragma config XINST  = OFF

void main(void)
{
    System_Init();   /* 時脈、腳位、ADC、Timer0 → 之後 millis() 才會動 */
    MAX7219_Init();
#if OLED_ENABLED
    OLED_Init();     /* 沒接 OLED（SOLO_TEST 或 NO_OLED）就跳過 */
#endif
    Buzzer_Init();
    Game_Init();

    /* 主迴圈：每一圈都很快跑完（幾毫秒內），不能有任何「等待」 */
    while (1) {
        Game_Update();     /* 狀態機 + 呼叫各模組 Update + 更新 OLED */
        Buzzer_Update();   /* 時間到就關掉蜂鳴器 */
    }
}
