# CalculusBallz

一款以 **C++17 + Win32 GDI 雙緩衝繪圖** 開發的 Windows 原生視窗版《Ballz》無盡波次微積分打磚塊遊戲。

## 遊戲特色

- **無盡波次推進與 `+1` 球滾雪球**：從 `1` 顆彈珠起步，每次射擊全數連發；撞擊綠色 `+1` 光球可逐步增加彈珠數，方塊每回合全體下移，觸底即結束並記錄通關波次。
- **常數方塊 vs 函數方塊（真實微分演算）**：
  - **藍色常數方塊**（定積分、極限、級數等）：被 `dx` 微分子彈命中時 $d/dx(C) = 0$，直接秒殺。
  - **紫色函數方塊**（三角函數 `y=sin(x), x=1`、指數函數 `y=aeˣ` / `y=ae²ˣ, x=0`、多項式函數 `y=x³` / `y=x²+bx`）：被 `dx` 命中時會進行真實微分並即時改寫算式——可能無效（如 `eˣ`、`sin(x)` 無限循環），甚至可能讓敵人血量暴增（如 `e²ˣ` 翻倍、`2sin(2x)` 振幅倍增、`x³` 在 `x=2` 由 `8 → 12`）。
- **dx 微分子彈**：可隨時點擊「看廣告獲得 +1 dx」累積庫存（不消耗回合），裝填後於下次射擊一次全數發射。

---

## 環境需求

| 項目 | 需求說明 |
| :--- | :--- |
| **作業系統** | Windows 10 / 11（使用 Win32 API 與 GDI 繪圖） |
| **C++ 編譯器** | 支援 **C++17** 的 MinGW / MinGW-w64 `g++`（已於 MinGW GCC 6.3.0 驗證通過） |
| **相依函式庫** | Windows 內建 `gdi32` 與 `gdiplus`（編譯時需加上 `-mwindows -lgdi32 -lgdiplus`，無須額外安裝第三方套件） |
| **檔案編碼** | UTF-8 with BOM（已於專案設定鎖定，避免 Windows Big5 環境產生中文與數學符號亂碼） |
| **選用工具** | Git、Visual Studio Code（含 Microsoft C/C++ 擴充套件） |

---

## 安裝與執行教學

### 步驟 1：確認系統已安裝 `g++`

開啟 **PowerShell** 或 **CMD**，執行以下指令確認編譯器是否就緒：

```powershell
g++ --version
```

> 若顯示找不到指令，請先安裝 [MinGW-w64](https://www.mingw-w64.org/) 或透過 [MSYS2](https://www.msys2.org/) 安裝 `mingw-w64-ucrt-x86_64-gcc`，並將 `bin` 目錄加入 Windows 系統環境變數 `Path`。

### 步驟 2：下載專案

```powershell
git clone https://github.com/JC07I3/CalculusBallz.git
cd CalculusBallz
```

### 步驟 3：編譯專案

本專案採用多檔案分離編譯架構，請在專案根目錄執行以下指令進行編譯：

```powershell
g++ -std=c++17 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp Character.cpp Item.cpp Game.cpp -o calculus_ballz.exe -mwindows -lgdi32 -lgdiplus
```

- `-std=c++17`：啟用 C++17 標準。
- `-finput-charset=UTF-8 -fexec-charset=UTF-8`：確保 Windows 中文與 Unicode 數學符號正常編譯。
- `-mwindows -lgdi32 -lgdiplus`：連結 Win32 視窗子系統、GDI 與 GDI+（用於載入 `Picture\Ad1.png ~ Ad4.png`）。

> **使用 VS Code 的快速方式**：開啟資料夾後，直接按 `Ctrl + Shift + B` 即可自動編譯，或按 `F5` 直接編譯並啟動遊戲。

### 步驟 4：啟動遊戲

```powershell
.\calculus_ballz.exe
```

---

## 操作說明

- **瞄準與發射**：在左側遊戲區按住**滑鼠左鍵拖曳**即可顯示反彈虛線預覽，放開左鍵即全數發射所有持有彈珠；按**右鍵**可取消瞄準。
- **dx 微分子彈**：
  - 點擊右側「**看廣告獲得 +1 dx**」等待 10 秒廣告（依序顯示 `Picture\Ad1.png ~ Ad4.png`）即可補充 1 顆 `dx`（不推進波次）。
  - 點擊「**裝填 dx 微分子彈**」後，下次射擊會一次射出所有庫存的粉紫色 `dx` 子彈。
- **速度切換 / 重開**：右下角可切換 `1x / 2x` 飛行速度或點擊「**重新開始**」。
- **戰績紀錄**：每局結束後會自動將通關波次寫入同目錄下的 `game_record.txt` 並顯示於右側「歷史戰績」。

---

## 專案目錄結構

```text
CalculusBallz/
├── .github/            # GitHub Issue / PR 範本
├── .gitattributes      # Git 換行與檔案屬性設定
├── .gitignore          # Git 忽略清單
├── Character.h         # Character 抽象基底類別、Player、Enemy（含常數／函數方塊與微分邏輯）宣告
├── Character.cpp       # Character、Player、Enemy 與運算子多載實作
├── Item.h              # Item 抽象基底類別與 DxItem 宣告
├── Item.cpp            # Item 與 DxItem 多型實作
├── Game.h              # Game 主控類別、Win32 GDI 雙緩衝引擎與樣板函式宣告
├── Game.cpp            # 60fps 物理反彈、無盡波次生成、UI 繪製與檔案讀寫
├── main.cpp            # WinMain 視窗建立與雙緩衝訊息迴圈
├── LICENSE             # MIT 授權條款
└── README.md           # 專案說明文件
```

---

## 常見問題排解

1. **重新編譯時出現 `cannot open output file calculus_ballz.exe: Permission denied`**：
   代表先前開啟的遊戲視窗尚未關閉，請先關閉 `CalculusBallz` 視窗後再重新編譯。
2. **出現 `undefined reference to CreateCompatibleDC` 等連結錯誤**：
   代表編譯指令漏掉了 `-lgdi32`，請務必使用完整指令（包含 `-mwindows -lgdi32`）。
3. **出現 `unknown escape sequence` 或中文亂碼**：
   請確認編譯時有加上 `-finput-charset=UTF-8 -fexec-charset=UTF-8`，且原始碼維持 UTF-8 with BOM 編碼。

## 授權條款

本專案採用 [MIT License](LICENSE) 授權。
