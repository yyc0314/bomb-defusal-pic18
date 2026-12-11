/*
 * max7219.h — MAX7219 驅動（模組 2、4 共用，只能有這一份）
 * ------------------------------------------------------------
 * 兩顆 MAX7219（B、D 各一顆）共用 DIN、CLK，各自一條 LOAD：
 *   RC5 = DIN（兩顆都接）    RC6 = CLK（兩顆都接）
 *   RC7 = 四色方塊（B）那顆的 LOAD
 *   RA6 = 記憶模組（D）那顆的 LOAD（pin 14；原本用 RB3，改線後換這隻）
 * LOAD 只有拉低的那一顆會收下資料，另一顆不理會，所以兩顆可以共用 DIN/CLK。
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

/* digit 的寫法：低 3 bit = 第幾位（DIG0~7），加上 MAX_CHIP_MEM = 送到記憶模組那顆。
 * 模組只要用下面這些名字，不用管是哪一顆。 */
#define MAX_CHIP_MEM      0x10
#define MAX_DIG_MEM_TOP   (MAX_CHIP_MEM | 0)   /* 記憶模組：上方單顆七段 = DIG0 */
#define MAX_DIG_MEM_LOW1  (MAX_CHIP_MEM | 1)   /* 記憶模組：下方四合一第 1~4 位 = DIG1~4 */
#define MAX_DIG_COLOR     6                    /* 四色方塊 LED = 四色那顆的 DIG6 */

/* 四色 LED 對應的段（no-decode 模式下每個 bit 對應一段）
 * bit: 7=DP 6=A 5=B 4=C 3=D 2=E 1=F 0=G */
#define COLOR_RED     0x40   /* SEG A */
#define COLOR_BLUE    0x20   /* SEG B */
#define COLOR_GREEN   0x10   /* SEG C */
#define COLOR_YELLOW  0x08   /* SEG D */
#define SEG_DP        0x80

void MAX7219_Init(void);
void MAX7219_Write(uint8_t reg, uint8_t data);                    /* 兩顆同時寫（初始化用） */
void MAX7219_SetRaw(uint8_t digit, uint8_t segments);             /* 直接指定亮哪幾段 */
void MAX7219_SetNumber(uint8_t digit, uint8_t num, uint8_t dp);   /* 顯示 0~9，num>9 = 全暗 */
void MAX7219_ClearAll(void);

#endif
