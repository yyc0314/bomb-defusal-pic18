/*
 * max7219.h — MAX7219 驅動（模組 2、4 共用，只能有這一份）
 * ------------------------------------------------------------
 * 接線：RC5 = DIN, RC6 = CLK, RC7 = LOAD(CS)
 *
 * ★ 腳位勘誤（依 MAX7219 datasheet）：
 *   Pin 2 = DIG0   Pin 11 = DIG1   Pin 6 = DIG2   Pin 7 = DIG3
 *   Pin 3 = DIG4   Pin 10 = DIG5   Pin 5 = DIG6   Pin 8 = DIG7
 *   文件寫「Pin 8 = DIG6」、「Pin 7,6 = DIG2,3」是錯的。
 *   四色 LED 共陰極請接 Pin 5（DIG6）；
 *   若已經接在 Pin 8，就把下面 MAX_DIG_COLOR 改成 7。
 */
#ifndef MAX7219_H
#define MAX7219_H
#include <stdint.h>

#define MAX_DIG_MEM_TOP   0   /* 記憶模組：上方單顆七段 */
#define MAX_DIG_MEM_LOW1  1   /* 記憶模組：下方四合一第 1~4 位 = DIG1~4 */
#define MAX_DIG_COLOR     6   /* 四色方塊 LED */

/* 四色 LED 對應的段（no-decode 模式下每個 bit 對應一段）
 * bit: 7=DP 6=A 5=B 4=C 3=D 2=E 1=F 0=G */
#define COLOR_RED     0x40   /* SEG A */
#define COLOR_BLUE    0x20   /* SEG B */
#define COLOR_GREEN   0x10   /* SEG C */
#define COLOR_YELLOW  0x08   /* SEG D */
#define SEG_DP        0x80

void MAX7219_Init(void);
void MAX7219_Write(uint8_t reg, uint8_t data);
void MAX7219_SetRaw(uint8_t digit, uint8_t segments);             /* 直接指定亮哪幾段 */
void MAX7219_SetNumber(uint8_t digit, uint8_t num, uint8_t dp);   /* 顯示 0~9，num>9 = 全暗 */
void MAX7219_ClearAll(void);

#endif
