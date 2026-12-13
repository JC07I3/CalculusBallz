# CalculusBallz

一款以 **C++17 + Win32 GDI 雙緩衝繪圖** 開發的 Windows 原生視窗版《Ballz》物理彈射打磚塊遊戲，結合高中／大一微積分心算解謎機制。

## 遊戲特色

- **60 FPS 物理彈射與雙緩衝無閃爍畫面**：滑鼠左鍵在場內拖曳即可瞄準（含牆面反彈虛線預覽），放開即連發彈珠、碰撞反彈、磚塊閃白與粒子特效。
- **心算決定發射球數**：每個微積分方塊僅顯示算式與剩餘血量比例條（隱藏阿拉伯數字血量），玩家可使用右側按鈕或滑鼠滾輪調整「本回合發射球數」。
- **特殊道具與廣告機制**：
  - **dx 秒殺（看廣告）**：模擬 3 秒廣告動畫後施展 $d/dx(C)=0$，直接秒殺當前目標方塊。
  - **彈珠補充包**：立即增加持有彈珠上限 `+25` 顆且不消耗當前回合。
  - **壓線看廣告復活**：方塊逼近到底部紅色警戒線時觸發秒殺，可選擇觀看模擬廣告滿血復活並清除壓線方塊。
- **2x 加速與自動戰績存檔**：支援 `1x / 2x` 彈珠飛行加速，並透過 `game_record.txt` 讀取與附加儲存戰績。

## 專案目錄結構

```text
CalculusBallz/
├── .github/            # GitHub Issue / PR 範本
├── .gitattributes      # Git 換行與檔案屬性設定
├── .gitignore          # Git 忽略清單
├── Character.h         # Character 抽象基底類別、Player、Enemy（含 2D 碰撞座標）宣告
├── Character.cpp       # Character、Player、Enemy 與運算子多載實作
├── Item.h              # Item 抽象基底類別、DxItem、BallPackItem 宣告
├── Item.cpp            # 道具多型效果實作
├── Game.h              # Game 主控類別、Win32 GDI 雙緩衝引擎與樣板函式宣告
├── Game.cpp            # 60fps 物理反彈、瞄準預覽、UI 按鈕、例外處理與檔案讀寫
├── main.cpp            # WinMain 視窗建立、訊息迴圈與雙緩衝繪圖進入點
├── LICENSE             # MIT 授權條款
└── README.md           # 專案說明文件
```

## 編譯與執行（Windows / MinGW C++17）

```powershell
g++ -std=c++17 main.cpp Character.cpp Item.cpp Game.cpp -o calculus_ballz.exe -mwindows -lgdi32
.\calculus_ballz.exe
```

## 操作說明

- **左鍵拖曳**：在左側遊戲區按住左鍵拖曳瞄準（會顯示虛線反彈路徑），放開即發射彈珠；按右鍵可取消瞄準。
- **滑鼠滾輪 / 右側 `-10 / -1 / +1 / +10 / MAX`**：調整本回合欲發射的彈珠數量。
- **右側道具按鈕**：點擊使用「dx 秒殺」或「彈珠補充包」。

## 授權條款

本專案採用 [MIT License](LICENSE) 授權。
