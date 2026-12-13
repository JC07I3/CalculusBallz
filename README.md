# CalculusBallz

一款以 C++17 開發的電腦端純文字（CLI）微積分心算彈珠打磚塊遊戲，結合經典《Ballz》彈射打磚塊玩法與高中／大一微積分算式解謎。

## 核心玩法

- 每個逼近中的「微積分算式方塊」僅顯示微積分算式與視覺化血量比例條，其**真實數學計算結果（正整數）**即為隱藏血量（HP）。
- 玩家需透過心算推導答案後決定發射彈珠數量（每顆造成 1 點傷害）。
- 支援特殊道具與機制：**dx 秒殺（看廣告使用，$d/dx(C)=0$）**、**彈珠補充包（不消耗回合）**、**壓線秒殺與看廣告復活**。
- 自動讀取並以附加模式儲存玩家戰績至 `game_record.txt`。

## 專案目錄結構

```text
CalculusBallz/
├── .github/            # GitHub Issue / PR 範本
├── .gitattributes      # Git 換行與檔案屬性設定
├── .gitignore          # Git 忽略清單
├── Character.h         # Character 抽象基底類別、Player、Enemy 宣告
├── Character.cpp       # Character、Player、Enemy 與運算子多載實作
├── Item.h              # Item 抽象基底類別、DxItem、BallPackItem 宣告
├── Item.cpp            # 道具多型效果與模擬廣告倒數實作
├── Game.h              # Game 主控類別宣告與樣板函式（clampValue、findItemIndexByName）
├── Game.cpp            # 遊戲主迴圈、例外處理與檔案讀寫實作
├── main.cpp            # 程式進入點
├── LICENSE             # MIT 授權條款
└── README.md           # 專案說明文件
```

## 編譯與執行（C++17）

```bash
g++ -std=c++17 main.cpp Character.cpp Item.cpp Game.cpp -o calculus_ballz
```

- **Windows (PowerShell / CMD)**：
  ```powershell
  .\calculus_ballz.exe
  ```
- **Linux / macOS**：
  ```bash
  ./calculus_ballz
  ```

## 授權條款

本專案採用 [MIT License](LICENSE) 授權。
