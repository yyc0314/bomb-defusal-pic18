# 拆彈遊戲 — PIC18F4520 整合專案

## 檔案分工

| 檔案 | 負責 | 說明 |
|---|---|---|
| `bomb.h` | A | 全組共用：腳位名稱、millis()、防彈跳、模組介面 |
| `main.c` | A | Configuration bits + 主迴圈 |
| `system.c` | A | 時脈 32MHz、TRIS、ADC、Timer0 1ms 中斷 |
| `game.c` | A | 遊戲狀態機、OLED 畫面、Trigger_Strike() |
| `buzzer.c` | A | 蜂鳴器 |
| `oled.c/.h` | A | I2C + SSD1306 驅動 |
| `max7219.c/.h` | A（B、D 共用） | MAX7219 驅動，**全組只能有這一份** |
| `module1_wires.c` | A | 簡易線路 |
| `module2_simon.c` | B | 四色方塊 |
| `module3_morse.c` | C | 摩斯密碼 |
| `module4_memory.c` | D | 記憶 |

## 給 B、C、D 的規則

1. 只改自己的 `moduleX_xxx.c`，實作 `Mx_Init / Mx_Update / Mx_IsSolved / Mx_Reset` 四個函式。
2. 不要用 `__delay_ms()`。計時一律用 `millis()`。
3. 按鈕請用 `Debounce_Init` / `Debounce_Update`。
4. 答錯時呼叫 `Trigger_Strike()`，扣秒和警報由主控處理。
5. 寫好後把檔案開頭的 `STUB_AUTO_SOLVE` 改成 `0`。

## 單人測試模式（沒有 OLED、START 鍵、電線也能測）

MPLAB X → 專案按右鍵 **Properties** → **XC8 Compiler** → **Define macros** 加一行 `SOLO_TEST=1`。

開啟後的行為：開機 1 秒自動開始遊戲、不用 OLED、模組 1 自動過關。遊戲結束 5 秒後會再自動開始下一局。
請在專案設定裡加這個巨集，**不要直接改 `bomb.h`**，避免 git 衝突。

## MPLAB X 建專案

New Project → Standalone → 裝置選 PIC18F4520 → 工具選 PICkit 4 → 編譯器選 XC8 → 把這個資料夾的所有 `.c`、`.h` 加進專案。

## 原始文件的勘誤（要通知組員）

- **MAX7219 腳位**：Pin 5 = DIG6，Pin 8 = DIG7，Pin 6 = DIG2，Pin 7 = DIG3。四色 LED 的共陰極要接 **Pin 5**。
- **有源蜂鳴器**只有一種音高，做不出低音或高音。想要不同音高的話，要改成無源蜂鳴器加 PWM（RC2 = CCP1）。蜂鳴器建議用 NPN 電晶體驅動。
- 建議加買電容：MAX7219 的 V+ 旁並 10µF + 0.1µF，PIC 的 VDD 旁並 0.1µF。
- 摩斯頻率 16 檔，範圍是 3.505 ~ 3.600 MHz，間隔不固定，照官方手冊（見 `module3_morse.c` 的 `MORSE_FREQ_KHZ`）。
- **第 3 條線**從 RD2（Pin 21）改到 **RB3（Pin 36）**：整合板上 RD2 一直讀到 0。
