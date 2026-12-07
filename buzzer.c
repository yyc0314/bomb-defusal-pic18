/*
 * buzzer.c — 有源蜂鳴器（RC2）
 * ------------------------------------------------------------
 * 有源蜂鳴器：給 5V 就響、給 0V 就停，音高固定。
 * 「響 ms 毫秒」的做法：記下「什麼時候要關」，主迴圈看時間到了就關。
 *
 * ※ 如果之後換成無源蜂鳴器，RC2 剛好是 CCP1（PWM 腳），
 *    可以改成用 PWM 產生不同音高（低音警報、爆炸高音）。
 */
#include "bomb.h"

static uint32_t off_at = 0;

void Buzzer_Init(void)
{
    PIN_BUZZER = 0;
    off_at = 0;
}

void Buzzer_Beep(uint16_t ms)
{
    uint32_t until = millis() + ms;
    /* 如果正在響更長的聲音（例如警報），不要被短的滴答聲截斷 */
    if (!PIN_BUZZER || until > off_at)
        off_at = until;
    PIN_BUZZER = 1;
}

void Buzzer_Update(void)
{
    if (PIN_BUZZER && (int32_t)(millis() - off_at) >= 0)
        PIN_BUZZER = 0;
}
