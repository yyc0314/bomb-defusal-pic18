# 給 AI 助手的專案說明

這是大學「微算機」課程的期末專題：用 PIC18F4520 做一個拆彈遊戲。共 4 個模組，由 4 位組員分工開發，最後合在同一顆晶片上執行。

## 環境

- MCU：PIC18F4520（40-pin DIP）
- 時脈：內部振盪器 8MHz 加 PLL，共 32MHz（`_XTAL_FREQ = 32000000`）
- 編譯器：MPLAB X 加 XC8，C 語言
- RAM 只有 1536 bytes：不要開大陣列，也不要用 `printf` 或 `sprintf`

## 分工與檔案

| 模組 | 負責人 | 檔案 |
|---|---|---|
| 主控、模組 1 簡易線路、整合 | 組員 A | `main.c`、`system.c`、`game.c`、`oled.c`、`buzzer.c`、`max7219.c`、`module1_wires.c` |
| 模組 2 四色方塊 | 組員 B | `module2_simon.c` |
| 模組 3 摩斯密碼 | 組員 C | `module3_morse.c` |
| 模組 4 記憶 | 組員 D | `module4_memory.c` |

**組員 B、C、D 只修改自己的 `moduleX_*.c`。** 共用檔案（`bomb.h`、`max7219.*`、`system.c`、`game.c` 等）需要修改時，請先告知組員 A，不要直接改。

## 模組介面（必須實作）

每個模組檔案都要實作下面 4 個函式，主控會依序呼叫：

```c
void    Mx_Init(void);      // 按 START 時呼叫一次：隨機出題、清除狀態
void    Mx_Update(void);    // 遊戲進行中，主迴圈每圈呼叫一次。必須馬上 return，不可以等待
uint8_t Mx_IsSolved(void);  // 過關時回傳 1
void    Mx_Reset(void);     // 回到待機時呼叫：關掉所有燈
```

模組 3 另外要實作 `uint16_t M3_GetFreqKHz(void)`，回傳目前頻率（單位 kHz，例如 3550），主控會把它顯示在 OLED 上。

## 必須遵守的規則

1. **禁止使用 `__delay_ms()`、`__delay_us()`，也禁止任何會等待的迴圈。** 所有模組共用同一個主迴圈，只要有一處卡住，倒數和其他模組都會停下來。計時一律用 `millis()`：
   ```c
   static uint32_t last;
   if (millis() - last >= 500) { last = millis(); /* 每 500ms 做一次 */ }
   ```
   需要依序執行多個步驟時（例如摩斯碼閃爍、四色依序亮燈），請用狀態機加 `millis()` 實作。
2. **腳位請用 `bomb.h` 定義好的名字**，例如 `PIN_BTN_RED`、`LED_M2_PASS`，不要直接寫 `PORTAbits.RA1`。
3. **按鈕是低電位觸發**：讀到 0 表示按下（外接 10k 上拉電阻）。請用 `Debounce_Init()` 和 `Debounce_Update()` 處理防彈跳，它們會回傳 `DEB_PRESSED` 或 `DEB_RELEASED`。
4. **玩家答錯時呼叫 `Trigger_Strike()`。** 扣秒、警報、失誤滿 3 次就爆炸，這些都由主控處理，模組不需要自己做。
5. **MAX7219 只能用 `max7219.c` 這一份驅動**，B 和 D 共用。不要自己重新初始化 MAX7219，也不要自己寫 SPI。
   - 四色 LED：`MAX7219_SetRaw(MAX_DIG_COLOR, COLOR_RED | COLOR_GREEN)`
   - 七段顯示器：`MAX7219_SetNumber(digit, num, dp)`
6. **亂數直接用 `rand()`。** 主控在遊戲開始時已經呼叫過 `srand()`，模組裡不要再呼叫。
7. **規則判斷**可以用這幾個函式：`Serial_HasVowel()`、`Serial_LastDigitOdd()`、`Game_GetStrikes()`、`Game_GetSerial()`。
8. **ADC、TRIS、Timer0 都已經由 `System_Init()` 設定好**，模組裡不要再改這些暫存器。讀旋鈕請用 `ADC_ReadAN0()`。

## 測試方式

- **單人測試**：在 MPLAB X 的專案 Properties → XC8 Compiler → Define macros 加入 `SOLO_TEST=1`。開啟後不需要 OLED、START 鍵和電線，開機 1 秒會自動開始遊戲。
- **寫好之後**：把模組檔案開頭的 `STUB_AUTO_SOLVE` 改成 `0`。

## 已知的硬體勘誤

原始規劃文件的 MAX7219 腳位有錯，請以 datasheet 為準：

- Pin 2 = DIG0、Pin 11 = DIG1、Pin 6 = DIG2、Pin 7 = DIG3、Pin 3 = DIG4、Pin 10 = DIG5、Pin 5 = DIG6、Pin 8 = DIG7
- 四色 LED 的共陰極要接 **Pin 5（DIG6）**

## 給 AI 的提醒

這是課堂作業，組員需要能看懂並解釋自己的程式。請一步一步解釋程式的原理，不要一次產生一大段沒有說明的程式碼。
