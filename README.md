# CalculusBallz

一款以 **C++17 + Win32 GDI 雙緩衝繪圖** 開發的 Windows 原生視窗版《Ballz》無盡波次微積分打磚塊遊戲。

## 遊戲特色

- **無盡波次推進與 `+1` 球滾雪球**：從 `1` 顆彈珠起步，每次射擊全數連發；撞擊綠色 `+1` 光球可逐步增加彈珠數，方塊每回合全體下移，觸底即結束。
- **常數方塊 vs 函數方塊（真實微分演算）**：
  - **藍色常數方塊**（定積分、極限、級數等）：被 `dx` 微分子彈命中時 $d/dx(C) = 0$，直接秒殺。
  - **紫色函數方塊**（三角函數 `y=sin(x), x=1`、指數函數 `y=aeˣ` / `y=ae²ˣ, x=0`、多項式函數 `y=x³` / `y=x²+bx`）：被 `dx` 命中時會進行真實微分並即時改寫算式——可能無效（如 `eˣ`、`sin(x)` 無限循環），甚至可能讓敵人血量暴增（如 `e²ˣ` 翻倍、`2sin(2x)` 振幅倍增、`x³` 在 `x=2` 由 `8 → 12`）！
- **dx 微分子彈**：可隨時看廣告累積庫存，裝填後於下次射擊一次全數發射。

## 編譯與執行（Windows / MinGW C++17）

```powershell
g++ -std=c++17 -Wall -Wextra main.cpp Character.cpp Item.cpp Game.cpp -o calculus_ballz.exe -mwindows -lgdi32
.\calculus_ballz.exe
```

## 授權條款

本專案採用 [MIT License](LICENSE) 授權。
