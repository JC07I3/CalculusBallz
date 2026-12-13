# CalculusBallz

一款以 **C++17 + Win32 GDI 雙緩衝繪圖** 開發的 Windows 原生視窗版《Ballz》無盡波次物理彈射打磚塊遊戲，結合高中／大一微積分心算解謎機制。

## 遊戲特色

- **無盡波次推進模式（Endless Mode）**：
  - 每回合彈珠全數回收後，場上所有現存方塊向下推進一格，無關卡上限，觸底即失敗。
  - 最頂端每波隨機生成多個微積分算式方塊（血量隨波次成長），且每排保留至少 1 個空格讓彈珠穿入後方來回反彈。
  - 頂端同步隨機刷出 **`+1` 綠色光球道具**，彈珠撞擊即可永久獲得新球，並在下一回合加入連發陣列！
- **無限次微分秒殺（看廣告）**：
  - `dx 秒殺` 可無限次觀看 3 秒模擬廣告施展 $d/dx(C)=0$，直接秒殺場上最接近警戒線的危險方塊。
- **60 FPS 物理彈射與 2x 加速**：滑鼠左鍵拖曳瞄準（含牆面反彈虛線預覽），滾輪或右側按鈕微調發射球數，支援 `1x / 2x` 加速與 `game_record.txt` 戰績存檔。

## 編譯與執行（Windows / MinGW C++17）

```powershell
g++ -std=c++17 -Wall -Wextra main.cpp Character.cpp Item.cpp Game.cpp -o calculus_ballz.exe -mwindows -lgdi32
.\calculus_ballz.exe
```

## 授權條款

本專案採用 [MIT License](LICENSE) 授權。
