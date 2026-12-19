# 成大微算機期末專題：PIC18F4520 夾娃娃機

以一顆 PIC18F4520 實作一台完整的夾娃娃機：投幣計點、XY 平台移動、Z 軸升降、爪子夾取、自動送回出口，搭配蜂鳴器音樂、7 段顯示器與電腦終端機上的 ANSI 遊戲畫面。

## 機台模型

![夾娃娃機 3D 模型](docs/images/3d_model.png)

外框 45 × 45 × 50 cm，上方是洞洞鐵 XY 平台。可以旋轉、移動爪子的互動版 3D 模型在 [`docs/3d_model.html`](docs/3d_model.html)，下載後用瀏覽器開啟。

## 終端機畫面

用 PuTTY 連 UART（9600 8N1）看到的畫面：

| 投幣大廳 | 聖誕節模式 |
| :---: | :---: |
| ![投幣大廳](docs/images/uart_lobby.png) | ![聖誕節模式大廳](docs/images/uart_xmas.png) |
| 各面額枚數與總額，錢夠時提示按 `P` 開始 | 下雪動畫與聖誕樹，錢不夠時提示還差多少 |
| **管理者登入** | **管理者頁面** |
| ![管理者登入](docs/images/uart_admin_login.png) | ![管理者頁面](docs/images/uart_admin_menu.png) |
| 大廳輸入 `admin` + Enter，密碼顯示成 `*` | 調整價錢、時間、速度等設定，選到的項目反白 |

## 功能總覽

| 功能 | 說明 |
| --- | --- |
| 投幣 | 1 / 5 / 10 / 50 元各一組紅外線感測器，外部中斷計數，100 ms 防重複 |
| 顯示 | TM1637 7 段顯示器：大廳顯示金額、遊戲中顯示剩餘秒數；UART 終端機顯示完整 ANSI 畫面 |
| XY 平台 | 3 顆步進馬達接 ULN2003 驅動板（X 一顆、Y 兩顆反向同步），有加速、長按連續移動 |
| Z 軸 | 360 度連續旋轉伺服，用轉動時間控制升降 |
| 爪子 | 伺服馬達，慢慢開合，不動時放鬆脈波避免抖動發熱 |
| 自動流程 | 夾取 → 送回出口 → 放娃娃 → 回待機位置，全部自動 |
| 音樂 | 無源蜂鳴器：投幣音效、大廳 / 遊戲背景音樂、中獎音效，M 鍵靜音 |
| 管理者頁面 | 大廳輸入 `admin` + Enter，輸入密碼（存在 EEPROM）後可調價錢、時間、速度等 |
| 聖誕節模式 | 大廳下雪動畫 + 聖誕樹，背景音樂換成 Jingle Bells |

詳細流程、按鍵與腳位請看 [`05_integration/README.md`](05_integration/README.md)。

## 用到的單元

| 單元 | 用在哪裡 |
| --- | --- |
| Interrupt | INT0~INT2、RB 電位變化（投幣）、Timer0/1/2、CCP1/CCP2、UART 收送，全部共用一個 ISR |
| Timer | Timer0 10 ms 系統節拍、Timer1 伺服時基、Timer2 蜂鳴器音高 |
| PWM（CCP 比較模式） | CCP1 / CCP2 產生兩路 50 Hz 伺服脈波 |
| UART | 9600 bps 與電腦終端機溝通，收送都用中斷環形緩衝 |
| EEPROM | 管理者密碼斷電保存 |

## 組員

廖元維、張伯熏、許博翔、謝昀翰、黃珩睿

## 資料夾說明

| 資料夾 | 說明 |
| --- | --- |
| [`01_xy_platform/`](01_xy_platform/) | XY 平台移動控制的單獨測試程式 |
| [`02_coin_and_cabinet/`](02_coin_and_cabinet/) | 投幣機（`coin/`）與機台外殼（`cabinet/`，含木材裁切清單） |
| [`03_claw_grip/`](03_claw_grip/) | 爪子開合（程式和 Z 軸寫在同一份測試程式，放在 `04_z_axis/src/`） |
| [`04_z_axis/`](04_z_axis/) | Z 軸升降與爪子的單獨測試程式 |
| [`05_integration/`](05_integration/) | **最終整合版程式**（Demo 用這份） |
| [`06_buzzer/`](06_buzzer/) | 蜂鳴器音樂播放的單獨測試程式與樂譜範本 |
| [`docs/`](docs/) | 期末報告、提案、3D 模型與截圖 |

01~04、06 是各部分先單獨做的測試版本，05 把它們搬進同一顆 PIC。各資料夾 README 有寫整合時改了什麼。

## 開發環境

- MPLAB X IDE + XC8 編譯器
- 燒錄器：（待填）
- 終端機：PuTTY 或 Tera Term（9600 8N1，需支援 ANSI 控制碼）

## 書面報告

- 期末報告：[`docs/final_report.pdf`](docs/final_report.pdf)
- 期初提案：[`docs/proposal.pdf`](docs/proposal.pdf)
