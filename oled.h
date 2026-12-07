/*
 * oled.h — SSD1306 0.96" I2C OLED（128×64）
 * ------------------------------------------------------------
 * 螢幕分成 8 個 page（第 0~7 行），每個 page 高 8 像素。
 * 一般字：5×7 字型，每字佔 6 像素寬 → 一行最多 21 字
 * 大字  ：放大 2 倍，佔 2 個 page 高，每字 12 像素寬 → 一行最多 10 字
 */
#ifndef OLED_H
#define OLED_H
#include <stdint.h>

void OLED_Init(void);
void OLED_Clear(void);
void OLED_PrintLine(uint8_t page, const char *s);      /* 一般字，整行重畫（不足補空白） */
void OLED_PrintBig(uint8_t page, const char *s);       /* 大字，佔 page 和 page+1 */

#endif
